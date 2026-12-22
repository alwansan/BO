"""Conservative screen-space hints only. Never a gameplay acceptance gate."""
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import subprocess
from runner import png_size

# Idle ARGB from room_mod_human_presentation.hpp, read as RGB24.
# Host sees peer two; guest sees peer one. Tinted/occluded views can be missed.
PALETTE = (bytes.fromhex("40c0ff"), bytes.fromhex("ffc040"))


def silhouette(data, w, h, viewer, evidence=None, *, geometry=None):
    # Only export fixed categories. Never publish pixel coordinates or frames.
    if evidence is not None:
        evidence.pop("shape_rejection", None)
        evidence.pop("alignment_region", None)
        evidence.pop("lower_alignment", None)
    def mark(reason):
        if evidence is not None:
            evidence["idle_palette"] = reason

    if viewer not in (0, 1) or w <= h or h < 48 or len(data) != 3*w*h:
        mark("invalid-frame")
        return None
    return _color_shape(data, w, h, PALETTE[viewer], mark, evidence, geometry)


def _color_shape(data, w, h, color, mark, evidence=None, geometry=None, *, support=None):
    def reject(reason):
        if evidence is not None:
            evidence["shape_rejection"] = reason

    rows = {}
    pos = data.find(color)
    count = 0
    while pos >= 0:
        if pos % 3 == 0:
            y, x = divmod(pos // 3, w)
            rows.setdefault(y, []).append(x)
            count += 1
            if count > min(w*h//5, 120000):
                mark("excessive-area")
                return None
        pos = data.find(color, pos + 1)
    if not rows:
        mark("absent")
        return None
    mark("edge-or-incomplete")
    if support is not None:
        # Diagnostic only: ignore isolated pixels, sparse noise and thin lines.
        run = 0
        previous = -2
        for y, row in rows.items():
            run = (run + 1 if y == previous + 1 else 1) if len(row) >= 8 else 0
            previous = y
            if run >= 16:
                support.append(True)
                break
    top, bottom = min(rows), max(rows)
    height = bottom - top + 1
    if top == 0 or bottom == h-1 or height < 32 or len(rows) != height:
        return None
    left = min(row[0] for row in rows.values())
    right = max(row[-1] for row in rows.values())
    width = right - left + 1
    if left == 0 or right == w-1:
        return None
    mark("shape-mismatch")
    if not .14 <= width/height <= .43:
        return reject("aspect")
    # A single stray palette pixel can shift the bounding-box center by
    # the entire motion threshold. Require support for both horizontal edges.
    if sum(row[0] == left for row in rows.values()) < 2 or sum(
            row[-1] == right for row in rows.values()) < 2:
        return reject("isolated-edge")
    # Require several rows each of narrow head, broad vest and split legs.
    head = torso = legs = 0
    for y, row in rows.items():
        f = (y-top)/height
        span = row[-1]-row[0]+1
        centered = abs(row[0]+row[-1]-left-right) <= width*.36
        if not centered:
            if evidence is not None:
                upper = legs = boots = False
                for line, pixels in rows.items():
                    if abs(pixels[0]+pixels[-1]-left-right) > width*.36:
                        if (line-top)/height < .55:
                            upper = True
                        elif (line-top)/height < .9:
                            legs = True
                        else:
                            boots = True
                lower = legs or boots
                if lower:
                    evidence["lower_alignment"] = "legs-boots" if legs and boots else "legs" if legs else "boots"
                evidence["alignment_region"] = "both" if upper and lower else "upper" if upper else "lower"
            return reject("alignment")
        if f < .15 and .3*width <= len(row) <= span <= .8*width:
            head += 1
        if .22 <= f <= .47 and len(row) >= .65*width:
            torso += 1
        if .6 <= f <= .9 and len(row) >= .28*width and span <= .95*width:
            gaps = [i for i in range(1, len(row)) if row[i]-row[i-1] > 1]
            if len(gaps) == 1 and min(gaps[0], len(row)-gaps[0]) >= .12*width:
                legs += 1
    if head >= .07*height and torso >= .13*height and legs >= .14*height:
        mark("silhouette")
        if geometry is not None:
            geometry.extend((top, width))
        return (w, h, (left+right)//2, bottom)
    return reject("head" if head < .07*height else "vest" if torso < .13*height else "split-legs")


# Both idle RGB triplets use the same three distinct channel levels.
# Snap small rounding differences only for a separate diagnostic pass.
_NEAR_LEVELS = bytes(next((v for v in PALETTE[0] if abs(v-i) <= 4), i) for i in range(256))


# Test a single standard linear-to-sRGB transfer on the three idle levels
# (64,192,255 -> 137,225,255). Reversing R/B also equals the other peer's
# palette, so a reversed match alone cannot diagnose channel order.
_SRGB = (bytes.fromhex("89e1ff"), bytes.fromhex("ffe189"))


def alternate_color_shapes(data, w, h, viewer, evidence=None):
    # Called only after frame validation by silhouette. Return labels only:
    # alternate pixels must never contribute a pose or trigger an action.
    candidates = (("opposite-idle", PALETTE[1-viewer]),
                  ("srgb", _SRGB[viewer]), ("opposite-srgb", _SRGB[1-viewer]))
    # Match ModHumanPadIntentColor's integer average. Diagnostics only.
    candidates += tuple((label, bytes((a+b)//2 for a, b in zip(PALETTE[viewer], tint)))
                        for label, tint in (("warm", b"\xff@@"), ("green", b"@\xff@"),
                                            ("light", b"\xff\xff\xff")))
    matches = []
    for label, color in candidates:
        support = []
        info = {}
        pose = _color_shape(data, w, h, color, lambda _: None, info, support=support)
        if pose:
            matches.append(label)
        elif support and evidence is not None:
            evidence.setdefault("alternate_color_rejections", {})[label] = info.get(
                "shape_rejection", "edge-or-incomplete")
    return matches


def capture_silhouette(data, w, h, viewer, evidence, *, geometry=None):
    if evidence is not None:
        for key in ("near_idle_palette", "alternate_color_shapes", "alternate_color_rejections"):
            evidence.pop(key, None)
    pose = silhouette(data, w, h, viewer, evidence, geometry=geometry)
    if not pose and evidence is not None and evidence.get("idle_palette") in (
            "absent", "edge-or-incomplete", "shape-mismatch"):
        secondary = {}
        silhouette(data.translate(_NEAR_LEVELS), w, h, viewer, secondary)
        evidence["near_idle_palette"] = secondary["idle_palette"]
        if secondary["idle_palette"] != "silhouette":
            alternatives = alternate_color_shapes(data, w, h, viewer, evidence)
            if alternatives:
                evidence["alternate_color_shapes"] = alternatives
    # Never use rounded colors for displacement, background or action gates.
    return pose


def background_samples(data, pose):
    # Private samples away from the detected body, screen edges and lower HUD.
    # Reject textureless patches: a blank wall cannot distinguish a camera pan.
    w, h, center, _ = pose
    patches = {}
    for col in (20, 35, 65, 80):
        x = w*col//100
        if abs(x-center) <= .22*h + 6:
            continue
        for row in (27, 40, 53):
            y = h*row//100
            tile = b"".join(data[3*((y+j)*w+x-6):3*((y+j)*w+x+6)] for j in range(-6, 6))
            # Keep the original green texture threshold for admission.
            if sum(abs(tile[i]-tile[i-3]) >= 12 for i in range(1, 432, 3) if i % 36 != 1) >= 16:
                patches[col, row] = tile
    return patches


def background_hint(a, b, *, diagnostic=None):
    def unknown(reason):
        if diagnostic is not None:
            diagnostic["passive_background_unknown"] = reason
        return "unknown"

    if diagnostic is not None:
        diagnostic.pop("passive_background_unknown", None)
    if not a or not b or len(a) < 5 or len(b) < 5:
        return unknown("missing-pose")
    if a[:2] != b[:2]:
        return unknown("different-size")
    common = a[4].keys() & b[4].keys()
    if not common:
        if not a[4] and not b[4]:
            return unknown("no-texture-both")
        if not a[4] or not b[4]:
            return unknown("no-texture-before" if not a[4] else "no-texture-after")
        return unknown("disjoint-tiles")
    if len(common) == 1:
        return unknown("one-tile")
    if len({col for col, row in common}) < 2:
        return unknown("one-column")
    if len({row for col, row in common}) < 2:
        return unknown("one-row")
    for k in common:
        left, right = a[4][k], b[4][k]
        # Turn and offline review probes also use this helper with 144
        # single-channel values. Never mix the two layouts or count bytes
        # as independent pixels in a full RGB tile.
        if len(left) != len(right) or len(left) not in (144, 432):
            return unknown("tile-layout")
        stride = len(left) // 144
        matches = sum(all(abs(left[i+c]-right[i+c]) <= 8 for c in range(stride))
                      for i in range(0, len(left), stride))
        if matches < 130:
            return "changed-samples"
    return "stable-samples"


def _turn_patches(data, w, h):
    # Look-only diagnostic. A 12px tile often falls entirely between wall
    # edges. Sample a wider area at the same 144-value budget per tile,
    # including horizontal edges. Keep passive motion tests independent.
    step = max(3, h // 100) | 1  # avoid sampling only one parity of a fine pattern
    patches = {}
    for col in (18, 25, 32, 68, 75, 82):
        x = w*col//100
        for row in (23, 35, 47):
            y = h*row//100
            tile = tuple(data[3*((y+j*step)*w+x+i*step)+1]
                         for j in range(-6, 6) for i in range(-6, 6))
            edges = sum(abs(value-tile[k-1]) >= 12 for k, value in enumerate(tile) if k % 12)
            edges += sum(abs(tile[k]-tile[k-12]) >= 12 for k in range(12, 144))
            if edges >= 16:
                patches[col, row] = tile
    return patches


def turn_view_hint(before, after):
    # No body required. Compare texture in the upper scene, away from
    # the weapon and outer HUD. Changes may also come from animation.
    # Neither the samples nor this label can establish rotation or motion.
    def sample(path):
        w, h = png_size(path.read_bytes())
        if w <= h or h < 320 or w*h > 4096*2160:
            return None
        data = subprocess.check_output(
            ["ffmpeg", "-v", "error", "-i", str(path), "-frames:v", "1",
             "-threads", "1", "-pix_fmt", "rgb24", "-f", "rawvideo", "-"],
            stderr=subprocess.DEVNULL, timeout=12)
        if len(data) != w*h*3:
            return None
        return (w, h, w//2, 0, _turn_patches(data, w, h))
    try:
        a, b = sample(before), sample(after)
        if not a or not b or a[:2] != b[:2]:
            return "unknown"
        common = a[4].keys() & b[4].keys()
        if not all(len({y for x, y in common if (x < 50) == left}) >= 2
                   for left in (True, False)):
            return "unknown"
        return background_hint(a, b)
    except (OSError, ValueError, subprocess.SubprocessError):
        return "unknown"


def preview_scanlines(data, w, h):
    """Match the offline BGRA probe's row fractions on RGB screenshots.

    Presentation may rescale, letterbox or filter the source. These counts
    never identify a body or match a screenshot to a particular GPU frame.
    """
    if not 64 <= w <= 4096 or not 16 <= h < w or len(data) != 3*w*h:
        return "invalid"
    exact = reverse = 0
    for i in range(16):
        start = ((2*i+1)*h//32)*w*3
        for offset in range(start, start+w*3, 3):
            if data[offset+1] != 192:
                continue
            exact += data[offset] == 64 and data[offset+2] == 255
            reverse += data[offset] == 255 and data[offset+2] == 64
    if exact >= 8:
        return "both" if reverse >= 8 else "exact"
    return "reversed" if reverse >= 8 else "miss"


def preview_boot_hint(data, pose, viewer=0):
    """Secondary frontal mesh check. Split calves alone can survive a low wall."""
    w, h, center, bottom = pose
    if viewer not in (0, 1) or len(data) != w*h*3 or not 0 < bottom < h:
        return False
    color = PALETTE[viewer]
    # Only called after the exact silhouette check: its rows are contiguous.
    def widths(y):
        row = data[y*w*3:(y+1)*w*3]
        xs = [x for x in range(w) if row[x*3:x*3+3] == color]
        gaps = [i for i in range(1, len(xs)) if xs[i] > xs[i-1]+1]
        if len(gaps) != 1 or not xs[0] < center < xs[-1]:
            return None
        return gaps[0], len(xs)-gaps[0]
    first = data.find(color)
    while first >= 0 and first % 3:
        first = data.find(color, first+1)
    if first < 0:
        return False
    height = bottom+1-first//(3*w)
    if height < 64:
        return False
    calves = [widths(bottom-round(height*f)) for f in (.18, .20, .22)]
    boots = [widths(bottom-i) for i in range(3)]
    if not all(calves+boots):
        return False
    for side in (0, 1):
        calf = sorted(pair[side] for pair in calves)[1]
        boot = sorted(pair[side] for pair in boots)[1]
        if not 0.45*calf <= boot <= 0.93*calf:
            return False
    return True


def preview_bands(data, w, h):
    """Normalized side bands matching the Vulkan probe. Diagnostic only."""
    if w < 64 or h < 16 or len(data) != w*h*3:
        return "invalid"
    dark = edges = total = 0
    for row in range(3, 9):
        y = (2*row+1)*h//32
        for x in range(w):
            col = x*100//w
            if 15 <= col < 33 or 67 <= col < 85:
                i = 3*(y*w+x)
                total += 1
                dark += max(data[i:i+3]) < 16
                edges += abs(data[i+1]-data[i-2]) >= 12
    if dark*100 >= total*95:
        return "dark"
    return "textured" if edges*100 >= total*3 else "low-detail"


def measure_capture(path, viewer, evidence=None, *, offline=False):
    if evidence is not None:
        # Decode can fail before capture_silhouette resets previous hints.
        for key in ("shape_rejection", "alignment_region", "lower_alignment", "near_idle_palette", "alternate_color_shapes",
                    "alternate_color_rejections", "screen_scanlines", "screen_bands", "boot_taper"):
            evidence.pop(key, None)
        evidence["idle_palette"] = "decode-failed"
    try:
        w, h = png_size(path.read_bytes())
        if w*h > 4096*2160:
            return None
        data = subprocess.check_output(
            ["ffmpeg", "-v", "error", "-i", str(path), "-frames:v", "1",
             "-threads", "1", "-pix_fmt", "rgb24", "-f", "rawvideo", "-"],
            stderr=subprocess.DEVNULL, timeout=12)
        geometry = []  # Private exact-palette measurements, never included in evidence.
        pose = capture_silhouette(data, w, h, viewer, evidence, geometry=geometry)
        if offline and viewer == 0 and evidence is not None:
            evidence["screen_scanlines"] = preview_scanlines(data, w, h)
            evidence["screen_bands"] = preview_bands(data, w, h)
        if evidence is not None and (pose or (offline and viewer == 0)):
            evidence["boot_taper"] = bool(pose and preview_boot_hint(data, pose, viewer))
        return (*pose, background_samples(data, pose), *geometry) if pose else None
    except (OSError, ValueError, subprocess.SubprocessError):
        return None


def summarize_motion(active, before, after):
    # Older five-field samples have background tiles but no edge geometry.
    # They cannot establish a complete view or corroborate a center shift.
    def complete(pose):
        return bool(pose and len(pose) == 7)
    a, b = (pair[1-active] if len(pair) == 2 else None for pair in (before, after))
    comparable = complete(a) and complete(b) and a[:2] == b[:2]
    shifted = False
    if comparable:
        threshold = max(4, a[0]//100)
        shifted = abs(a[2]-b[2]) >= threshold
        # Hiding one arm shifts the bounding center of a stationary
        # body. Recover both edges from the floor-rounded midpoint.
        left = b[2] - (b[6]-1)//2 - (a[2] - (a[6]-1)//2)
        right = left + b[6] - a[6]
        shifted = shifted and left * right > 0 and min(abs(left), abs(right)) >= max(2, threshold//3)
        # A stationary body losing its boots can retain split calves.
        # Require head translation or consistent perspective scaling too.
        dy = b[3]-a[3]
        if abs(dy) >= threshold:
            head, width = b[5]-a[5], b[6]-a[6]
            # A corner can hide both feet and one arm. Scaling alone must
            # move opposite edges apart or together, not leave one fixed.
            shifted |= ((head*dy > 0 and abs(head) >= threshold)
                        or (left*right < 0 and width*dy > 0 and abs(width) >= max(2, threshold//3)))
    diagnostic = {}
    if comparable and not shifted:
        # Describe the failed endpoint check without exporting pixel geometry
        # or allowing a partial edge change to count as displacement.
        horizontal = abs(a[2]-b[2]) >= threshold
        vertical = abs(dy) >= threshold
        diagnostic["passive_shift_rejection"] = (
            "both-uncorroborated" if horizontal and vertical else
            "edges-uncorroborated" if horizontal else
            "height-uncorroborated" if vertical else "below-threshold")
    background = background_hint(a, b, diagnostic=diagnostic)
    return {**diagnostic, "both_views_before": len(before) == 2 and all(map(complete, before)),
            "both_views_after": len(after) == 2 and all(map(complete, after)),
            "passive_background": background,
            "passive_view_comparable": comparable,
            "passive_view_shift": shifted}
