# SPDX-License-Identifier: GPL-3.0-or-later
"""Check squad destinations in the final London frames."""
from pathlib import Path
import math
import re
import struct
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


def check_edges(rgb, width, height, log, radar=False):
    glyphs = (("010", "110", "010", "010", "111"), ("111", "001", "111", "100", "111"),
              ("111", "001", "111", "001", "111"), ("101", "101", "111", "001", "001"))
    reports = re.findall(r"^GL guide edge slot=(\d+) centre=(\d+),(\d+) radius=(\d+) covered=0$", log, re.M)
    if len(rgb) != 3*width*height or len(reports) != 4:
        raise ValueError("Missing or covered destination at the viewport edge")
    placed = []
    for i, record in enumerate(reports):
        slot, x, y, radius = map(int, record)
        if slot != i+1 or radius not in (10, 15):
            raise ValueError(f"Incorrect edge badge ID or size for slot {slot}")
        if radar:
            anchor = (radius if i < 2 else width//5-8-radius) + 2*radius*(i%2)
            if not anchor < x <= anchor + 6*radius or y != (height//3 if i < 2 else height-100):
                raise ValueError(f"Incorrect horizontal displacement of slot {slot}")
            if i%2 and x != placed[-1][0]+2*radius:
                raise ValueError(f"Lost order or spacing for slot {slot}")
        else:
            inset = y if i < 2 else height-y
            if x != width*3//5 + (-radius if i%2 == 0 else radius) or not radius <= inset <= 7*radius:
                raise ValueError(f"Clipped or misplaced badge at edge {slot}")
        for px, py, pr in placed:
            if (px-x)**2 + (py-y)**2 < (radius+pr)**2:
                raise ValueError("Edge badges overlap")
        placed.append((x, y, radius))
        cell = radius//5
        for row, pattern in enumerate(glyphs[i]):
            for column, bit in enumerate(pattern):
                k = 3*((y+(row-2)*cell)*width + x+(column-1)*cell)
                sample = rgb[k:k+3]
                if (bit == "1" and min(sample) < 155) or (bit == "0" and max(sample) > 90):
                    raise ValueError(f"Wrong digit {slot} at column {column}, row {row}")


def edge_frame(image, log, radar):
    with image.open("rb") as source:
        source.seek(18)
        width, height = struct.unpack("<ii", source.read(8))
    rgb = subprocess.check_output(["ffmpeg", "-loglevel", "error", "-i", str(image),
                                   "-f", "rawvideo", "-pix_fmt", "rgb24", "-"])
    check_edges(rgb, width, height, log.read_text(), radar)
    mode = "radar" if radar else "edges"
    groups = "strip=2 scanner=2" if radar else "top=2 bottom=2"
    print(f"GL squad {mode} {width}x{height} {groups} glyph_cells=60 overlap=0 covered=0 mismatches=0")


def check_focus(folder):
    for frame, focused in (("012", True), ("043", False)):
        image = folder / f"riparo-{frame}.bmp"
        crop = subprocess.check_output(["ffmpeg", "-loglevel", "error", "-i", str(image),
                                        "-vf", "crop=100:220:408:134", "-f", "rawvideo",
                                        "-pix_fmt", "rgb24", "-"])
        check_badge(crop, focused)
    print("GL squad badge slot=01 focused=012 normal=043 cyan=2 glyph_cells=30 mismatches=0")


if __name__ == "__main__":
    root = Path(sys.argv[1])
    if len(sys.argv) > 2 and sys.argv[2] in ("--bordi", "--radar"):
        edge_frame(root / "riparo-009.bmp", Path(sys.argv[3]), sys.argv[2] == "--radar")
    else:
        check_focus(root)
