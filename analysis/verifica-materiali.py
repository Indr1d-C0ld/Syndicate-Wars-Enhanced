"""Regression for the two controlled 300-point impacts in London."""
from pathlib import Path
import runpy
import sys
from PIL import Image, ImageChops

load = runpy.run_path(str(Path(__file__).with_name("verifica-facciate-vicine.py")))["load"]

def verify(path, hot):
    contact, states, _ = load(path)
    assert contact["loss"] == 300 and contact["kind"] == 1 and contact["hot"] == hot
    assert contact["face"] == 3125 and contact["owner"] == 75
    lines = Path(path).read_text().splitlines()
    def series(tag):
        result = {}
        for line in lines:
            if line.startswith("GL "+tag+" "):
                values = {k:int(v) for k,v in (field.split("=") for field in line.split()[2:])}
                result[values["frame"]] = values
        return result
    objects = series("spill")
    duct = series("conduit")
    assert all(duct[f]["damaged"] for f in states)
    assert all(states[f]["visible"] for f in states)
    assert states[480]["vents"] == 0
    assert any(o["air"] for o in objects.values()) and any(o["bounce"] for o in objects.values())
    for o in objects.values():
        assert o["glass"]+o["plaster"]+o["monitor"]+o["rack"] == o["air"]+o["bounce"]+o["rest"]
    last = objects[480]
    assert last["air"] == last["bounce"] == 0
    if hot:
        assert not duct[150]["spread"] and duct[160]["spread"] == 4
        assert not states[160]["open"] & 4 and states[170]["open"] & 4
        assert not states[170]["burnt"] & 4 and states[180]["burnt"] & 4
        assert states[480]["burnt"] == 63
        assert (last["glass"],last["plaster"],last["monitor"],last["rack"]) == (36,27,2,2)
        assert last["boxes"] == 4
    else:
        assert all(not d["spread"] for d in duct.values())
        assert not states[480]["burnt"] and last["glass"] == last["rest"] == 18
    def frame(n):
        file=Path(path).with_suffix("") / f"scar-{n:03}.bmp"
        with Image.open(file) as im:
            return im.convert("RGB").crop((470,200,1120,680))
    diff=ImageChops.difference(frame(0),frame(206)).convert("L")
    changed=sum(diff.histogram()[14:])
    assert changed>3000
    print("PASS",path,last["rest"],"settled,",changed,"changed pixels")
    return contact["x"],contact["y"],contact["z"]
assert verify(sys.argv[1],0) == verify(sys.argv[2],1)
