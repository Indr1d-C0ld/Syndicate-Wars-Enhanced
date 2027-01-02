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
for notice, ages in (("esiti-percorso.bmp", (None, 4, 8, 12)), ("esiti-tempo.bmp", (0, 0, 1, 1)),
                     ("esiti-varchi.bmp", (0, 0)), ("esiti-stima.bmp", (0, 0, 1)),
                     ("esiti-scelta.bmp", (0, 0, 1)), ("esiti-vantaggio.bmp", (0, 0, 1)), ("esiti-mirato.bmp", (0, 0, 1)),
                     ("esiti-coda.bmp", (0, 0, 1)), ("esiti-separa.bmp", (0, 1, 2)),
                     ("esiti-annulla.bmp", (0, 0, 0)),
                     ("esiti-richieste.bmp", (None,)*4), ("esiti-macerie.bmp", (0, 0, 1)),
                     ("esiti-filtro.bmp", (0, 0, 1)), ("esiti-pulito.bmp", (0, 0, 1)),
                     ("esiti-fuoco.bmp", (None,)*4),
                     ("esiti-fondo.bmp", (0, 8, 16, 0)), ("esiti-flusso.bmp", (0, 8, 16, 24))):
    reference = capture(notice, 960, 540)
    for factor in (1, 2, 3):
        width, height = (960, 540) if factor == 1 else (640*factor, 360*factor)
        x = width - 241*factor
        rendered = capture(notice, width, height)
        ordinary = capture("dossier-083.bmp", width, height)
        clip = (width, x, 28*factor, 234*factor, 140*factor)
        if rectangle(rendered, *clip) != rectangle(ordinary, *clip):
            raise ValueError(f"{notice}: {factor}x changed an earlier HUD panel")
        for slot, age in enumerate(ages):
            y = 168 + slot*18
            row = rectangle(reference, 960, 719, y, 234, 16)
            actual = rectangle(rendered, width, x, y*factor, 234*factor, 16*factor)
            if actual != b"".join(enlarged(row, factor, 234, 16)):
                raise ValueError(f"{notice}: row {slot+1} mismatch at {factor}x")
            pixels = memoryview(row).cast("I")
            line = pixels[14*234+3:14*234+232]
            expected = 0 if age is None else 229*(32-age)//32
            # Withdrawal uses the same white for the badge, message and timer.
            neutral = notice == "esiti-annulla.bmp" and slot == 2
            colours_ok = len(set(pixels)) == 3 if neutral else len(set(pixels)) >= 4
            if list(line) != [pixels[0]]*expected + [pixels[3]]*(229-expected) or not colours_ok:
                raise ValueError(f"{notice}: bad lifetime bar or text for row {slot+1}")
print("GL route reports states=4 scales=1,2,3 overlap=0 pixel_mismatches=0")
print("GL speed decisions states=4 scales=1,2,3 overlap=0 pixel_mismatches=0")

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
             "cure-previsione.bmp", "cure-attesa.bmp", "cure-cronologia.bmp")
    frames = [capture(name, width, height, native=True) for name in names]
    quotes, plan, stride, damage, over, capped, forecast, waiting, history = frames
    panels = [rectangle(frame, 640, 230, 360-327, 393, 113) for frame in frames]
    panels.extend(rectangle(frame, 640, 230, 360-210, 393, 136) for frame in (forecast, waiting, history))
    panels.extend(rectangle(frame, 640, 0, 0, 640, 30) for frame in frames[1:])
    panels.extend(rectangle(frame, 640, 382, 360-67, 92, 20) for frame in (capped, forecast))
    if reference is None:
        reference = panels
    elif reference != panels:
        raise ValueError(f"Care plan panel changed at {width}x{height}")
    if panels[0] == panels[1]:
        raise ValueError("Treatment comparison did not switch to the plan")
    if panels[5] != panels[6] or panels[-1] == panels[-2]:
        raise ValueError("Forecast toggle changed the quote or failed to light up")
    if panels[4] != panels[8]:
        raise ValueError("Undo failed to restore the over-limit quote")
    for x in (16, 118):
        button = rectangle(history, 640, x, 360-355, 96, 20)
        if len(set(memoryview(button).cast("I"))) < 4:
            raise ValueError(f"Missing enabled history control at {x}")
    if rectangle(history, 640, 118, 5, 96, 20) == rectangle(waiting, 640, 118, 5, 96, 20):
        raise ValueError("Undo did not enable redo")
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
    for y, h in ((74, 140), (327, 3), (330, 30)):
        for before, after in ((quotes, plan), (stride, damage), (plan, over), (over, capped)):
            if y == 330 and before is quotes:  # Plans have their own footer.
                continue
            if rectangle(before, 640, 230, 360-y-h, 410, h) != rectangle(after, 640, 230, 360-y-h, 410, h):
                raise ValueError(f"Care plan overflow at {width}x{height}")
print("GL care panels=9 native=640x360 modes=3 controls=12 overflow=0 pixel_mismatches=0")

# The triage scene has two patients with multiple injuries, one in
# physiotherapy alone and a healthy fourth agent. Read each pip separately.
reference = None
grades = ((3, 0, 2, 0, 0), (0, 3, 0, 3, 0), (0,)*5, (0,)*5)
for width, height in ((960, 540), (1280, 720), (1920, 1080)):
    frame = capture("triage.bmp", width, height, native=True)
    board = rectangle(frame, 640, 0, 0, 640, 318)
    if reference is not None and reference != board:
        raise ValueError(f"Triage panel changed at {width}x{height}")
    reference = board
    empty = rectangle(frame, 640, 155, 360-251, 12, 4)
    for a, row in enumerate(grades):
        y = 104 + 40*a
        for z, grade in enumerate(row):
            for i in range(3):
                pip = rectangle(frame, 640, 155+62*z+14*i, 360-y-27, 12, 4)
                if (pip != empty) != (i < grade) or len(set(memoryview(pip).cast("I"))) != 1:
                    raise ValueError(f"Incorrect triage bar at agent {a+1}, zone {z}, pip {i}")
        for x in (475, 543):
            field = rectangle(frame, 640, x, 360-y-22, 32, 8)
            if len(set(memoryview(field).cast("I"))) < 2:
                raise ValueError(f"Missing triage figure for agent {a+1} at {x}")
