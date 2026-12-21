"""Compare the offline detector with projected C++ body geometry on stdin."""
import sys
from body_pixels import PALETTE, background_samples, capture_silhouette, preview_scanlines, preview_boot_hint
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
        if not pose or scan != "exact":
            raise ValueError("Expected the projected offline body")
        if not preview_boot_hint(frame, pose):
            raise ValueError("Missing boot taper on unobstructed mesh")
        # A synthetic foreground strip removes the boots but leaves the
        # helmet, vest and split calves. It must not earn the extra hint.
        cutoff = (pose[3]-35)*w*3
        hidden = frame[:cutoff]+bytes(len(frame)-cutoff)
        partial = capture_silhouette(hidden, w, h, 0, {})
        if not partial or preview_boot_hint(hidden, partial):
            raise ValueError("Expected split calves without visible boots")
        # Same frontal geometry from the guest screen, with peer one's RGB.
        guest = frame.replace(PALETTE[0], PALETTE[1])
        other = capture_silhouette(guest, w, h, 1, {})
        if other != pose or not preview_boot_hint(guest, other, 1) or preview_boot_hint(guest, other, 0):
            raise ValueError("Guest boot hint did not respect the viewer palette")
        obscured = guest[:cutoff]+bytes(len(guest)-cutoff)
        clipped = capture_silhouette(obscured, w, h, 1, {})
        if clipped != partial or preview_boot_hint(obscured, clipped, 1):
            raise ValueError("Expected matching cropped silhouette without guest-view boots")
        poses.append((*pose, background_samples(frame, pose)))
    for yaw in (-170, -160, -150, 150, 160, 170):
        frame = stream.read(w*h*3)
        if not capture_silhouette(frame, w, h, 0, {}):
            raise ValueError(f"Missed projected body at {yaw} degrees")
    for viewer in (1, 0):
        for tint in (None, "warm", "green", "light"):
            frame = stream.read(w*h*3)
            info = {}
            pose = capture_silhouette(frame, w, h, viewer, info)
            if tint is None:
                other = {}
                wrong = capture_silhouette(frame, w, h, 1-viewer, other)
                if not pose or wrong or other.get("alternate_color_shapes") != ["opposite-idle"]:
                    raise ValueError("Projected idle color did not distinguish viewers")
            elif pose or info.get("alternate_color_shapes") != [tint]:
                raise ValueError(f"Expected diagnostic-only {tint} for viewer {viewer}")
    for side in (-1, 1):
        for z in (300, 350, 400):
            frame = stream.read(w*h*3)
            pose = capture_silhouette(frame, w, h, 0, {})
            guest = frame.replace(PALETTE[0], PALETTE[1])
            if not pose or (pose[2]-w//2)*side <= 0 or capture_silhouette(guest, w, h, 1, {}) != pose:
                raise ValueError(f"Off-axis silhouette mismatch at {side}m, depth {z}cm")
    for side in (-1, 1):
        for z in (350, 550, 650, 350, 450, 550):
            frame = stream.read(w*h*3)
            if not capture_silhouette(frame, w, h, 0, {}):
                raise ValueError(f"Angled boot projection failed at {side}, {z}cm")
    if stream.read(1) or motion([poses[0], poses[0]]):
        raise ValueError("Unexpected frame count or stationary motion")
    for a, b in zip(poses, poses[1:]):
        if not motion([a, b]) or b[2] <= a[2]:
            raise ValueError("Missed projected motion")
    print("PREVIEW_PROJECTION_PASS synthetic only; 7 poses, 6 shifts, 14 boot occlusions rejected, 6 turns, 12 off-axis views, 12 angled boot views")


if __name__ == "__main__":
    check(sys.stdin.buffer)
