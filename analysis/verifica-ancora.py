# SPDX-License-Identifier: GPL-3.0-or-later
"""Verify the London wall mark against the moving camera and the GL upload."""
import math
from pathlib import Path
import sys


def verify(lines):
    observed, anchors = {}, {}
    ticks = range(80, 241, 10)
    for line in lines:
        if line.startswith("GL scar anchor "):
            table, start = anchors, 3
        elif line.startswith("GL scars "):
            table, start = observed, 2
        else:
            continue
        fields = dict(item.split("=", 1) for item in line.split()[start:])
        tick = int(fields["frame"])
        if tick not in ticks:
            continue
        if tick in table:
            raise ValueError(f"duplicate scar sample at {tick}")
        table[tick] = fields

    positions, settled, pixels = set(), set(), set()
    for tick in ticks:
        if tick not in observed or tick not in anchors:
            raise ValueError(f"missing scar sample at {tick}")
        mark, anchor = observed[tick], anchors[tick]
        point = tuple(map(float, anchor["point"].split(",")))
        if len(point) != 3 or not all(map(math.isfinite, point)) or anchor["gpu"] != "1":
            raise ValueError(f"invalid shader mark at {tick}")
        if tuple(map(int, point)) != tuple(map(int, mark["world"].split(","))):
            raise ValueError(f"world and shader marks differ at {tick}")
        positions.add(point)
        actual = int(mark["x"]), int(mark["y"])
        if actual != tuple(map(int, anchor["ref"].split(","))):
            raise ValueError(f"scar off target at {tick}, camera {anchor['camera']}")
        pixels.add(actual)
        if tick >= 180:
            settled.add(actual)
    if len(positions) != 1 or len(settled) != 1:
        raise ValueError("unstable wall mark or final camera")
    return len(pixels)


if __name__ == "__main__":
    count = verify(Path(sys.argv[1]).read_text().splitlines())
    print(f"GL wall samples=17 projections={count} gpu_mismatches=0 drift=0")
