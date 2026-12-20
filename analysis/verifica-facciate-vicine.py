"""Verify pressure scars on a common test quad and the real London receiver."""
from pathlib import Path
import sys

def load(name):
    lines=Path(name).read_text().splitlines()
    def rows(tag):
        for line in lines:
            if line.startswith("GL "+tag+" "):
                yield {k:int(v,16 if k=="signature" else 10)
                       for k,v in (field.split("=") for field in line.split()[2:])}
    samples=[s for s in lines if s.startswith("GL VGA frame=")]
    assert samples and all("outside=0 HUD mismatches=0" in s for s in samples)
    contact,=rows("receiver")
    states={r['frame']:r for r in rows("frontage")}
    assert all(r["total"]==1 and r["face"]==contact["face"] for r in states.values())
    prev=0
    for r in states.values():
        assert r["open"]&prev==prev and r["planned"]&r["open"]==r["open"]
        prev=r["open"]
    return contact,states,list(rows("shock"))

def lab(file,material,hot):
    hit,frames,_=load(file)
    assert hit["kind"]==material and hit["hot"]==hot and hit["loss"]==210
    assert hit["face"]==3125 and frames[480]["visible"] and not frames[480]["chips"]
    assert frames[480]["open"].bit_count()==(5 if hot else 3)
    assert frames[480]["burnt"].bit_count()==(5 if hot else 0)
    assert frames[480]["age"]>=180
    assert max(r["chips"] for r in frames.values())>=8
    assert frames[480]["vents"]==0 and max(f["chips"] for f in frames.values())>0
    if hot:
        assert frames[480]["burnt"] and max(f["vents"] for f in frames.values())>0
    else:
        assert all(not f["burnt"] and not f["vents"] for f in frames.values())
    print('PASS',file,'opened',frames[480]['open'].bit_count(),'burned',frames[480]['burnt'].bit_count())
    return hit["x"],hit["y"],hit["z"]

def street(file):
    hit,frames,events=load(file)
    assert hit["owner"]==52 and hit["face"]==2976 and hit["loss"]==84 and hit["hot"]
    assert events[-1]["hits"]==1 and events[-1]["damage"]==84
    assert frames[760]["open"]==frames[760]["burnt"]==8 and not frames[760]["vents"]
    assert frames[510]["open"]==8 and not frames[510]["burnt"]
    assert frames[520]["burnt"]==8
    if len({r["yaw"] for r in frames.values()})>1:
        assert not frames[520]["visible"] and frames[550]["visible"] and frames[550]["vents"]
    else:
        assert frames[520]["visible"] and frames[520]["vents"] and frames[760]["visible"]
    print("PASS",file,"receiver",hit,"views",sum(f["visible"]>0 for f in frames.values()))
    return hit,[(k,r["planned"],r["open"],r["burnt"]) for k,r in frames.items()]

if __name__=="__main__":
    assert lab(sys.argv[1],1,0)==lab(sys.argv[2],1,1)==lab(sys.argv[3],2,1)
    assert street(sys.argv[4])==street(sys.argv[5])
    print("PASS same building, panel, ignition and fracture history under rotation")
