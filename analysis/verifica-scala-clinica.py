# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare the 1x, 2x and 3x Dossier panels from the same controlled scene."""
from pathlib import Path
import struct

root = Path(__file__).resolve().parent / "work/gl"


def capture(name, width, height, *, native=False):
    bmp = (root / f"{width}x{height}" / name).read_bytes()
    if native:
        width, height = 640, 360
    start = struct.unpack_from("<I", bmp, 10)[0]
    if struct.unpack_from("<iiHH", bmp, 18) != (width, height, 1, 32):
        raise ValueError(f"{name}: unexpected BMP layout at {width}x{height}")
    pixels = bmp[start:]
    if len(pixels) != width * height * 4:
        raise ValueError(f"{name}: incomplete capture at {width}x{height}")
    return pixels


def rectangle(pixels, width, x, y, w, h):
    return b"".join(pixels[(i*width+x)*4:(i*width+x+w)*4] for i in range(y, y+h))


def panel(name, width, height):
    pixels = capture(name, width, height)
    if width == 960:
        # The 640 x 360 panel is centred at 1x inside a black border.
        return rectangle(pixels, width, 160, 90, 640, 360)
    return pixels


def enlarged(source, factor, width=640, height=360):
    stride = width * 4
    row = bytearray(stride * factor)
    for y in range(height):
        line = source[y*stride:(y+1)*stride]
        for offset in range(4 * factor):
            row[offset::4*factor] = line[offset % 4::4]
        yield row * factor


