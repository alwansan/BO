"""Reproduce one reviewed build from an exact local commit in a disposable tree."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from verify_candidate_staging import expected_hashes, manifest_sha256, unique


def compare(actual, expected, evidence):
    digest = manifest_sha256(actual)
    if (len(actual) != evidence["paths"] or digest != evidence["localManifest"]
            or not expected.items() <= actual.items()):
        raise ValueError("reviewed staging manifest mismatch")
    sdk = sum(k.startswith("runtime/") for k in expected)
    if not sdk or sdk == len(expected):
        raise ValueError("incomplete evidence")
    return dict(paths=len(actual), packaging=len(expected)-sdk, sdk=sdk, localManifest=digest)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("commit", help="full SHA of a trusted, reviewed BO commit")
    parser.add_argument("evidence", help="basename of local evidence JSON with mergeOrder")
    parser.add_argument("android", type=Path)
    parser.add_argument("sdk", type=Path)
    args = parser.parse_args()
    if not re.fullmatch("[0-9a-f]{40}", args.commit) or not re.fullmatch(
            r"[a-zA-Z0-9_-]+\.json", args.evidence):
        parser.error("expected a full commit and evidence basename")
    root = Path(__file__).resolve().parents[2]
    directory = root / "memory/evidence"
    evidence = json.loads((directory / args.evidence).read_bytes(), object_pairs_hook=unique)
    expected = expected_hashes(args.evidence+"#mergeOrder", directory)
    with tempfile.TemporaryDirectory() as tmp:
        # Only source from a locally reviewed commit is executed. No build metadata
        # or log can choose the revision, input directories or staging functions.
        archive = subprocess.check_output(
            ["git", "-c", "safe.directory="+str(root), "archive", args.commit, "coop"], cwd=root)
        subprocess.run(["tar", "-x", "-C", tmp], input=archive, check=True)
        src = Path(tmp) / "coop"
        sys.path[:0] = [str(src), str(src / "analysis")]
        import prepare_room_network as net
        import prepare_stage_resource_watch as stage
        import prepare_bink_watch as movie
        for module in (net, stage, movie):
            if not Path(module.__file__).resolve().is_relative_to(src):
                raise ValueError("staging module outside pinned archive")
        out = Path(tmp) / "out"
        for name in [*net.INPUTS, stage.REL, movie.REL]:
            upstream = args.sdk if name in (stage.REL, movie.REL) else args.android
            (out / name).parent.mkdir(parents=True, exist_ok=True)
            (out / name).write_bytes((upstream / name).read_bytes())
        actual = net.prepare(out)
        files = stage.prepare(out)
        movie.prepare(out)
        for name in [*files, movie.REL]:
            if name in actual:
                raise ValueError("duplicate staging input")
            actual[name] = hashlib.sha256((out / name).read_text(encoding="utf-8").encode()).hexdigest()
        print(json.dumps(dict(commit=args.commit, **compare(actual, expected, evidence))))


if __name__ == "__main__":
    main()
