"""Private remeasurement of the existing 301 captures. Output counts only."""
import json
import os
from pathlib import Path
import re
import sys
import tarfile
import tempfile

from body_pixels import background_hint, measure_capture, turn_view_hint
from runner import png_size


def extract(stream, folder):
    frames = {}
    with tarfile.open(fileobj=stream, mode="r|gz") as archive:
        for item in archive:
            match = re.fullmatch(r"(?:\./)?offline/([0-9]{2,3})-offline-body\.png", item.name)
            if not match:
                continue
            index = int(match[1])
            if (index in frames or not item.isfile() or not 0 < item.size <= 3000000
                    or len(frames) >= 24):
                raise ValueError("invalid frame")
            data = archive.extractfile(item).read()
            if png_size(data) != (960, 540):
                raise ValueError("invalid dimensions")
            path = folder / f"{index}.png"
            path.write_bytes(data)
            frames[index] = path
    ids = sorted(frames)
    if len(ids) != 24 or ids[-1]-ids[0] != 23:
        raise ValueError("incomplete window")
    return [frames[i] for i in ids]


def summarize(images):
    poses, boots = [], []
    for image in images:
        info = {}
        poses.append(measure_capture(image, 0, info, offline=True))
        boots.append(bool(info.get("boot_taper")))
    counts = dict(frames=len(images), exact=sum(map(bool, poses)), boots=sum(boots),
                  adjacent=0, shifted=0, boot_shifted=0, left=0, right=0,
                  stable=0, changed=0, unknown=0, wide_stable=0, wide_changed=0,
                  wide_unknown=0, wide_stable_boot_shift=0)
    labels = {"stable-samples": "stable", "changed-samples": "changed", "unknown": "unknown"}
    for i, (a, b) in enumerate(zip(poses, poses[1:])):
        if not a or not b or a[:2] != b[:2]:
            continue
        counts["adjacent"] += 1
        if abs(a[2]-b[2]) < max(4, a[0]//100):
            continue
        counts["shifted"] += 1
        counts["left" if b[2] < a[2] else "right"] += 1
        counts[labels[background_hint(a, b)]] += 1
        # Wider texture coverage is diagnostic only; never feeds action gates.
        wide = labels[turn_view_hint(images[i], images[i+1])]
        counts["wide_"+wide] += 1
        if boots[i] and boots[i+1]:
            counts["boot_shifted"] += 1
            counts["wide_stable_boot_shift"] += int(wide == "stable")
    return counts


if __name__ == "__main__":
    os.umask(0o077)
    with tempfile.TemporaryDirectory() as tmp:
        counts = summarize(extract(sys.stdin.buffer, Path(tmp)))
        if counts["exact"] != 15 or counts["stable"]:
            raise ValueError("prior observations not reproduced")
        print("OFFLINE_REVIEW_301", json.dumps(counts))
