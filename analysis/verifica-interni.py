"""Check the two-storey London pressure fixture against its cold control."""
from pathlib import Path
import runpy
import sys

lab = runpy.run_path(str(Path(__file__).with_name("verifica-facciate-vicine.py")))["lab"]
def check(file, hot):
    point = lab(file, 1, hot)
    rows = {}
    for line in Path(file).read_text().splitlines():
        if line.startswith("GL storey "):
            frame, *ages = (int(field.split("=")[1]) for field in line.split()[2:])
            rows[frame] = ages
    assert sorted(rows) == list(range(80, 481, 10))
    for col in zip(*rows.values()):
        assert sorted(col) == list(col)
    if hot:
        assert rows[170] == [0, 0, 0]
        assert rows[180][0] and rows[220][1] == 0
        assert rows[230][1] and rows[480][1] > 45
        assert rows[480][2] == 0
    else:
        assert rows[480] == [0, 0, 0]
    print("PASS", file, "floor ages at rest", rows[480])
    return point

assert check(sys.argv[1], 0) == check(sys.argv[2], 1)