print("GL triage slots=4 zones=20 pips=60 modes=3 pixel_mismatches=0")

# Read the rendered values as 5 x 7 glyphs. In particular the projected
# balance changes sign with veteran support in this 4,500-credit fixture.
digits = ((62, 81, 73, 69, 62), (0, 66, 127, 64, 0), (98, 81, 73, 73, 70),
          (34, 65, 73, 73, 54), (24, 20, 18, 127, 16), (39, 69, 69, 69, 57),
          (62, 73, 73, 73, 50), (1, 113, 9, 5, 3), (54, 73, 73, 73, 54),
          (38, 73, 73, 73, 62), (8,)*5, (8, 8, 62, 8, 8), (0,)*5,
          (1, 1, 127, 1, 1), (35, 19, 8, 100, 98), (38, 73, 73, 73, 50),
          (62, 65, 65, 65, 34), (126, 9, 9, 9, 126), (127, 9, 25, 41, 70),
          (62, 65, 65, 65, 62), (127, 65, 65, 34, 28), (0, 65, 34, 20, 8),
          (65, 65, 127, 65, 65), (127, 2, 12, 2, 127), (127, 64, 64, 64, 64),
          (31, 32, 64, 32, 31), (127, 4, 8, 16, 127), (127, 73, 73, 73, 65),
          (63, 64, 64, 64, 63), (127, 9, 9, 9, 6),
          (97, 81, 73, 69, 67), (127, 73, 73, 73, 54), (99, 20, 8, 20, 99),
          (62, 65, 73, 73, 122), (64, 32, 16, 8, 4),
          (127, 9, 9, 9, 1), (127, 8, 20, 34, 65),
          (3, 4, 120, 4, 3), (62, 65, 81, 33, 94), (127, 8, 8, 8, 127))


def check_text(frame, x, y, expected, *, hud=False, threshold=90):
    for offset, ch in enumerate(expected):
        # GL captures store the HUD top down, native menu surfaces bottom up.
        tile = rectangle(frame, 960 if hud else 640, x+offset*6, y if hud else 360-y-7, 5, 7)
        glyph = digits["0123456789-+ T%SCAROD>IMLVNEUPZBXG/FKYQH".index(ch)]
        for i in range(35):
            lit = max(tile[4*i:4*i+3]) > threshold
            bit = i//5 if hud else 6-i//5
            if lit != bool(glyph[i % 5] & (1 << bit)):
                raise ValueError(f"Expected {expected!r} at ({x}, {y})")


# The four full rows have already been compared at all three scales.
reports = capture("esiti-percorso.bmp", 960, 540)
# VIA INVARIATA uses the first column of the estimate field.
for slot, estimate in enumerate(("      ", "T-7%  ", "T+4%  ", "     ")):
    x = 508 if slot == 3 else 502
    check_text(reports, 960-640+x, 172+18*slot, estimate, hud=True)
print("GL route time estimates flank=-7% breach=+4% queued=blank unchanged=blank")

speed = capture("esiti-tempo.bmp", 960, 540)
for slot, estimate in enumerate(("T-7%", "T 0%", "T+4%", "T-4%")):
    y = 172+18*slot
    check_text(speed, 960-640+502, y, estimate, hud=True)
    if slot in (1, 2):
        check_text(speed, 960-640+430, y, "SCARTATA", hud=True)
print("GL speed results accepted=-7%,-4% declined=0%,+4%")

pair = capture("esiti-varchi.bmp", 960, 540)
for slot, (decision, estimate) in enumerate((("SCARTATA", "T+4%"), ("CODA 0>1", "T-4%"))):
    y = 172+18*slot
    check_text(pair, 960-640+430, y, decision, hud=True)
    check_text(pair, 960-640+502, y, estimate, hud=True)
print("GL breach split peers=0>1 declined=+4% busy=-4% scales=1,2,3 overlap=0 pixel_mismatches=0")

preview = capture("esiti-stima.bmp", 960, 540)
for slot, estimate in enumerate(("T+4%", "T-4%", "T-7%")):
    y = 172+18*slot
    check_text(preview, 960-640+430, y, "STIMA V 0>1" if slot < 2 else "STIMA LATO", hud=True)
    check_text(preview, 960-640+502, y, estimate, hud=True)
print("GL previews breaches=2 flanks=1 estimates=+4%,-4%,-7% scales=1,2,3 overlap=0 pixel_mismatches=0")

