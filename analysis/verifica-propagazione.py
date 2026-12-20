"""London replay. Compare world events independently of viewport and visibility."""
import sys
from pathlib import Path

def check(path):
    frames = {}
    for line in Path(path).read_text().splitlines():
        if not line.startswith("GL evacuation "):
            continue
        row = dict(pair.split("=") for pair in line.split()[2:])
        row.pop("drawn")
        frame = int(row.pop("frame"))
        frames[frame] = {k:int(v,16 if k=="anchor" else 10) for k,v in row.items()}
    assert list(frames)==list(range(10,761,10))
    for key in ("tick","lit","spread","bursts","launched","hits","street","blocked"):
        series = [r[key] for r in frames.values()]
        assert series==sorted(series), key
    for r in frames.values():
        assert r["street"]<=r["hits"]<=r["launched"]<=r["bursts"]<=r["lit"]<=36
    end = frames[760]
    assert 0<end["spread"]<end["lit"] and end["street"]>0
    assert frames[370]["spread"]<frames[380]["spread"]==end["spread"]
    assert frames[390]["hits"]<end["hits"]==end["launched"]==frames[380]["launched"]
    assert all(r["anchor"]==end["anchor"]!=0 for t,r in frames.items() if t>=430)
    print("PASS",path,end)
    return frames

fixed = check(sys.argv[1])
for path in sys.argv[2:]:
    assert check(path)==fixed
    print("PASS camera-independent propagation, launches and landings")
