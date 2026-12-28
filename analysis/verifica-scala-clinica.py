# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare the 1x, 2x and 3x Dossier panels from the same controlled scene."""
from pathlib import Path
import struct

root = Path(__file__).resolve().parent / "work/gl"


def panel(name, width, height):
    bmp = (root / f"{width}x{height}" / name).read_bytes()
    start = struct.unpack_from("<I", bmp, 10)[0]
    if struct.unpack_from("<iiHH", bmp, 18) != (width, height, 1, 32):
        raise ValueError(f"{name}: unexpected BMP layout at {width}x{height}")
    pixels = bmp[start:]
    if len(pixels) != width * height * 4:
        raise ValueError(f"{name}: incomplete capture at {width}x{height}")
    if width == 960:
        # The 640 x 360 panel is centred at 1x inside a black border.
        return b"".join(pixels[(y*width+160)*4:(y*width+800)*4] for y in range(90, 450))
    return pixels


def enlarged(source, factor):
    row = bytearray(640 * 4 * factor)
    for y in range(360):
        line = source[y*2560:(y+1)*2560]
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
