"""One controlled hot facade, plus negative cases for glass and a sign."""
from pathlib import Path
import sys
log=Path(sys.argv[1]).read_text()
def rows(tag):
    for line in log.splitlines():
        if line.startswith('GL '+tag+' frame='):
            yield {k:int(v,16 if k=='anchor' else 10) for k,v in (p.split('=') for p in line.split()[2:])}
frames=list(rows('lintel'))
assert frames and 'outside=0 HUD mismatches=0' in log
if '--cold' in sys.argv:
    assert not any(sum(r[k] for k in ('bend','fall','hit','rest','fires')) for r in frames)
    print('PASS no collapse or fuel fire on cold damage')
    sys.exit(0)
assert len(list(rows('secondary')))==1
def first(key,n=1):
    return next(r['frame'] for r in frames if r[key]>=n)
open_at=next(r['frame'] for r in rows('cascade') if r['open']==r['burnt']==63)
assert first('dust')<open_at<=first('bend',3)<first('fall')<first('fall',2)<first('fall',3)
hits=[r['frame'] for r in frames if r['hit']]
impacts=[f for i,f in enumerate(hits) if i==0 or f-hits[i-1]>4]
assert len(impacts)==3,impacts
assert impacts[0]==first('chips')==first('glow')<first('fires')<first('rest',3)
assert all(a['rest']<=b['rest'] for a,b in zip(frames,frames[1:]))
anchors={r['anchor'] for r in frames if r['rest']==3}
assert len(anchors)==1 and 0 not in anchors
assert frames[-1]['rest']==3 and not any(frames[-1][k] for k in ('dust','glow','fires','chips'))
print('PASS shock dust, secondary blast, three impacts',impacts,'fire out, stable rubble',hex(anchors.pop()))
