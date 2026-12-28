# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare the 1x, 2x and 3x Dossier panels from the same controlled scene."""
from pathlib import Path
import struct

root = Path(__file__).resolve().parent / "work/gl"


def capture(name, width, height):
    bmp = (root / f"{width}x{height}" / name).read_bytes()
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
monitor_frames = (68, 76, 83, 87, 88, 96, 105)
for n in monitor_frames:
    name = f"dossier-{n:03}.bmp"
    source = rectangle(capture(name, 960, 540), 960, 320+399, 100, 234, 28)
    if len(set(memoryview(source).cast("I"))) < 6:
        raise ValueError(f"{name}: missing monitor details")
    for factor in (2, 3):
        width, height = 640*factor, 360*factor
        actual = rectangle(capture(name, width, height), width, 399*factor,
                           100*factor, 234*factor, 28*factor)
        if actual != b"".join(enlarged(source, factor, 234, 28)):
            raise ValueError(f"{name}: {factor}x field monitor mismatch")
print(f"GL monitor captures={len(monitor_frames)} scales=1,2,3 pixel_mismatches=0")
