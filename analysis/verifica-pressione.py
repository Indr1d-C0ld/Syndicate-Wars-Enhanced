"""Measure the London pressure wave, plate oscillation and pane release."""
from pathlib import Path
import sys
log=Path(sys.argv[1]).read_text()
style,target,power=map(int,sys.argv[2:5])
def samples():
    for line in log.splitlines():
        if line.startswith('GL pressure frame='):
            yield {k:float(v) for k,v in (p.split('=') for p in line.split()[2:])}
rows=list(samples())
assert rows and 'outside=0 HUD mismatches=0' in log
assert any(r['arcs']>0 and r['blocked']>0 for r in rows)
assert all(r['arcs']==r['hot']==0 for r in rows if r['frame']<=112)
assert max(r['hot'] for r in rows)==(0 if style==4 else 20)
end=rows[-1]
assert end['active']==end['arcs']==end['hot']==0
if target==4:
    flex=[r['bend'] for r in rows]
    assert end['panels']==0 and end['signs']==1
    assert min(flex)<0<end['bend']<max(flex)
    assert abs(end['bend']-.23*end['peak'])<.015
elif target==1:
    direct=int(end['panes'])
    panes=direct.bit_count()
    if style==3 or (style==1 and power>=130):
        assert log.count("GL secondary frame=")==1
    elif style in (1,4):
        assert "GL secondary frame=" not in log
    if style==2 and power==100:
        assert panes==3 and end["panels"]==12
        phases=[dict(p.split("=") for p in line.split()[2:]) for line in log.splitlines() if line.startswith("GL cascade frame=")]
        def when(key,value):return next(int(row["frame"]) for row in phases if int(row[key])==value)
        assert when("open",7)<when("open",23)<when("open",63)
        assert when("burnt",2)<when("burnt",7)<when("burnt",63)
        assert int(phases[-1]["weak"])==56
        assert log.count("GL secondary frame=")==1
        assert any(r["arcs"] and r["frame"]>when("burnt",7) for r in rows)
        assert direct==7 and int(phases[-1]["open"])==63
    elif style==2:
        assert panes*2<=end['panels']<=12
    else:
        assert panes*2==end['panels'] and panes<=6
        if power>=100 and style!=4:assert panes==6
    if power==55 and style==1:assert panes==4
    if panes:
        first=lambda k:next(r['frame'] for r in rows if r[k]>0)
        assert first('arcs')<=first('glass')<first('panels')
print('PASS',sys.argv[1], 'panels',int(end['panels']),'flex',end['bend'])
