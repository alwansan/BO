"""Restore read-only authored lab integration; validate every anchor before writes."""
from pathlib import Path
import argparse

HOST = "void PrivateLifecycleEvent(int code) {\n"
PROBE = '#include "original_sound_release_observer.inc"\n'
NAME = "original_sound_pool_continuity.inc"


def restore(directory: Path) -> None:
    host = directory / "host.cpp"
    probe = directory / "objective-probe.cpp"
    target = directory / NAME
    h, p = host.read_text(), probe.read_text()
    if (h.count(HOST) != 1 or p.count(PROBE) != 1 or
            "PrivateSoundPoolContinuityEvent" in h or NAME in p or target.exists()):
        raise ValueError("continuity anchor drift or duplicate instrumentation")
    implementation = Path(__file__).with_name(NAME).read_text()
    h = h.replace(HOST, HOST + "    extern void PrivateSoundPoolContinuityEvent(int);\n"
                  "    PrivateSoundPoolContinuityEvent(code);\n")
    p = p.replace(PROBE, PROBE + f'#include "{NAME}"\n')
    # No writes occur until all input files and the implementation validate.
    host.write_text(h)
    probe.write_text(p)
    target.write_text(implementation)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    restore(parser.parse_args().directory)
