"""Check that structural events precede final demolition and are independent of view."""
from pathlib import Path
import sys

def check(path):
    frames = {}
    for line in Path(path).read_text().splitlines():
        if line.startswith("GL decks "):
            data = dict(pair.split("=") for pair in line.split()[2:])
            frame=int(data.pop("frame"))
            frames[frame] = {
                k:int(v,16 if k=="hash" else 10) for k,v in data.items()}
    assert list(frames)==list(range(10,761,10))
    for k in ("bent","broken","landed","chain","held"):
        series = [r[k] for r in frames.values()]
        assert sorted(series)==series
    for t,r in frames.items():
        assert r["chain"]+r["held"]<=r["landed"]<=r["broken"]<=r["bent"]<=30
        if t>=390:
            assert r==frames[390]
    def first(k):
        return next(t for t,r in frames.items() if r[k])
    assert first("bent")<first("broken")<first("landed")<first("chain")<388
    assert first("landed")-first("broken")==30
    assert frames[380]["chain"]>1 and frames[390]["held"]>0
    assert 0<frames[390]["landed"]<frames[390]["broken"]<30
    print("PASS",path,frames[390])
    return frames

fixed=check(sys.argv[1])
for path in sys.argv[2:]:
    assert check(path)==fixed
    print("PASS same failed bays and timing during rotation")
