import hashlib
import io
import json
import tempfile
import unittest
from pathlib import Path
import zipfile

from verify_candidate_staging import expected_hashes, manifest_sha256, room14_identity, verify


class CandidateStagingTest(unittest.TestCase):
    def test_restaged_manifest(self):
        from restage_room_candidate import compare
        pins = {"src/game.cpp": "a"*64, "runtime/kernel/files.cpp": "b"*64}
        staged = pins | {"src/extra.cpp": "c"*64}
        record = dict(paths=3, localManifest=manifest_sha256(staged))
        self.assertEqual(compare(staged, pins, record), dict(packaging=1, sdk=1, **record))
        for changes in ({"src/extra.cpp": "d"*64}, {"runtime/extra.cpp": "e"*64}):
            with self.assertRaises(ValueError):
                compare(staged | changes, pins, record)
        for bad in ({"src/game.cpp": "a"*64}, pins | {"src/game.cpp": "b"*64}):
            with self.assertRaises(ValueError):
                compare(staged, bad, record)

    def test_rebuilt_image_identity(self):
        pin = "a"*40
        apk = dict(apk_sha256="b"*64, apk_bytes=123)
        base = dict(candidate={"sha1": pin}, existing_compile_image_sha1="c"*40,
                    matches_existing_compile_image=False, runtime_compatible=None,
                    room_wire_version=14, room_profile=14, package="org.bocoop.black.roomnet",
                    apk_built=True, probe_jni_export_verified=True, debug_signature_verified=True,
                    package_and_activity_verified=True, no_original_assets_in_apk=True,
                    iso_modified=False, shared_campaign_verified=False, **apk)

        def check(**changes):
            buf = io.BytesIO()
            with zipfile.ZipFile(buf, "w") as z:
                z.writestr("candidate-identity.json", json.dumps(base | changes))
            data = buf.getvalue()
            return room14_identity(data, "sha256:"+hashlib.sha256(data).hexdigest(), pin, "c"*40)

        self.assertEqual(check(), apk)
        for key, value in base.items():
            if type(value) is bool:
                with self.assertRaises(ValueError):
                    check(**{key: not value})
        for changes in (dict(candidate={"sha1": "d"*40}), dict(existing_compile_image_sha1=pin),
                        dict(apk_sha256="a"*63), dict(apk_bytes=True), dict(room_profile=14.0),
                        dict(package="other"), dict(room_wire_version=13)):
            with self.assertRaises(ValueError):
                check(**changes)

    def test_merge_order(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            evidence = root / "fixture.json"
            evidence.write_text(json.dumps({
                "mergeOrder": ["fixture.json#base (paths only)", "fixture.json#replace"],
                "base": {"a/b": "old", "note": 1}, "replace": {"a/b": "new"},
                "cycle": ["fixture.json#cycle"]}))
            self.assertEqual(expected_hashes("fixture.json#mergeOrder", root), {"a/b": "new"})
            with self.assertRaises(ValueError):
                expected_hashes("fixture.json#cycle", root)

    def test_archive_and_exact_log_pairs(self):
        pack = {"src/game.cpp": "a"*64, "src/extra.cpp": "b"*64}
        sdk = {"runtime/xdk/bink.cpp": "c"*64}
        expected = {"src/game.cpp": "a"*64, **sdk}
        text = json.dumps({"changed_packaging": pack, "sdk_resource_witness": sdk}, indent=2)
        lines = "\n".join("2026-12-22T00:00:00Z " + line for line in text.splitlines())

        def check(metadata=text, log=lines, digest=None, local_manifest=None):
            buf = io.BytesIO()
            with zipfile.ZipFile(buf, "w") as z:
                z.writestr("candidate-identity.json", metadata)
            data = buf.getvalue()
            return verify(data, digest or "sha256:"+hashlib.sha256(data).hexdigest(),
                          log.encode(), expected, local_manifest=local_manifest)

        self.assertEqual(check(), {"packagingMatches": 1, "sdkMatches": 1, "allLogMatches": 3})
        local = manifest_sha256(sdk | pack)
        self.assertEqual(check(local_manifest=local), check())
        # Even agreement between the archive and log cannot attest a path
        # outside the reviewed subset if both drift from local staging.
        for drift in (text.replace("b"*64, "d"*64), text.replace("extra.cpp", "other.cpp"),
                      json.dumps(dict(changed_packaging={"src/game.cpp": "a"*64},
                                      sdk_resource_witness=sdk), indent=2)):
            with self.assertRaisesRegex(ValueError, "local manifest mismatch"):
                check(drift, drift, local_manifest=local)
        for alias in ("src/./game.cpp", "src//game.cpp", "temp/../src/game.cpp", "/src/game.cpp"):
            with self.assertRaisesRegex(ValueError, "noncanonical"):
                check(text.replace("src/extra.cpp", alias), lines.replace("src/extra.cpp", alias))
        for bad in ({"log": lines.replace("src/game.cpp", "other/src/game.cpp")},
                    {"log": lines + '\n    "src/game.cpp": "' + "c"*64 + '"'},
                    {"log": lines.replace("b"*64, "a"*64)},
                    {"metadata": text.replace("c"*64, "d"*64)},
                    {"metadata": text.replace("src/extra.cpp", "RUNTIME/XDK/bink.cpp")},
                    {"metadata": text.replace("src/extra.cpp", "src/game.cpp")},
                    {"digest": "sha256:"+"0"*64}):
            with self.assertRaises(ValueError):
                check(**bad)
