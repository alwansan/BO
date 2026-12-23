"""Offline verification of private Android build metadata and candidate logs."""
import hashlib
import io
import json
from pathlib import Path
import re
import zipfile


def unique(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise ValueError("duplicate metadata field")
    return result


def expected_hashes(reference, directory=Path(__file__).resolve().parents[2] / "memory/evidence"):
    """Apply the recorded replacements in order, including annotated legacy keys."""
    expected = {}

    def merge(ref, stack):
        name, key = ref.split("#")
        key = key.split()[0]
        if Path(name).name != name or not name.endswith(".json") or (name, key) in stack:
            raise ValueError("invalid evidence reference")
        value = json.loads((directory / name).read_bytes(), object_pairs_hook=unique)[key]
        if isinstance(value, list):
            for child in value:
                merge(child, stack | {(name, key)})
        else:
            expected.update((k, v) for k, v in value.items() if "/" in k)

    merge(reference, set())
    return expected


def manifest_sha256(staged):
    """Commit to the complete path-to-digest map, independent of JSON order."""
    canonical = json.dumps(staged, sort_keys=True, separators=(",", ":")).encode("ascii")
    return hashlib.sha256(canonical).hexdigest()


def _report(archive, digest):
    if "sha256:" + hashlib.sha256(archive).hexdigest() != digest:
        raise ValueError("metadata archive digest mismatch")
    with zipfile.ZipFile(io.BytesIO(archive)) as files:
        if files.namelist().count("candidate-identity.json") != 1:
            raise ValueError("ambiguous candidate identity")
        return json.loads(files.read("candidate-identity.json"), object_pairs_hook=unique)


def room14_identity(archive, digest, candidate_sha1, previous_sha1):
    """Validate the room workflow's rebuilt image, independent of the older compile image."""
    report = _report(archive, digest)
    if (not re.fullmatch("[0-9a-f]{40}", candidate_sha1)
            or not re.fullmatch("[0-9a-f]{40}", previous_sha1)
            or report["candidate"]["sha1"] != candidate_sha1
            or report["existing_compile_image_sha1"] != previous_sha1
            or report["matches_existing_compile_image"] is not (candidate_sha1 == previous_sha1)):
        raise ValueError("candidate image mismatch")
    if (report["package"] != "org.bocoop.black.roomnet"
            or any(type(report[k]) is not int or report[k] != 14
                   for k in ("room_wire_version", "room_profile"))
            or any(report[k] is not True for k in (
                "apk_built", "probe_jni_export_verified", "debug_signature_verified",
                "package_and_activity_verified", "no_original_assets_in_apk"))
            or report["iso_modified"] is not False or report["shared_campaign_verified"] is not False
            or type(report["apk_bytes"]) is not int or report["apk_bytes"] <= 0
            or not re.fullmatch("[0-9a-f]{64}", report["apk_sha256"])):
        raise ValueError("unexpected room APK metadata")
    return {k: report[k] for k in ("apk_sha256", "apk_bytes")}


def verify(archive, digest, log, expected, *, local_manifest=None):
    """Return aggregate counts only. Never extract or print the private report."""
    report = _report(archive, digest)
    packaging = report["changed_packaging"]
    sdk = report["sdk_resource_witness"]
    paths = [*packaging, *sdk]
    # The staging tools emit relative POSIX paths, even on Windows.
    if any("\\" in name or ":" in name or any(part in ("", ".", "..")
           for part in name.split("/")) for name in paths):
        raise ValueError("noncanonical staged path")
    if len({name.casefold() for name in paths}) != len(paths):
        raise ValueError("duplicate staged path")
    required_sdk = {k: v for k, v in expected.items() if k.startswith("runtime/")}
    if not required_sdk or sdk != required_sdk or len(expected) == len(sdk):
        raise ValueError("SDK witness mismatch")
    staged = packaging | sdk
    if any(staged.get(k) != h for k, h in expected.items()):
        raise ValueError("staging mismatch")
    if local_manifest is not None and manifest_sha256(staged) != local_manifest:
        raise ValueError("local manifest mismatch")
    # The candidate prints the complete report with indent=2. Match whole
    # key/value rows, never an arbitrary path and digest on a long log line.
    rows = {}
    for line in log.decode(errors="replace").splitlines():
        match = re.fullmatch(r'(?:\S+Z\s+)?\s*"([^"]+)": "([0-9a-f]{64})",?\s*', line)
        if match:
            name, value = match.groups()
            if name in staged and rows.setdefault(name, value) != value:
                raise ValueError("conflicting candidate log rows")
    if staged != rows:
        raise ValueError("candidate log missing exact staged rows")
    return {"packagingMatches": len(expected) - len(sdk), "sdkMatches": len(sdk),
            "allLogMatches": len(staged)}
