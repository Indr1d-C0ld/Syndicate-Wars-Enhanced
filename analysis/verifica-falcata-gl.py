"""Check the real GL draw list and optional captured muzzle pixels."""
from pathlib import Path
import sys
log=Path(sys.argv[1]).read_text()
assert 'GL stride poses=21128 slots=128 test=1' in log
def rows(tag):
    for line in log.splitlines():
        if line.startswith('GL '+tag+' frame='):
            yield {k:float(v) for k,v in (s.split('=') for s in line.split()[2:])}
poses={(int(r['frame']),int(r['slot'])):int(r['pose']) for r in rows('stride')}
for slot in range(1,5):
    draws=[r for r in rows('stride') if r['slot']==slot]
    stages={int(r['stage']) for r in draws}
    assert set(range(32))<=stages and set(range(32+(slot%2)*4,36+(slot%2)*4))<=stages
    assert min(r['frame'] for r in draws)==80 and max(r['frame'] for r in draws)==206
    for r in draws:
        pose=int(r['pose'])-1536
        if pose<960:
            assert pose%320//8==r['stage']
        else:
            group=(pose-960)//96
            assert (group+12 if group<12 else group-12 if group<24 else group)==r['stage']
lit=[]
for r in rows('combat'):
    frame=int(r['frame'])
    assert r['pose']==poses[frame,int(r['slot'])]
    if not r['flash']:continue
    assert (frame-42)%24 in (6,8)
    if len(sys.argv)>2:
        from PIL import Image
        f=Path(sys.argv[2])/f'falcata-{(frame-42)//2:03}.bmp'
        with Image.open(f) as im:
            x,y=round(r['x']),round(r['y'])
            px=im.crop((x-4,y-4,x+5,y+5))
            lit.append(max(sum(c[:3]) for c in px.getdata()))
if len(sys.argv)>2:
    print('Muzzle samples',len(lit),'minimum peak',min(lit))
    assert len(lit)>=20 and min(lit)>400
print('PASS 4 agents, walk/run cycles, both pivots, start and braking, matching firing poses')
