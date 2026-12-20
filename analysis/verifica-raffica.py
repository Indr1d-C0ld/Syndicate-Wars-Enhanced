"""Check aim direction, recovery timing and screen-space muzzle registration."""
from pathlib import Path
import sys
kind,source='raffica',sys.argv[1]
log=Path(source).read_text()
assert 'GL stride poses=21128 slots=128 test=1' in log
assert 'outside=0 HUD mismatches=0' in log
def events(name):
    for line in log.splitlines():
        if line.startswith(f'GL {name} frame='):
            yield {k:float(v) for k,v in (p.split('=') for p in line.split()[2:])}
rows={(r['frame'],r['slot']):r for r in events('mechanism')}
assert len(rows)==288
ticks=range(92,157,8)
flashes={(int(r['frame']),int(r['slot'])):r for r in events('combat') if r['flash']}
assert set(flashes)=={(f,k) for k in range(1,5) for f in ticks}
for slot,profile in enumerate([0,1,3,6],1):
    seq=[rows[f,slot] for f in range(80,223,2)]
    assert all(r['profile']==profile for r in seq)
    assert seq[0]['heat']==0 and seq[-1]['heat']<=16
    peaks=[rows[f,slot]['heat'] for f in ticks]
    assert all(a<b or a==b==255 for a,b in zip(peaks,peaks[1:]))
    assert all(rows[f,slot]['heat']>=rows[f+2,slot]['heat'] for f in range(156,222,2))
    for f in ticks:
        assert flashes[f,slot]['pose']==rows[f,slot]['pose']
    if slot==2:
        assert len({r['rotor'] for r in seq[6:39]})>=6
        assert all((r['pose']-12648)//64==r['rotor'] for r in seq)
        assert len({r['rotor'] for r in seq[39:47]})>1
        assert len({r['rotor'] for r in seq[-4:]})==1
    if slot==1:
        assert all(rows[f+2,slot]['bolt']>0 and rows[f+6,slot]['bolt']==0 for f in ticks)
    if slot==4:
        assert len({r['pulse'] for r in seq})>=3
if len(sys.argv)>2:
    from PIL import Image
    peaks=[]
    for (frame,slot),r in flashes.items():
        with Image.open(Path(sys.argv[2])/f'{kind}-{(frame-42)//2:03}.bmp') as src:
            x,y=round(r['x']),round(r['y'])
            peak=max(sum(c[:3]) for c in src.crop((x-5,y-5,x+6,y+6)).getdata())
            peaks.append(peak)
    print('Muzzle samples',len(peaks),'min peak',min(peaks))
    assert min(peaks)>390
print('PASS',kind,len(rows),'poses',len(flashes),'shots')
