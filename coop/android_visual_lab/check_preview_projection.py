"""Compare the offline detector with projected C++ body geometry on stdin."""
import sys
from body_pixels import background_samples, capture_silhouette, preview_scanlines
from local_preview import motion


def check(stream):
    w, h = 960, 540
    poses = []
    for x in (-100, -60, -30, 0, 30, 60, 100):
        frame = stream.read(w*h*3)
        info = {}
        pose = capture_silhouette(frame, w, h, 0, info)
        scan = preview_scanlines(frame, w, h)
        print("Synthetic mesh", x, "cm", info["idle_palette"], scan)
        if abs(x) == 100:
            if pose or scan != "exact" or info["idle_palette"] != "shape-mismatch":
                raise ValueError("Expected overlapping legs at the old endpoints")
            continue
        if not pose or scan != "exact":
            raise ValueError("Expected the projected offline body")
        poses.append((*pose, background_samples(frame, pose)))
    if stream.read(1) or motion([poses[0], poses[0]]):
        raise ValueError("Unexpected frame count or stationary motion")
    for a, b in zip(poses, poses[1:]):
        if not motion([a, b]) or b[2] <= a[2]:
            raise ValueError("Missed projected motion")
    print("PREVIEW_PROJECTION_PASS synthetic only; 5 poses, 4 shifts")


if __name__ == "__main__":
    check(sys.stdin.buffer)
