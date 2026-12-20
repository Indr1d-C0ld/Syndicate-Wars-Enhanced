"""Check map contacts and their timing independently of the visible effects."""
from pathlib import Path
import sys

def series(path,tag):
    lines=Path(path).read_text().splitlines()
    vga=[s for s in lines if s.startswith("GL VGA frame=")]
    assert len(vga)>=5 and all("outside=0 HUD mismatches=0" in s for s in vga)
    rows={}
    for s in lines:
        if not s.startswith("GL "+tag+" "):continue
        row={k:int(v,16 if k=="hash" else 10) for k,v in (field.split("=") for field in s.split()[2:])}
        rows[row.get("frame",row["tick"] if "tick" in row else 0)]=row
    return rows

wall,rain,dry,spin=sys.argv[1:]
a,b=series(wall,"fallout"),series(spin,"fallout")
views=series(spin,"frontage")
assert len({r["yaw"] for r in views.values()})>=4 and any(not r["visible"] for r in views.values())
assert a.keys()==b.keys()
for f in a:
    for key in ("tick","hash","planned","contacts","heavy","lit","injury","shield","fled"):
        assert a[f][key]==b[f][key],(f,key)
assert a[480]["contacts"]==13 and a[480]["heavy"]==4 and a[480]["lit"]==3
print("PASS 13 contacts, four furnishings, three fires, identical timing and locations under rotation")
wet,hot=series(rain,"fallout"),series(dry,"fallout")
car1,car2=series(rain,"chassis"),series(dry,"chassis")
assert wet[480]["weather"]==2 and hot[480]["weather"]==1
for t in wet:
    assert wet[t]["hash"]==hot[t]["hash"] and wet[t]["contacts"]==hot[t]["contacts"]
for path in rain,dry:
    assert "GL traffic start=285 hp=1920 peak=3920" in Path(path).read_text()
for car in car1,car2:
    assert car[80]["hp"]==1902
assert car1[240]["hp"]==1902 and not wet[480]["lit"] and not wet[480]["cars"]
assert hot[480]["cars"]==1 and hot[480]["heat"]==900 and not car2[240]["hp"]
assert hot[480]["fled"]==wet[480]["fled"]==1
print("PASS same car, one fleeing civilian, 18 impact damage, rain stops ignition, dry heat triggers one crash")
