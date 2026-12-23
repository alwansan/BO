import hashlib
import io
import json
import tempfile
import unittest
from pathlib import Path
import zipfile

from verify_candidate_staging import expected_hashes, manifest_sha256, verify


class CandidateStagingTest(unittest.TestCase):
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
