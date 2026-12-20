"""Private remeasurement of the existing 301 captures. Output counts only."""
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tarfile
import tempfile

from body_pixels import background_hint, measure_capture, turn_view_hint
from runner import png_size


def scene_tiles(image):
    # A fixed grid in the two side bands, independent of apparent motion.
    # Skip the center, edge controls and lower weapon. No best-match search.
    data = subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(image),
        "-frames:v", "1", "-threads", "1", "-pix_fmt", "rgb24", "-f", "rawvideo", "-"],
        timeout=12, stderr=subprocess.DEVNULL)
    if len(data) != 960*540*3:
        return {}
    green = data[1::3]
    tiles = {}
    for x in (*range(144, 313, 24), *range(648, 817, 24)):
        for y in range(108, 301, 24):
            values = b"".join(green[j*960+x-12:j*960+x+12:2] for j in range(y-12, y+12, 2))
            # Require sustained contrast along either axis, not a single outlier.
            if sum(abs(v-values[i-1]) >= 8 for i,v in enumerate(values) if i%12) + sum(
                    abs(values[i]-values[i-12]) >= 8 for i in range(12,144)) >= 12:
                tiles[x,y] = values
    return tiles


def scene_hint(a, b):
    common = a.keys() & b.keys()
    for left in (True, False):
        side = [(x,y) for x,y in common if (x < 480) == left]
        if len(side) < 4 or len({x for x,y in side}) < 2 or len({y for x,y in side}) < 2:
            return "unknown"
    return background_hint((960,540,0,0,a), (960,540,0,0,b))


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


def summarize(images, *, grid_only=False):
    poses, boots = [], []
    for image in images:
        info = {}
        poses.append(measure_capture(image, 0, info, offline=True))
        boots.append(bool(info.get("boot_taper")))
    counts = dict(frames=len(images), exact=sum(map(bool, poses)), boots=sum(boots),
                  adjacent=0, shifted=0, boot_shifted=0, left=0, right=0,
                  stable=0, changed=0, unknown=0, wide_stable=0, wide_changed=0,
                  wide_unknown=0, wide_stable_boot_shift=0,
                  grid_stable=0, grid_unknown=0, grid_changed=0, grid_stable_boot_shift=0)
    grid = {}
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
        if not grid_only:
            wide = labels[turn_view_hint(images[i], images[i+1])]
            counts["wide_"+wide] += 1
        for j in (i, i+1):
            if j not in grid:
                grid[j] = scene_tiles(images[j])
        dense = labels[scene_hint(grid[i], grid[i+1])]
        counts["grid_"+dense] += 1
        if boots[i] and boots[i+1]:
            counts["boot_shifted"] += 1
            if not grid_only:
                counts["wide_stable_boot_shift"] += int(wide == "stable")
            counts["grid_stable_boot_shift"] += int(dense == "stable")
    return counts


if __name__ == "__main__":
    os.umask(0o077)
    with tempfile.TemporaryDirectory() as tmp:
        counts = summarize(extract(sys.stdin.buffer, Path(tmp)), grid_only=True)
        if counts["exact"] != 15 or counts["shifted"] != 6 or counts["boot_shifted"] != 4:
            raise ValueError("prior observations not reproduced")
        print("OFFLINE_GRID_301", json.dumps({k:v for k,v in counts.items() if k.startswith("grid_")}))
