"""Verify lossless framebuffer captures, before video encoding."""
from pathlib import Path
import argparse
import re
import struct

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("mode", nargs="?", default="1280x720",
                    choices=("960x540", "1280x720", "1920x1080"))
mode = parser.parse_args().mode
width, height = map(int, mode.split("x"))
base = Path(__file__).resolve().parent
ramps = (base / "opengl/vga.inc").read_text().split("vga_ramps[16][4]={", 1)[1].split("};", 1)[0]
rgb = [int(x, 16) for x in re.findall(r"0x[0-9a-fA-F]{6}", ramps)]
assert len(rgb) == 64
palette = set()
for i in range(256):
    step = min(2, (i % 16) // 5)
    frac = i % 16 - step * 5
    k = (i // 16) * 4 + step
    colour = 0
    for bit in (0, 8, 16):
        lo, hi = [(rgb[j] >> bit) & 255 for j in (k, k+1)]
        value = ((lo * (5-frac) + hi * frac) * 63 + 637) // 1275
        colour |= ((value * 255 + 31) // 63) << bit
    palette.add(colour)
for scene, name, minimum in [('clinica', 'cyber', 80), ('officina', 'workshop', 40)]:
    frames = set()
    used = set()
    for n in range(80):
        bmp = (base / f"work/gl/{mode}/{scene}-{n:03}.bmp").read_bytes()
        start = struct.unpack_from("<I", bmp, 10)[0]
        assert struct.unpack_from("<iiHH", bmp, 18) == (width, height, 1, 32), (mode, scene, n)
        pixels = memoryview(bmp)[start:]
        assert len(pixels) == width * height * 4, (mode, scene, n, len(pixels))
        frames.add(hash(pixels))
        colours = {c & 0xFFFFFF for c in set(pixels.cast("I"))}
        if colours - palette:
            raise ValueError((mode, scene, n, sorted(hex(x) for x in colours-palette)[:12]))
        used.update(colours)
    assert len(frames) >= minimum, len(frames)
    print(f"GL {name} frames={len(frames)} colours={len(used)} outside=0")
