"""Check staggered timing, direction and release in the London fixture."""
import sys
from pathlib import Path
lines=Path(sys.argv[1]).read_text().splitlines()
civil=int(sys.argv[2])-1
actors={}
for line in lines:
    if not line.startswith("GL brace frame="): continue
    r={k:int(v) for k,v in (item.split("=") for item in line.split()[2:])}
    if r["civil"]!=civil: continue
    assert 96<r["frame"]<160 and r["age"]<(14 if civil else 6)*256
    actors.setdefault(r["id"],[]).append(r)
assert actors
if civil:
    seq=actors[632]
    bend=[1+(r["pose"]-7)%8 for r in seq]
    assert max(bend)==8 and bend[0]<8 and bend[-1]<8 and len(set(bend))>=4
else:
    assert len(actors)==4
    assert len({seq[0]["frame"] for seq in actors.values()})>1
for seq in actors.values():
    assert len({r["side"] for r in seq})==1
    assert len({r["pose"] for r in seq})>=2
    assert all(b["age"]>=a["age"] for a,b in zip(seq,seq[1:]))
assert any("GL VGA frame=240" in l and "outside=0 HUD mismatches=0" in l for l in lines)
print("PASS",len(actors),"civilians" if civil else "agents")
