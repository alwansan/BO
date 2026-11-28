"""Wait once for a visual job, download ciphertext, decrypt into a private folder."""
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import argparse
import json
from pathlib import Path
import subprocess
import tarfile


def watch_run(args, log):
    """Retry watch transport failures, never mistake them for a terminal job."""
    for attempt in range(3):
        result = subprocess.run(
            ["gh", "run", "watch", str(args.run), "--repo", args.repo,
             "--exit-status", "--interval", "30"], stdout=log, stderr=log)
        if result.returncode == 0:
            return 0
        state = subprocess.run(
            ["gh", "run", "view", str(args.run), "--repo", args.repo,
             "--json", "status,conclusion"], capture_output=True)
        if state.returncode == 0:
            try:
                status = json.loads(state.stdout)
            except (ValueError, TypeError):
                status = {}
            if status.get("status") == "completed":
                return 0 if status.get("conclusion") == "success" else 1
        print("VISUAL_WATCH_TRANSPORT_RETRY", attempt + 1, flush=True)
    raise RuntimeError("Run completion unconfirmed after bounded watch retries")


def collect(args):
    args.output.mkdir(parents=True, exist_ok=False)
    with (args.output / "watch.log").open("w") as log:
        workflow_exit = watch_run(args, log)
    print("VISUAL_LAB_WORKFLOW_EXIT", workflow_exit, flush=True)
    artifact = args.output / "artifact"
    download = subprocess.run(
        ["gh", "run", "download", str(args.run), "--repo", args.repo, "--name",
         "black-visual-private-encrypted", "--dir", str(artifact)], capture_output=True)
    if download.returncode:
        print("VISUAL_EVIDENCE_ARTIFACT_NOT_AVAILABLE")
        return 1
    summary = artifact / "summary.json"
    if summary.exists():
        print("VISUAL_SUMMARY", json.dumps(json.loads(summary.read_text())), flush=True)
    ciphertext = artifact / "evidence.tar.gz.cms"
    if not ciphertext.exists():
        return 1
    archive = args.output / "private-evidence.tar.gz"
    subprocess.run(["openssl", "cms", "-decrypt", "-binary", "-inform", "DER",
                    "-in", str(ciphertext), "-inkey", str(args.key),
                    "-out", str(archive)], check=True)
    private = args.output / "private"
    private.mkdir()
    with tarfile.open(archive) as tar:
        members = tar.getmembers()
        if len(members) > 5000 or sum(m.size for m in members) > 2 * 1024**3:
            raise ValueError("Unexpected evidence archive size")
        tar.extractall(private, members=members, filter="data")
    print("PRIVATE_VISUAL_EVIDENCE_READY", private, flush=True)
    print("SCREENSHOTS", *[p.name for p in sorted(private.glob("*.png"))], flush=True)
    return workflow_exit


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--run", required=True, type=int)
    parser.add_argument("--repo", default="alwansan/BO")
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--key", required=True, type=Path)
    raise SystemExit(collect(parser.parse_args()))
