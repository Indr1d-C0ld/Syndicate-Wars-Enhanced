"""Check released supports, facade grouping and world-space landings."""
import sys
from pathlib import Path

def check(name):
    lines=Path(name).read_text().splitlines()
    def rows(tag):
        for line in lines:
            if line.startswith("GL "+tag+" "):
                yield {k:int(v,16 if k=="anchor" else 10)
                       for k,v in (p.split("=") for p in line.split()[2:])}
    states=list(rows("topple"))
    n=states[0]["supports"]
    assert n in (3,4)
    assert [s["frame"] for s in states]==list(range(390 if n==3 else 100,761 if n==3 else 481,10))
    assert {s["lost"] for s in states}==set(range(n+1))
    for k in ("lost","lean"):
        values=[s[k] for s in states]
        assert values==sorted(values) and values[0]==0
    assert 180<=states[-1]["lean"]<=275
    assert len({(s["dx"],s["dz"],s["anchor"]) for s in states})==1
    assert states[-1]["anchor"] and max(s["panels"] for s in states)>10
    assert not states[-1]["panels"]
    events=[(s["tick"],s["landed"]) for s in rows("collision")]
    assert events[-1][1]==6*n
    anchors=[s["anchor"] for s in rows("ruin")][-4:]
    assert anchors[0] and len(set(anchors))==1
    print("PASS",name,n,"supports,",6*n,"landings, peak lean",states[-1]["lean"],"mrad")
    return states,events,anchors

base=check(sys.argv[1])
for path in sys.argv[2:]:
    assert check(path)==base
    print("PASS same lean, blocks, timing and resting geometry")