# Manual selection frames 02. The largest eligible saving belongs to 03.
focused = capture("esiti-scelta.bmp", 960, 540)
saving = capture("esiti-vantaggio.bmp", 960, 540)
for view, selected in ((focused, 1), (saving, 2)):
    for slot in range(3):
        y = 168+18*slot
        before = rectangle(preview, 960, 719, y, 234, 16)
        after = rectangle(view, 960, 719, y, 234, 16)
        changed = {(j % 234, j // 234) for j in range(234*16)
                   if before[4*j:4*j+4] != after[4*j:4*j+4]}
        border = {(x, v) for x in range(6, 24) for v in range(2, 13)
                  if x in (6, 23) or v in (2, 12)} if slot == selected else set()
        if changed != border:
            raise ValueError(f"Unexpected squad focus frame on slot {slot+1}")
print("GL squad savings slot=03 time=-7% border=54 scales=1,2,3 overlap=0 pixel_mismatches=0")
print("GL squad focus slot=02 border=54 scales=1,2,3 overlap=0 pixel_mismatches=0")

# Only the requested agent receives a decision. Its row must match
# the busy-gate result, while both surrounding estimates stay intact.
targeted = capture("esiti-mirato.bmp", 960, 540)
for slot in range(3):
    clip = (960, 719, 168+18*slot, 234, 16)
    expected = pair if slot == 1 else focused
    if rectangle(targeted, *clip) != rectangle(expected, *clip):
        raise ValueError(f"Unexpected targeted speed result for slot {slot+1}")
check_text(targeted, 960-640+430, 190, "CODA 0>1", hud=True)
print("GL targeted speed slot=02 peers=0>1 time=-4% untouched=01,03 scales=1,2,3 pixel_mismatches=0")

road = capture("esiti-fondo.bmp", 960, 540)
for slot, (status, estimate) in enumerate((("STIMA LATO", "T-7%"), ("ORA LATO", "T 0%"),
                                          ("ORA LATO", "T+7%"), ("ORA V 0>1", "T 0%"))):
    y = 172+18*slot
    check_text(road, 960-640+408, y, "03" if slot < 3 else "01", hud=True)
    check_text(road, 960-640+430, y, status.ljust(11), hud=True)
    check_text(road, 960-640+502, y, estimate, hud=True)
    if slot < 3:
        check_text(road, 960-640+540, y, " 1168 >  1168", hud=True)
print("GL live previews agent=03 times=-7%,0%,+7% units=1168 breach=0>1 scales=1,2,3 pixel_mismatches=0")


def text_colours(frame, x, y, width):
    area = rectangle(frame, 960, 960-640+x, y, width, 7)
    return {area[k:k+3] for k in range(0, len(area), 4) if max(area[k:k+3]) > 90}


# The opening can be quicker on paper but have more agents headed for it.
traffic = capture("esiti-flusso.bmp", 960, 540)
colours = [text_colours(road, 502, 172+18*i, 24) for i in range(3)]
if not all(len(c) == 1 for c in colours) or len(set.union(*colours)) != 3:
    raise ValueError("Missing or repeated travel time colours")
for slot, (counts, hue) in enumerate((("0>1", 2), ("0>0", 1), ("1>0", 0), ("0>3", 2))):
    y = 172+18*slot
    status = "ORA V " if slot else "STIMA V "
    check_text(traffic, 960-640+408, y, "02", hud=True)
    check_text(traffic, 960-640+430, y, (status+counts).ljust(11), hud=True)
    check_text(traffic, 960-640+502, y, "T-4%", hud=True)
    check_text(traffic, 960-640+540, y, " 1507 >  1452", hud=True)
    if (text_colours(traffic, 430+6*len(status), y, 18) != colours[hue] or
            text_colours(traffic, 502, y, 24) != colours[0]):
        raise ValueError(f"Incorrect traffic or time colour in row {slot+1}")
print("GL live gates agent=02 peers=0>1,0>0,1>0,0>3 time=-4% hues=3 scales=1,2,3 pixel_mismatches=0")

# Two agents heading for the same breach could split up by walking
# 4% longer. The quicker flank on row 03 cannot relieve the crossing.
def check_quieter(frame):
    for slot in range(3):
        y = 172+18*slot
        check_text(frame, 320+408, y, f"{slot+1:02d}", hud=True)
        if slot == 2:
            if rectangle(frame, 960, 719, y-4, 234, 16) != rectangle(preview, 960, 719, y-4, 234, 16):
                raise ValueError("A flank was highlighted instead of a quieter breach")
            continue
        check_text(frame, 320+430, y, "STIMA V 1>0", hud=True)
        check_text(frame, 320+502, y, "T+4%", hud=True)
        check_text(frame, 320+540, y, " 1452 >  1507", hud=True)
        if text_colours(frame, 478, y, 18) != colours[0] or text_colours(frame, 502, y, 24) != colours[2]:
            raise ValueError("Traffic and time need opposite colours for a slower, quieter breach")
        before = rectangle(preview, 960, 725, y-2, 18, 11)
        after = rectangle(frame, 960, 725, y-2, 18, 11)
        white = rectangle(focused, 960, 725, 188, 1, 1)
        for k in range(18*11):
            border = k % 18 in (0, 17) or k // 18 in (0, 10)
            expected = white if slot == 0 and border else before[k*4:k*4+4]
            if after[k*4:k*4+4] != expected:
                raise ValueError(f"Incorrect quieter breach frame at slot {slot+1}")


check_quieter(capture("esiti-coda.bmp", 960, 540))
print("GL squad traffic slot=01 peers=1>0 time=+4% border=54 scales=1,2,3 overlap=0 pixel_mismatches=0")

# One turn after the split, agent 02 still has a live forecast. Its
# queue has reversed. A third walker keeps the original flank estimate.
def check_split(frame):
    for slot, (status, time, length) in enumerate((
            ("VARCO 1>0", "T+4%", " 1452 >  1507"),
            ("ORA V 0>1", "T+4%", " 1452 >  1507"),
            ("STIMA LATO", "T-7%", " 1168 >  1168"))):
        y = 172+18*slot
        check_text(frame, 320+430, y, status.ljust(11), hud=True)
        check_text(frame, 320+502, y, time, hud=True)
        check_text(frame, 320+540, y, length, hud=True)
        badge = (960, 725, y-2, 18, 11)
        if rectangle(frame, *badge) != rectangle(preview, *badge):
            raise ValueError(f"Stale frame or changed agent number after split at {slot+1}")
        if text_colours(frame, 502, y, 24) != colours[0 if slot == 2 else 2]:
            raise ValueError(f"Incorrect time colour after split at {slot+1}")
    if text_colours(frame, 430, 172, 54) != colours[0] or text_colours(frame, 466, 190, 18) != colours[2]:
        raise ValueError("Gate decision and updated queue must have opposite colours")


check_split(capture("esiti-separa.bmp", 960, 540))
print("GL squad split slot=01 peers=1>0 time=+4% updated=02:0>1 flank=03 scales=1,2,3 overlap=0 pixel_mismatches=0")

# The first two searches have finished, only the last one is withdrawn.
def check_cancelled(frame):
    for slot in range(2):
        clip = (960, 719, 168+18*slot, 234, 16)
        if rectangle(frame, *clip) != rectangle(preview, *clip):
            raise ValueError(f"Withdrawal changed a completed preview on slot {slot+1}")
    check_text(frame, 320+408, 208, "03", hud=True)
    check_text(frame, 320+430, 208, "RICERCA", hud=True)
    check_text(frame, 320+502, 208, "       ", hud=True)
    check_text(frame, 320+557, 208, "ANNULLATA", hud=True)
    if text_colours(frame, 430, 208, 192) != colours[1]:
        raise ValueError("The cancelled request must use neutral text")
    if rectangle(frame, 960, 725, 206, 18, 11) != rectangle(preview, 960, 725, 206, 18, 11):
        raise ValueError("Stale frame around cancelled request")


check_cancelled(capture("esiti-annulla.bmp", 960, 540))
print("GL squad cancelled slot=03 unchanged=01,02 scales=1,2,3 overlap=0 pixel_mismatches=0")

# A pending search shows its request and no time, distance or lifetime bar.
pending_colour = text_colours(preview, 430, 172, 42)
if len(pending_colour) != 1 or pending_colour in colours:
    raise ValueError("A pending request needs a distinct forecast colour")
background = rectangle(preview, 960, 722, 168, 1, 1)


def check_heading(frame, slot, status, hue, selected=False, x=430):
    y = 172+18*slot
    check_text(frame, 320+408, y, f"{slot+1:02d}", hud=True)
    check_text(frame, 320+x, y, status.ljust(12), hud=True)
    if text_colours(frame, x, y, 72) != hue or text_colours(frame, 408, y, 12) != colours[1]:
        raise ValueError(f"Incorrect number or label colour for {status} at slot {slot+1}")
    strip = rectangle(frame, 960, 719, y-4, 2, 16)
    if strip[:3] not in hue or strip != strip[:4]*32:
        raise ValueError(f"Incorrect status strip for {status} at slot {slot+1}")
    badge = rectangle(frame, 960, 725, y-2, 18, 11)
    edge = colours[1] if selected else {rectangle(preview, 960, 725, 170, 1, 1)[:3]}
    for k in range(18*11):
        if k % 18 in (0, 17) or k // 18 in (0, 10):
            if badge[4*k:4*k+3] not in edge:
                raise ValueError(f"Incorrect focus frame for {status} at slot {slot+1}")


def check_request(frame, slot, kind):
    y = 172+18*slot
    check_heading(frame, slot, kind, pending_colour)
    check_text(frame, 320+557, y, "IN CODA", hud=True)
    if (rectangle(frame, 960, 320+502, y, 55, 7) != background*55*7 or
            rectangle(frame, 960, 320+599, y, 34, 7) != background*34*7):
        raise ValueError(f"Unexpected figures beside pending request {kind}")
    if text_colours(frame, 557, y, 42) != pending_colour:
        raise ValueError(f"Incorrect colour for pending request {kind}")


check_request(reports, 0, "ALTERNATIVA")
requests = capture("esiti-richieste.bmp", 960, 540)
for slot, kind in enumerate(("STIMA", "MENO TEMPO", "MENO CODA", "MENO DETRITI")):
    check_request(requests, slot, kind)
print("GL squad requests kinds=5 queued=5 bars=0 scales=1,2,3 overlap=0 pixel_mismatches=0")

# The surface filter frames only 03. After the decision, 02 has a rejected
# status even though both its time and its rubble exposure remain neutral.
def check_terrain(scene):
    frame = capture(f"esiti-{scene}.bmp", 960, 540)
    for slot, (time, before, after) in enumerate((("T+7%", 0, 256), ("T 0%", 256, 256), ("T-7%", 256, 0))):
        y = 172+18*slot
        status, hue = "STIMA LATO", pending_colour
        if scene == "pulito":
            status, hue = ("MENO DETRITI", colours[0]) if slot == 2 else ("SCARTATA", colours[2])
        check_heading(frame, slot, status, hue, selected=scene == "filtro" and slot == 2,
                      x=427 if status == "MENO DETRITI" else 430)
        for x in (423, 498):
            if rectangle(frame, 960, 320+x, y, 4, 7) != background*4*7:
                raise ValueError(f"Missing space around {status} at slot {slot+1}")
        check_text(frame, 320+502, y, time, hud=True)
        check_text(frame, 320+540, y, f"{before:5} > {after:5} M", hud=True)
        if rectangle(frame, 960, 320+526, y, 14, 7) != background*14*7:
            raise ValueError(f"Time and terrain overlap in {scene} at slot {slot+1}")
        if (text_colours(frame, 502, y, 24) != colours[2-slot] or
                text_colours(frame, 540, y, 90) != colours[2-slot]):
            raise ValueError(f"Incorrect time or terrain colour in {scene} at slot {slot+1}")


check_terrain("macerie")
print("GL squad terrain rubble=0>256,256>256,256>0 unit=M times=+7%,0%,-7% scales=1,2,3 overlap=0 pixel_mismatches=0")
check_terrain("filtro")
print("GL squad terrain filter slot=03 border=54 scales=1,2,3 overlap=0 pixel_mismatches=0")
check_terrain("pulito")
print("GL squad cleaner accepted=03 declined=01,02 focus=none scales=1,2,3 overlap=0 pixel_mismatches=0")

# The legend and the two masks occupy the same space. Empty slots must
# retain a neutral dash, even when the previous row had a warning there.
def check_fire_watch(frame):
    cyan, white, coral = colours
    amber = pending_colour
    for row, (mode, orders, previews) in enumerate((
            ("FUOCO", None, None), ("FUOCO", "1-3-", "-2-4"),
            ("URGENZE", "-2-4", "1-3-"), ("URGENZE", "----", "----"))):
        y = 172+18*row
        strip = rectangle(frame, 960, 719, y-4, 2, 16)
        if strip[:3] not in (amber if mode == "FUOCO" else coral) or strip != strip[:4]*32:
            raise ValueError(f"Incorrect fire monitor strip on row {row+1}")
        fields = [(405, mode, white), (454, "12T", cyan)]
        if orders is None:
            fields += [(482, "FIAMMA", coral), (531, "RISCHIO", amber), (588, "SPENTO", cyan)]
        else:
            fields += [(482, "ORDINI", coral), (563, "STIME", amber)]
            for x, slots, tint in ((524, orders, coral), (599, previews, amber)):
                fields.extend((x+6*i, ch, white if ch == "-" else tint) for i, ch in enumerate(slots))
        end = 401
        for x, text, tint in sorted(fields):
            check_text(frame, 320+x, y, text, hud=True)
            if text_colours(frame, x, y, 6*len(text)) != tint:
                raise ValueError(f"Incorrect fire monitor colour for {text} on row {row+1}")
            if rectangle(frame, 960, 320+end, y, x-end, 7) != background*(x-end)*7:
                raise ValueError(f"Unexpected fire monitor pixels before {text} on row {row+1}")
            end = x+6*len(text)-1
        if rectangle(frame, 960, 320+end, y, 633-end, 7) != background*(633-end)*7:
            raise ValueError(f"Unexpected pixels after fire monitor row {row+1}")


check_fire_watch(capture("esiti-fuoco.bmp", 960, 540))
print("GL fire watch modes=2 horizon=12 legend=3 orders=5,a,0 previews=a,5,0 scales=1,2,3 overlap=0 pixel_mismatches=0")

reference = None
for width, height in ((960, 540), (1280, 720), (1920, 1080)):
    frame = capture("triage-vittoria.bmp", width, height, native=True)
    board = rectangle(frame, 640, 0, 0, 640, 318)
    if reference is not None and reference != board:
        raise ValueError(f"Squad recovery changed at {width}x{height}")
    reference = board
    today = capture("triage.bmp", width, height, native=True)
    if rectangle(frame, 640, 16, 100, 124, 156) != rectangle(today, 640, 16, 100, 124, 156):
        raise ValueError("Squad forecast moved the patient selection buttons")
    for rest, total in enumerate((9300, 5100, 1800)):
        x = 146+161*rest
        check_text(frame, x+6, 275, f"{total:5}")
        check_text(frame, x+6, 289, f"{4500-total:+}")
        for a, row in enumerate(grades):
            y = 104+40*a
            sessions = (2, 0, 1, 0)[a]
            remaining = max(0, sessions-rest)
            trauma = sum(max(0, g-rest) for g in row)
            price = 600*trauma+900*remaining
            initial = 600*sum(row)+900*sessions
            check_text(frame, x+11, y+9, f"{trauma:2}")
            check_text(frame, x+65, y+9, str(remaining))
            check_text(frame, x+113, y+9, f"{price:5}")
            bar = rectangle(frame, 640, x+6, 360-y-28, 144, 3)
            length = 144*price//initial if initial else 0
            if any((max(bar[i*4:i*4+3]) > 90) != (i % 144 < length) for i in range(432)):
                raise ValueError(f"Bad residual cost bar for patient {a+1} in column {rest}")
print("GL squad recovery slots=4 columns=3 bars=12 totals=9300,5100,1800 balances=-4800,-600,+2700 modes=3 pixel_mismatches=0")

# A personal cap also constrains the offers made from that draft in triage.
# Only the offer strip should change. Full treatment costs remain visible.
reference = None
for width, height in ((960, 540), (1280, 720), (1920, 1080)):
    full = capture("triage.bmp", width, height, native=True)
    capped = capture("triage-priorita.bmp", width, height, native=True)
    for y, h in ((42, 263), (326, 34)):
        if rectangle(full, 640, 0, 360-y-h, 640, h) != rectangle(capped, 640, 0, 360-y-h, 640, h):
            raise ValueError(f"Triage offer overflow at {width}x{height}")
    strip = rectangle(capped, 640, 0, 360-326, 640, 21)
    if reference is not None and strip != reference:
        raise ValueError("Triage offers changed across resolutions")
    reference = strip
    for frame, speed, damage in ((full, (18, 3600), (6, 1800)), (capped, (8, 1500), (4, 1200))):
        for i, (points, price) in enumerate((speed, damage)):
            x = 16+244*i
            check_text(frame, x+84, 312, f"{i+1:02}")
            check_text(frame, x+120, 312, f"{points:+}")
            check_text(frame, x+178, 312, f"{price:4}")
    check_text(capped, 550, 312, "1500")
print("GL triage offers=4 modes=3 cap=1500 overflow=0 pixel_mismatches=0")


def check_team_options(frame, options):
    # Read each swatch from the legend, independently of the bars.
    def swatch(x):
        area = rectangle(frame, 640, x, 360-273-7, 42, 7)
        colours = {area[k:k+4] for k in range(0, len(area), 4) if max(area[k:k+3]) > 180}
        if len(colours) != 1:
            raise ValueError(f"Bad penalty legend at {x}")
        return colours.pop()
    restored, remaining = swatch(442), swatch(516)
    if restored == remaining:
        raise ValueError("Identical recovery and penalty colours")
    losses = {(0, 0): 18, (1, 1): 6, (2, 0): 6}
    for a in range(4):
        for i in range(2):
            x, y = 146+242*i, 104+40*a
            bar = rectangle(frame, 640, x+12, 360-y-27, 126, 4)
            if (a, i) not in options:
                if len(set(memoryview(bar).cast("I"))) != 1:
                    raise ValueError(f"Unexpected benefit bar in slot {a+1}, column {i+1}")
                if (a, i) in losses:
                    check_text(frame, x+12, y+14, "MINIMO 900 CR", threshold=180)
                    check_text(frame, x+156, y+14, " -6%", threshold=180)
                else:
                    check_text(frame, x+12, y+14, "NESSUNA PENALITA")
                continue
            gain, local, sessions, price = options[a, i]
            # Violet focus reaches 134. All three text colours reach at least 243.
            check_text(frame, x+12, y+8, f"+{gain}%", threshold=180)
            check_text(frame, x+96, y+8, str(local), threshold=180)
            check_text(frame, x+162, y+8, str(sessions), threshold=180)
            check_text(frame, x+182, y+8, f"{price:4}", threshold=180)
            loss = losses[a, i]
            check_text(frame, x+156, y+21, f"{-loss:3}% > {gain-loss:3}%", threshold=180)
            unit = 21 if i else 7
            expected = restored * (unit*gain) + remaining * (unit*(loss-gain))
            for start in range(0, len(bar), 126*4):
                row = bar[start:start+126*4]
                if not row.startswith(expected) or any(
                        max(row[k:k+3]) > 90 for k in range(len(expected), len(row), 4)):
                    raise ValueError(f"Bad penalty bar in slot {a+1}, column {i+1}")


# A 1,500 credit limit still leaves patient 03 an affordable option even
# though the squad shortcut recommends 01. At 900 the first two change.
reference = {}
options = {(0, 0): (8, 1, 1, 1500), (1, 1): (4, 2, 0, 1200), (2, 0): (6, 0, 1, 900)}
limited = {(0, 0): (6, 0, 1, 900), (1, 1): (2, 1, 0, 600), (2, 0): (6, 0, 1, 900)}
minimum = {(0, 0): (2, 1, 0, 600), (1, 1): (2, 1, 0, 600)}
for width, height in ((960, 540), (1280, 720), (1920, 1080)):
    initial = capture("triage-confronto.bmp", width, height, native=True)
    zero = capture("triage-zero.bmp", width, height, native=True)
    board = rectangle(zero, 640, 0, 0, 640, 318)
    if "zero" in reference and reference["zero"] != board:
        raise ValueError(f"Zero penalty quotes changed at {width}x{height}")
    reference["zero"] = board
    check_text(initial, 26, 334, "9  OBIETTIVO MAX", threshold=180)
    check_text(zero, 26, 334, "9  OBIETTIVO ZERO", threshold=180)
    check_text(zero, 326, 312, "NESSUNA PROPOSTA")
    check_text(zero, 100, 312, "03")
    check_text(zero, 136, 312, "+6%")
    check_text(zero, 194, 312, " 900")
    for x, y, cost in ((146, 104, 3600), (388, 144, 1800)):
        check_text(zero, x+12, y+8, f"PER ZERO {cost:4} CR", threshold=180)
        check_text(zero, x+12, y+21, f"MANCANO {cost-1500:4} CR", threshold=180)
    if rectangle(initial, 640, 146, 140, 236, 36) != rectangle(zero, 640, 146, 140, 236, 36):
        raise ValueError("Switching objectives changed an already complete treatment")
    reduced = capture("triage-riserva.bmp", width, height, native=True)
    threshold = capture("triage-soglia.bmp", width, height, native=True)
    for frame, limit, choices in ((initial, 1500, options), (reduced, 900, limited), (threshold, 600, minimum)):
        board = rectangle(frame, 640, 0, 0, 640, 318)
        if limit in reference and reference[limit] != board:
            raise ValueError(f"Triage choices changed at {width}x{height}, cap {limit}")
        reference[limit] = board
        check_team_options(frame, choices)
        check_text(frame, 309, 273, str(4500-limit))
        check_text(frame, 550, 312, str(limit))
        check_text(frame, 88, 273, "-")
        for i in range(2):
            gain, _, _, price = choices[i, i]
            check_text(frame, 136+244*i, 312, f"+{gain}%")
            check_text(frame, 194+244*i, 312, f"{price:4}")
    check_text(reduced, 122, 273, "+")
    # The third patient's quote and the inactive row must not move.
    for x, y, w, h in ((0, 42, 640, 62), (0, 184, 640, 78), (0, 326, 640, 34)):
        if rectangle(initial, 640, x, 360-y-h, w, h) != rectangle(reduced, 640, x, 360-y-h, w, h):
            raise ValueError(f"Budget controls affected unrelated content at {width}x{height}")
    for x, w, changes in ((76, 30, False), (110, 30, True), (144, 102, True)):
        same = rectangle(initial, 640, x, 74, w, 20) == rectangle(reduced, 640, x, 74, w, 20)
        if same == changes:
            raise ValueError(f"Unexpected control state at {x} in {width}x{height}")
print("GL triage choices=8 enabled=3 modes=3 cap=1500 pixel_mismatches=0")
print("GL triage limits=1500,900 reserves=3000,3600 controls=3 modes=3 pixel_mismatches=0")
print("GL triage penalties=8 caps=1500,900,600 minimum=900 colours=2 modes=3 pixel_mismatches=0")
print("GL triage zero=03 cost=900 shortfalls=2100,300 modes=3 pixel_mismatches=0")


def check_waiting(frame, budget, excluded=0, rest=0, target="both"):
    # Read the three colours from the key. Test the quoted figure and
    # every row of its bar independently, including zero-cost recovery.
    colours = []
    for x in (24, 158, 302):
        key = rectangle(frame, 640, x, 360-299-7, 42, 7)
        bright = {key[k:k+4] for k in range(0, len(key), 4) if max(key[k:k+3]) > 180}
        if len(bright) != 1:
            raise ValueError(f"Bad waiting legend at {x}")
        colours.append(bright.pop())
    if len(set(colours)) != 3:
        raise ValueError("Repeated waiting legend colour")
    check_text(frame, 502, 299, f"{budget} CR")
    check_text(frame, 412, 334, "V  PROPOSTE", threshold=180)
    prices = {(0, 0): (3600, 2100, 600), (1, 1): (1800, 1200, 600), (2, 0): (900, 0, 0)}
    # Enumerate subsets independently of the in-game sorted picker.
    possible = []
    for mask in range(16):
        bill = sum(row[rest] for (a, i), row in prices.items()
                   if not mask & (1 << a) and target in ("both", ("PASSO", "DANNO")[i]))
        if bill <= budget:
            possible.append((bin(mask).count("1"), bill, f"{mask:04b}"[::-1], mask))
    omitted, _, _, best = min(possible)
    count = 4-omitted
    # G uses only the included patients. None affordable leaves the
    # current selection available for comparison with another scenario.
    included = 4-bin(excluded).count("1")
    remaining = 4-min(row for row in possible if row[3] & excluded == excluded)[0]
    enabled = 0 < remaining < included
    if not included:
        hint = "G  GRUPPO VUOTO"
    elif not remaining:
        hint = "G  FUORI BUDGET"
    elif enabled:
        hint = f"G  RIDUCI A {remaining}/{included}"
    else:
        hint = f"G  GRUPPO OK {included}/{included}"
    check_text(frame, 21, 87, "1-4 O CLIC SUL NOME", threshold=180)
    check_text(frame, 36, 334, hint, threshold=180)
    ink = rectangle(frame, 640, 18, 360-334-7, 132, 7)
    bright = {ink[k:k+4] for k in range(0, len(ink), 4) if max(ink[k:k+3]) > 180}
    neutral = rectangle(frame, 640, 400, 360-118-7, 96, 7)
    grey = {neutral[k:k+4] for k in range(0, len(neutral), 4) if max(neutral[k:k+3]) > 180}
    expected = {colours[2]} if enabled else {colours[1]} if included and not remaining else grey
    if bright != expected:
        raise ValueError(f"Incorrect trim button colour for {hint}")
    fill = rectangle(frame, 640, 16 if enabled else 390, 360-(310 if enabled else 106)-1, 1, 1)
    if rectangle(frame, 640, 18, 360-332, 132, 2) != fill * 264:
        raise ValueError(f"Incorrect trim button background for {hint}")
    if target == "both":
        goal = ("MAX OGGI", "VITTORIA", "SUPPORTO")[rest]
        start, caption = 176, f"M  {goal} {count} SU 4"
    else:
        scenario = ("OGGI", "VITTORIA", "SUPPORTO")[rest]
        start, caption = (170 if rest else 182), f"M {target} {scenario} {count}/4"
    check_text(frame, start, 334, caption, threshold=180)
    text = rectangle(frame, 640, 164, 360-334-7, 132, 7)
    bright = {text[k:k+4] for k in range(0, len(text), 4) if max(text[k:k+3]) > 180}
    if bright != {colours[0 if excluded == best else 2]}:
        raise ValueError(f"Incorrect maximum group button at {budget} with mask {excluded}")
    if excluded:
        check_text(frame, 24, 269, f"{4-bin(excluded).count('1')} SU 4  CR")
        check_text(frame, 322, 334, "0  TUTTI", threshold=180)
    for a in range(4):
        skip = bool(excluded & (1 << a))
        y = 125+40*a
        check_text(frame, 42, y, "ESCLUSO" if skip else "INCLUSO", threshold=180)
        name = rectangle(frame, 640, 42, 360-y-7, 42, 7)
        bright = {name[k:k+4] for k in range(0, len(name), 4) if max(name[k:k+3]) > 180}
        if bright != {colours[1 if skip else 2]}:
            raise ValueError(f"Incorrect group indicator for agent {a+1}")
    # Each column spends the same budget once, across included patients.
    # Match the sign as well as the amount, including an exact fit (+0).
    check_text(frame, 24, 281, "SALDO")
    for i in range(2):
        for j in range(3):
            x = 154+242*i+76*j
            cost = sum(row[j] for (a, column), row in prices.items()
                       if column == i and not excluded & (1 << a))
            balance = budget-cost
            check_text(frame, x, 269, f"{cost:5}")
            check_text(frame, x, 281, f"{balance:+5}")
            pixels = rectangle(frame, 640, x, 360-281-7, 30, 7)
            bright = {pixels[k:k+4] for k in range(0, len(pixels), 4) if max(pixels[k:k+3]) > 180}
            if bright != {colours[1 if balance < 0 else 2]}:
                raise ValueError(f"Bad waiting balance colour at {x} with budget {budget}")
    # Read each joint price and its signed balance. Even when both
    # separate treatments would fit, their sum can exceed the limit.
    check_text(frame, 24, 313, "PASSO + DANNO")
    key = rectangle(frame, 640, 24, 360-269-7, 54, 7)
    gold = {key[k:k+4] for k in range(0, len(key), 4) if max(key[k:k+3]) > 180}
    if len(gold) != 1 or gold.intersection(colours):
        raise ValueError("Missing or repeated total cost colour")
    # The selected scenario has the active V button's outline. All
    # other tiles must keep the same background as the row label.
    accent = rectangle(frame, 640, 402, 360-328-1, 1, 1)
    background = rectangle(frame, 640, 16, 360-310-1, 1, 1)
    if accent == background:
        raise ValueError("Missing contrast for the selected scenario")
    for i, name in enumerate(("PASSO", "DANNO")):
        for j in range(3):
            x = 150+242*i+76*j
            colour = accent if target == name and j == rest else background
            for dx, dy, w, h in ((0, 0, 76, 1), (0, 28, 76, 1), (0, 0, 1, 29), (75, 0, 1, 29)):
                if rectangle(frame, 640, x+dx, 360-293+dy, w, h) != colour * (w*h):
                    raise ValueError(f"Incorrect forecast border at {name} {j}")
    for j, title in enumerate(("OGGI", "VITTORIA", "SUPPORTO")):
        x = 150+161*j
        colour = accent if target == "both" and j == rest else background
        for dx, dy, w, h in ((0, 0, 156, 1), (0, 13, 156, 1), (0, 0, 1, 14), (155, 0, 1, 14)):
            if rectangle(frame, 640, x-4+dx, 360-324+dy, w, h) != colour * (w*h):
                raise ValueError(f"Incorrect forecast border at {title}")
        due = sum(row[j] for (a, _), row in prices.items() if not excluded & (1 << a))
        balance = budget-due
        check_text(frame, x, 313, title)
        check_text(frame, x+51, 313, f"{due:5}")
        check_text(frame, x+86, 313, f"{balance:+5}")
        for offset, expected in ((51, gold), (86, {colours[1 if balance < 0 else 2]})):
            area = rectangle(frame, 640, x+offset, 360-313-7, 30, 7)
            bright = {area[k:k+4] for k in range(0, len(area), 4) if max(area[k:k+3]) > 180}
            if bright != expected:
                raise ValueError(f"Incorrect joint quote colour for {title} at {x+offset} with budget {budget}")
    for a in range(4):
        for i in range(2):
            x, y = 154+242*i, 104+40*a
            if (a, i) not in prices:
                check_text(frame, x+4, y+14, "NESSUNA PENALITA")
                continue
            row = prices[a, i]
            for j, cost in enumerate(row):
                left = x+76*j
                check_text(frame, left, y+8, f"{cost:4} CR")
                colour = colours[2 if not cost else 1 if cost > budget else 0]
                text = rectangle(frame, 640, left, 360-y-15, 42, 7)
                if {text[k:k+4] for k in range(0, len(text), 4) if max(text[k:k+3]) > 180} != {colour}:
                    raise ValueError(f"Bad price colour at {left}, {y}")
                bar = rectangle(frame, 640, left, 360-y-27, 66, 4)
                fill = colour * (66*cost//row[0])
                for start in range(0, len(bar), 66*4):
                    strip = bar[start:start+66*4]
                    if not strip.startswith(fill) or any(
                            max(strip[k:k+3]) > 90 for k in range(len(fill), len(strip), 4)):
                        raise ValueError(f"Bad waiting bar at {left}, {y}")


def check_group_history(frame, undo, redo):
    check_text(frame, 117, 58, "7  PREVISIONE SQUADRA", threshold=180)
    check_text(frame, 260, 58, "4500 CR", threshold=180)
    # Compare against the preview button and the inactive "0 TUTTI" in
    # the initial full roster. Check the full outline and ink of each key.
    def ink(x, y, w):
        area = rectangle(frame, 640, x, 360-y-7, w, 7)
        return {area[k:k+4] for k in range(0, len(area), 4) if max(area[k:k+3]) > 180}
    active, inactive = ink(117, 58, 126), ink(400, 118, 96)
    if len(active) != 1 or len(inactive) != 1 or active == inactive:
        raise ValueError("Missing contrast for group history")
    for x, left, steps, caption in ((350, 354, undo, f"Z ANNULLA {undo:2}"),
                                    (436, 443, redo, f"Y RIPETI {redo:2}")):
        check_text(frame, left, 58, caption, threshold=180)
        if ink(x+1, 58, 78) != (active if steps else inactive):
            raise ValueError(f"Incorrect group history state for {caption}")
        border = rectangle(frame, 640, 108, 309, 1, 1) if steps else disabled_border
        for dx, dy, w, h in ((0, 0, 80, 1), (0, 22, 80, 1), (0, 0, 1, 23), (79, 0, 1, 23)):
            if rectangle(frame, 640, x+dx, 287+dy, w, h) != border * (w*h):
                raise ValueError(f"Incorrect history button border at {x}")


disabled_border = rectangle(capture("triage-attesa.bmp", 960, 540, native=True), 640, 306, 31, 1, 1)
for file, budget in (("triage-attesa.bmp", 1500), ("triage-saldo.bmp", 600)):
    reference = None
    for width, height in ((960, 540), (1280, 720), (1920, 1080)):
        wait = capture(file, width, height, native=True)
        board = rectangle(wait, 640, 0, 0, 640, 318)
        if reference is not None and reference != board:
            raise ValueError(f"Waiting prices changed at {width}x{height} for {budget}")
        reference = board
        check_waiting(wait, budget)
        if file == "triage-attesa.bmp":
            check_group_history(wait, 0, 0)
print("GL triage wait=9 prices=3600,2100,600/1800,1200,600/900,0,0 colours=3 modes=3 pixel_mismatches=0")
print("GL triage balances=12 stride=4500,2100,600 damage=1800,1200,600 caps=1500,600 modes=3 pixel_mismatches=0")

for name, mask in (("gruppo", 9), ("ridotto", 11), ("annulla", 9), ("vuoto", 15), ("incapiente", 13)):
    reference = None
    for width, height in ((960, 540), (1280, 720), (1920, 1080)):
        group = capture(f"triage-{name}.bmp", width, height, native=True)
        full = capture("triage-attesa.bmp", width, height, native=True)
        board = rectangle(group, 640, 0, 0, 640, 318)
        if reference is not None and reference != board:
            raise ValueError(f"Group forecast changed at {width}x{height} in {name}")
        reference = board
        check_waiting(group, 1500, mask, rest=int(name == "annulla"))
        if name in ("gruppo", "ridotto", "annulla"):
            check_group_history(group, 3 if name == "ridotto" else 2, int(name == "annulla"))
        # All individual quotes stay readable, even for excluded patients.
        if rectangle(group, 640, 146, 100, 478, 156) != rectangle(full, 640, 146, 100, 478, 156):
            raise ValueError("Individual quote changed when filtering the forecast")
print("GL triage history restored=02,03 undo=2 redo=1 victory=1200 balance=+300 modes=3 pixel_mismatches=0")
print("GL triage trim=02,03 kept=03 cost=900 balance=+600 empty=1 unaffordable=02 modes=3 pixel_mismatches=0")
print("GL triage group=02,03 stride=900,0,0 damage=1800,1200,600 cap=1500 modes=3 pixel_mismatches=0")
print("GL triage combined=9 totals=6300,3300,1200 subset=2700,1200,600 support=+300,-600,+900 modes=3 pixel_mismatches=0")

for rest, filename, mask, target in ((0, "massimo", 3, "both"), (1, "vittoria-max", 1, "both"),
                                     (2, "supporto-max", 0, "both"), (0, "passo-max", 1, "PASSO"),
                                     (1, "danno-max", 0, "DANNO")):
    reference = None
    for width, height in ((960, 540), (1280, 720), (1920, 1080)):
        pick = capture(f"triage-{filename}.bmp", width, height, native=True)
        full = capture("triage-attesa.bmp", width, height, native=True)
        board = rectangle(pick, 640, 0, 0, 640, 318)
        if reference is not None and reference != board:
            raise ValueError(f"Maximum group changed at {width}x{height} in {filename}")
        reference = board
        check_waiting(pick, 1500, mask, rest, target)
        if rectangle(pick, 640, 146, 100, 478, 156) != rectangle(full, 640, 146, 100, 478, 156):
            raise ValueError("Individual price changed after choosing the maximum group")
        # The selected filter button must use the active V button's fill.
        if rectangle(pick, 640, 165, 16, 5, 5) != rectangle(pick, 640, 405, 16, 5, 5):
            raise ValueError("Maximum group button has no active background")
print("GL triage fit=03,04 cap=1500 cost=900 balance=+600 smaller_count=1 cap=600 modes=3 pixel_mismatches=0")
print("GL triage scenarios=3 counts=2,3,4 cap=1500 balances=+600,+300,+300 modes=3 pixel_mismatches=0")
print("GL triage single stride_today=02,03,04 damage_victory=01,02,03,04 cap=1500 balances=+600,+300 tiles=9 modes=3 pixel_mismatches=0")
