"""Check aim direction, recovery timing and screen-space muzzle registration."""
from pathlib import Path
import sys
kind,source=sys.argv[1:3]
log=Path(source).read_text()
assert 'GL stride poses=21128 slots=128 test=1' in log
assert 'outside=0 HUD mismatches=0' in log
def events(name):
    for line in log.splitlines():
        if line.startswith(f'GL {name} frame='):
            yield {k:float(v) for k,v in (p.split('=') for p in line.split()[2:])}
poses={(int(r['frame']),int(r['slot'])):r for r in events('aim')}
assert len(poses)==4*72
flashes={(int(r['frame']),int(r['slot'])):r for r in events('combat') if r['flash']}
ticks=(88,136,184) if kind=="ricarica" else (96,144,192) if kind=='mira' else (112,136,184,208)
assert set(flashes)=={(f,k) for k in range(1,5) for f in ticks}
if kind=='mira':
    profiles={int(r['profile']) for r in poses.values()}
    assert profiles==set(range(9))
    periods=[80,112,144,156,104,80,96,112,160]
    for r in poses.values():
        p,tick=int(r['profile']),int(r['tick'])
        if tick>=0:
            assert r['pose']==1536+10536+64*p+8*min(7,tick*96//periods[p])+3
elif kind=='ricarica':
    assert {r['profile'] for r in poses.values()}==set(range(9))
    rendered={(r['frame'],r['slot']):r['pose'] for r in events('stride')}
    for key,r in poses.items():
        frame=(key[0]-80)//2%24
        p=int(r['profile'])
        q=int(r['pose'])-1536
        assert rendered[key]==r['pose']
        if frame<12:
            delta=q-12488-384*p
            assert 0<=delta<384 and delta%96==8*frame+2
        else:
            assert q==11624+96*p+8*(frame-12)+2
else:
    for slot in range(1,5):
        seq=[int(poses[f,slot]['pose'])-1536 for f in range(80,224,2)]
        assert all(q%8==3 for q in seq)
        assert any(9384<=q<10536 for q in seq)
        for k in (0,36):
            side=(slot%2==0)^(k==36)
            bank=15944+576*poses[80,slot]["profile"]+288*side
            samples=[q for q in seq[k:k+36] if q>=15944]
            assert all(bank<=q<bank+288 for q in samples)
            assert len({q//8%12 for q in samples})==12
for key,r in flashes.items():
    q=r['pose']
    if 12648<=q<13160:q=12136+(q-12648)%64
    assert q==poses[key]['pose'] and poses[key]['tick']==0
if len(sys.argv)>3:
    from PIL import Image
    peaks=[]
    for (frame,slot),r in flashes.items():
        with Image.open(Path(sys.argv[3])/f'{kind}-{(frame-42)//2:03}.bmp') as src:
            x,y=round(r['x']),round(r['y'])
            peak=max(sum(c[:3]) for c in src.crop((x-5,y-5,x+6,y+6)).getdata())
            peaks.append(peak)
    print('Muzzle samples',len(peaks),'min peak',min(peaks))
    assert min(peaks)>390
print('PASS',kind,len(poses),'poses',len(flashes),'shots')