# Unlocked and locked medals, squad drafts, promotion forecast and damage table.
for scene, numbers in (("clinica", range(80)), ("officina", range(80)), ("dossier", (114, 125, 142, 175, 205))):
    for n in numbers:
        name = f"{scene}-{n:03}.bmp"
        source = panel(name, 960, 540)
        for factor in (2, 3):
            actual = panel(name, 640*factor, 360*factor)
            expected = b"".join(enlarged(source, factor))
            if actual != expected:
                index = next(i for i, pair in enumerate(zip(actual, expected)) if pair[0] != pair[1])
                y, x = divmod(index // 4, 640*factor)
                raise ValueError(f"{name}: {factor}x mismatch at ({x}, {360*factor-1-y})")
    print(f"GL {scene} captures={len(numbers)} scales=1,2,3 pixel_mismatches=0")

# Mission overlays are anchored to the upper right even at 960 x 540.
# Compare the opaque monitor below the medal and the weapon timer, avoiding
# the changing city behind it. The fixture switches from cooling to reloading.
monitor_frames = (68, 76, 83, 85, 87, 88, 91, 96, 100, 101, 105)
remote = {}
for n in monitor_frames:
    name = f"dossier-{n:03}.bmp"
    source = rectangle(capture(name, 960, 540), 960, 320+399, 100, 234, 28)
    standby = 85 <= n < 91 or n >= 101
    if len(set(memoryview(source).cast("I"))) < (5 if standby else 6):
        raise ValueError(f"{name}: missing monitor details")
    # Compare the title, circuit strip and balance separately from the timer.
    if n in (83, 85, 91, 101):
        remote[n] = (rectangle(source, 234, 6, 3, 62, 8),
                     rectangle(source, 234, 6, 13, 222, 11),
                     rectangle(source, 234, 156, 3, 66, 8))
    for factor in (2, 3):
        width, height = 640*factor, 360*factor
        actual = rectangle(capture(name, width, height), width, 399*factor,
                           100*factor, 234*factor, 28*factor)
        if actual != b"".join(enlarged(source, factor, 234, 28)):
            raise ValueError(f"{name}: {factor}x field monitor mismatch")
normal, paused, queued, spent = remote.values()
if len({normal[0], paused[0], queued[0]}) != 3 or spent[0] != paused[0]:
    raise ValueError("Monitor should return to standby after the single pulse")
if queued[1] != normal[1] or paused[1] == normal[1] or spent[1] != paused[1]:
    raise ValueError("Unexpected circuit forecast during remote control")
if normal[2] != queued[2] or spent[2] != queued[2] or paused[2] == spent[2]:
    raise ValueError("Expected projected balances of 100, 119, 100, 100")
print("GL remote monitor states=4 standby_after_pulse=1")
print(f"GL monitor captures={len(monitor_frames)} scales=1,2,3 pixel_mismatches=0")

# Track the actual HUD row, from cooling alone to a queued and active feed.
phases = set()
for n in (68, 74, 88):
    name = f"dossier-{n:03}.bmp"
    source = rectangle(capture(name, 960, 540), 960, 320+399, 82, 234, 16)
    phases.add(rectangle(source, 234, 102, 3, 90, 8))
    for factor in (2, 3):
        width, height = 640*factor, 360*factor
        actual = rectangle(capture(name, width, height), width, 399*factor,
                           82*factor, 234*factor, 16*factor)
        if actual != b"".join(enlarged(source, factor, 234, 16)):
            raise ValueError(f"{name}: {factor}x weapon timer mismatch")
if len(phases) != 3:
    raise ValueError("Missing or repeated weapon service phase")
print("GL weapon timer phases=3 scales=1,2,3 pixel_mismatches=0")

# Four tactical outcomes below the timer, implant and weapon panels.
# Compare only the opaque rows, excluding the two-pixel gaps over the city.
notice = "esiti-percorso.bmp"
reference = capture(notice, 960, 540)
for factor in (1, 2, 3):
    width, height = (960, 540) if factor == 1 else (640*factor, 360*factor)
    x = width - 241*factor
    rendered = capture(notice, width, height)
    ordinary = capture("dossier-083.bmp", width, height)
    clip = (width, x, 28*factor, 234*factor, 140*factor)
    if rectangle(rendered, *clip) != rectangle(ordinary, *clip):
        raise ValueError(f"{notice}: {factor}x changed an earlier HUD panel")
    for slot, age in enumerate((None, 4, 8, 12)):
        y = 168 + slot*18
        row = rectangle(reference, 960, 719, y, 234, 16)
        actual = rectangle(rendered, width, x, y*factor, 234*factor, 16*factor)
        if actual != b"".join(enlarged(row, factor, 234, 16)):
            raise ValueError(f"{notice}: row {slot+1} mismatch at {factor}x")
        pixels = memoryview(row).cast("I")
        line = pixels[14*234+3:14*234+232]
        expected = 0 if age is None else 229*(32-age)//32
        if sum(v == pixels[0] for v in line) != expected or len(set(pixels)) < 4:
            raise ValueError(f"{notice}: bad lifetime bar or text for row {slot+1}")
print("GL route reports states=4 scales=1,2,3 overlap=0 pixel_mismatches=0")

# The gun follows the implant panel as the maintenance timer appears.
# A standard Uzi keeps 14 rounds until the queued feed actually finishes.
gauge_frames = (66, 68, 74, 83, 88, 105)
for n in gauge_frames:
    name = f"dossier-{n:03}.bmp"
    top = 112 if n < 68 else 130
    source = rectangle(capture(name, 960, 540), 960, 320+399, top, 234, 36)
    bars = memoryview(rectangle(source, 234, 0, 16, 234, 1)).cast("I")
    rounds = [bars[6 + 135*i//16] for i in range(16)]
    if rounds[0] == rounds[-1] or rounds != [rounds[0]]*14 + [rounds[-1]]*2:
        raise ValueError(f"{name}: magazine should read 14/16")
    if n in (66, 68, 88, 105):
        heat = {66: 690, 68: 690, 88: 175, 105: 5}[n]
        if sum(pixel != rounds[-1] for pixel in bars[147:227]) != 80*heat//1000:
            raise ValueError(f"{name}: wrong heat bar")
    for factor in (2, 3):
        width, height = 640*factor, 360*factor
        actual = rectangle(capture(name, width, height), width, 399*factor,
                           top*factor, 234*factor, 36*factor)
        if actual != b"".join(enlarged(source, factor, 234, 36)):
            raise ValueError(f"{name}: {factor}x weapon gauge mismatch")
print(f"GL weapon gauge captures={len(gauge_frames)} scales=1,2,3 pixel_mismatches=0")

# These fixtures save the native 640 x 360 buffer before scaling.
# Compare the controls, excluding the animated scan and the credit counter.
reference = None
for width, height in ((960, 540), (1280, 720), (1920, 1080)):
    names = ("confronto-cure.bmp", "piano-cure.bmp", "cure-passo.bmp",
             "cure-danno.bmp", "cure-eccesso.bmp", "cure-limite.bmp",
             "cure-previsione.bmp", "cure-attesa.bmp")
    frames = [capture(name, width, height, native=True) for name in names]
    quotes, plan, stride, damage, over, capped, forecast, waiting = frames
    panels = [rectangle(frame, 640, 230, 360-327, 393, 113) for frame in frames]
    panels.extend(rectangle(frame, 640, 230, 360-210, 393, 136) for frame in (forecast, waiting))
    panels.extend(rectangle(frame, 640, 382, 360-67, 92, 20) for frame in (capped, forecast))
    if reference is None:
        reference = panels
    elif reference != panels:
        raise ValueError(f"Care plan panel changed at {width}x{height}")
    if panels[0] == panels[1]:
        raise ValueError("Treatment comparison did not switch to the plan")
    if panels[5] != panels[6] or panels[-1] == panels[-2]:
        raise ValueError("Forecast toggle changed the quote or failed to light up")
    for y, changed in ((116, False), (132, True), (153, False), (169, True)):
        rows = [rectangle(f, 640, 394, 360-y-10, 213, 11) for f in (forecast, waiting)]
        if any(len(set(memoryview(row).cast("I"))) < 2 for row in rows) or (rows[0] != rows[1]) != changed:
            raise ValueError(f"Wrong residual care row after editing at {y}")
    for y, h in ((67, 7), (210, 4), (327, 33)):
        if rectangle(forecast, 640, 230, 360-y-h, 410, h) != rectangle(capped, 640, 230, 360-y-h, 410, h):
            raise ValueError(f"Forecast overflow at {y}")
    for x in (236, 336):
        buttons = [rectangle(frame, 640, x, 360-308, 96, 16) for frame in (stride, damage)]
        if buttons[0] == buttons[1] or any(len(set(memoryview(b).cast("I"))) < 3 for b in buttons):
            raise ValueError(f"Missing treatment goal highlight at {x}")
    if rectangle(stride, 640, 236, 360-290, 385, 72) == rectangle(damage, 640, 236, 360-290, 385, 72):
        raise ValueError("Selecting damage did not update the quote")
    for x in (356, 410):
        for y in (242, 260):
            button = rectangle(plan, 640, x, 360-y-16, 24, 16)
            if len(set(memoryview(button).cast("I"))) < 3:
                raise ValueError(f"Missing quantity control at ({x}, {y})")
    for x, w in ((290, 34), (393, 34), (435, 68)):
        button = rectangle(capped, 640, x, 360-327, w, 15)
        if len(set(memoryview(button).cast("I"))) < 3:
            raise ValueError(f"Missing spending limit button at {x}")
    if rectangle(plan, 640, 236, 360-277, 385, 35) != rectangle(over, 640, 236, 360-277, 385, 35):
        raise ValueError("Setting a limit altered the treatment quantities")
    for x, y, w, h in ((330, 312, 60, 15), (507, 312, 116, 15), (432, 278, 188, 12)):
        before, after = (rectangle(f, 640, x, 360-y-h, w, h) for f in (plan, over))
        if before == after:
            raise ValueError(f"Missing spending limit feedback at {x}, {y}")
    if rectangle(over, 640, 432, 360-290, 188, 12) == rectangle(capped, 640, 432, 360-290, 188, 12):
        raise ValueError("Revised quote did not clear the over-limit warning")
    for y, h in ((74, 140), (327, 33)):
        for before, after in ((quotes, plan), (stride, damage), (plan, over), (over, capped)):
            if rectangle(before, 640, 230, 360-y-h, 410, h) != rectangle(after, 640, 230, 360-y-h, 410, h):
                raise ValueError(f"Care plan overflow at {width}x{height}")
print("GL care panels=8 native=640x360 modes=3 controls=10 overflow=0 pixel_mismatches=0")
