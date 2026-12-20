"""Measure four paths independently of projection and zoom."""
from pathlib import Path
import math,sys
log=Path(sys.argv[1]).read_text()
assert 'GL stride poses=21128 slots=128' in log
assert 'GL VGA frame=240' in log and 'outside=0 HUD mismatches=0' in log
tracks=[{} for _ in range(4)]
for line in log.splitlines():
    if not line.startswith('GL skid frame='):continue
    r={k:float(v) for k,v in (part.split('=') for part in line.split()[2:])}
    tracks[int(r['slot'])-1][r['frame']]=r
for i,track in enumerate(tracks):
    assert min(track)==138 and max(track)>=240
    rows=list(track.values())
    pos=[(r['x'],r['z']) for r in rows]
    assert len(set(p for r,p in zip(rows,pos) if r['age']>=15))==1
    assert math.dist(pos[0],pos[-1])>70
    assert any(r['dx'] or r['dy'] for r in rows)
    # Friction can reduce speed, never accelerate the body after contact.
    speeds=[math.dist(a,b)/(s['age']-r['age']) for a,b,r,s in zip(pos,pos[1:],rows,rows[1:])]
    assert all(v<=u+.12 for u,v in zip(speeds,speeds[1:]))
    if i==0:
        contact=rows[-1]['hit']
        assert 0<contact<12
        assert len(set(p for r,p in zip(rows,pos) if r['age']>=contact))==1
    else:assert not rows[-1]['hit']
    print('PASS',i+1,round(math.dist(pos[0],pos[-1]),2),pos[-1])
