"""Check actual VGA captures, effect lifetimes and world-space damage."""
import sys
from pathlib import Path

def check(name,blast=False):
    lines=Path(name).read_text().splitlines()
    frames={}
    for line in lines:
        if line.startswith("GL shock "):
            r={k:int(v,16 if k=="signature" else 10)
               for k,v in (item.split("=") for item in line.split()[2:])}
            frames[r["frame"]]=r
    assert frames and any("HUD mismatches=0" in s for s in lines)
    samples=[s for s in lines if s.startswith("GL VGA frame=")]
    assert samples and all("outside=0 HUD mismatches=0" in s for s in samples)
    keys=("vapor",) if blast else ("vapor","low","high","hot","glass")
    def first(k):
        return next(t for t,r in frames.items() if r[k])
    peak={k:max(r[k] for r in frames.values()) for k in keys}
    end=frames[max(frames)]
    assert all(peak[k]>0 and end[k]==0 for k in keys)
    assert peak["vapor"]<=96
    if not blast:
        assert first("hot")<first("low")<first("high")
    for r in frames.values():
        assert r["hits"]<=r["scheduled"] and r["hits"]<=r["damage"]
    print("PASS",name,peak,"hits",end["hits"],"damage",end["damage"])
    return [(t,r["scheduled"],r["stopped"],r["hits"],r["damage"],r["signature"]) for t,r in frames.items()]

check(sys.argv[1],True)
check(sys.argv[2])
fixed=check(sys.argv[3])
assert fixed==check(sys.argv[4])
assert fixed[-1][3]==0
other=check(sys.argv[5])
assert other==check(sys.argv[6])
# Different prior wing, same building. The wall is struck only after travel.
assert other[-1][1:5]==(1,0,1,84) and other[-1][-1]!=0
sent=next(t for t,scheduled,*_ in other if scheduled)
arrival=next(row[0] for row in other if row[3])
assert sent<arrival and all(row[3:]==other[-1][3:] for row in other if row[0]>=arrival)
print("PASS single London wall strike",sent,"->",arrival)
print("PASS camera-independent impulse")
