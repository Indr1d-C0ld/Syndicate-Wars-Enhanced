# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the first squad destination on the final 1280x720 London frames."""
from pathlib import Path
import math
import subprocess
import sys


def check_badge(rgb, focused):
    # The camera pans along the street during the walk. Find the cyan rim
    # without using the foreground or background colours of the numeral.
    width, height = 100, 220
    if len(rgb) != 3*width*height:
        raise ValueError("Incomplete destination crop")

    def pixel(x, y):
        pos = 3*(y*width+x)
        return rgb[pos:pos+3]

    ring = [(round(12*math.cos(t*math.pi/8)), round(12*math.sin(t*math.pi/8))) for t in range(16)]

    def cyan(x, y):
        r, g, b = pixel(x, y)
        return r < 145 and min(g, b) > 160

    def score(x, y):
        return sum(cyan(x+dx, y+dy) for dx, dy in ring)

    points = ((x, y) for y in range(12, height-12) for x in range(12, width-12))
    x, y = max(points, key=lambda p: score(*p))
    if score(x, y) < 14:
        raise ValueError("Missing cyan rim on destination 01")
    for j, row in enumerate(("010", "110", "010", "010", "111")):
        for i, bit in enumerate(row):
            colour = pixel(x+3*(i-1), y+3*(j-2))
            bright = (bit == "1") != focused
            if (bright and min(colour) < 155) or (not bright and max(colour) > 90):
                raise ValueError(f"Bad contrast on destination 01 at column {i}, row {j}")


if __name__ == "__main__":
    for frame, focused in (("012", True), ("043", False)):
        image = Path(sys.argv[1]) / f"riparo-{frame}.bmp"
        crop = subprocess.check_output(["ffmpeg", "-loglevel", "error", "-i", str(image),
                                        "-vf", "crop=100:220:408:134", "-f", "rawvideo",
                                        "-pix_fmt", "rgb24", "-"])
        check_badge(crop, focused)
    print("GL squad badge slot=01 focused=012 normal=043 cyan=2 glyph_cells=30 mismatches=0")
