"""Privacy schema and pinned staging (no owner assets)."""
import sys
import os
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import prepare_stage_resource_watch as prepare


class DiagnosticsTest(unittest.TestCase):
    def test_pinned_staging(self):
        reference = Path(os.environ.get("BO_SDK_REFERENCE",
            str(Path(__file__).resolve().parents[3] / "XboxXBE-Recomp-reference")))
        if not reference.is_dir():
            self.skipTest("pinned SDK checkout unavailable")
        original = (reference / prepare.REL).read_text()
        result = prepare.patched(original)
        self.assertIn('#include "core/log.h"', result)
        self.assertEqual(result.count("ObserveSuccessfulOpen("), 3)
        self.assertEqual(result.count("BO_STAGE_DISC_"), 4)
        for code, status in enumerate(("kSuccess", "kObjectNameNotFound",
                                       "kAccessDenied", "kFileIsADirectory")):
            indent = "    " if not code else "        "
            self.assertIn(f"DiscOutcome(name,{code}); type >= 0)\n"
                          f'{indent}    LOGR("BO_STAGE_DISC_T%d_O{code}",type);\n'
                          f"{indent}return {status};", result)
        with self.assertRaises(ValueError):
            prepare.patched(original.replace("return kFileIsADirectory;", "return kAccessDenied;"))
        schema = 'LOGR("BO_STAGE_OPEN_DIAG_R%u_C%u_W%u_B%u_E%u_G%u",diagnostic.route,diagnostic.classification,diagnostic.reason,diagnostic.elapsedBucket,unsigned(diagnostic.episodePresent),diagnostic.overrunBucket);'
        self.assertEqual(result.count(schema), 3)
        for route in (1, 2, 3):
            self.assertIn(f"&diagnostic,{route})", result)
        for line in result.splitlines():
            if "BO_STAGE_OPEN_DIAG" in line:
                for forbidden in ("name", "path", "episode_", "atMs", "%s", "%p"):
                    self.assertNotIn(forbidden, line)
        with self.assertRaises(ValueError):
            prepare.patched(original.replace('#include "kernel/exports.h"', ""))


if __name__ == "__main__":
    unittest.main()
