"""Check the scripted burst and optional paired VGA captures."""
import sys
from pathlib import Path
log=Path(sys.argv[1]).read_text()
assert 'outside=0 HUD mismatches=0' in log
def rows(tag):
    for line in log.splitlines():
        if line.startswith('GL '+tag+' frame='):
            yield {k:int(v) for k,v in (s.split('=') for s in line.split()[2:])}
shots={100:14,112:2,124:6,136:10,148:6,160:2}
events={e['frame']:e for e in rows('ballistics')}
assert {f:e['cases'] for f,e in events.items() if e['cases']}==shots
for f in range(80,232,2):
    lit=sum(1 for period in (24,12,24,36) if 100<=f<172 and (f-100)%period<4)
    assert events[f]['lights']==(0 if '--off' in sys.argv else lit),f
brass=list(rows('brass'))
assert sum(r['shots'] for r in brass)==11
assert any(r['bounce'] for r in brass) and events[220]['rest']==11
assert events[180]['late']>0 and events[220]['smoke']==0
print('PASS 11 cases, three profiles, bounce, settling, residual smoke and light timing')
if '--pixels' in sys.argv:
    from PIL import Image,ImageChops
    directory=Path('work/gl/1280x720')
    def frame(name,n):
        return Image.open(directory/f'{name}-{n:03}.bmp').convert('RGB')
    for n in (28,29,30,31,35,36,37):
        d=ImageChops.difference(frame('ballistica',n),frame('buio',n))
        if n in (28,31,37):
            assert d.getbbox() is None
        else:
            assert sum(max(c)>20 for c in d.crop((382,430,443,520)).getdata())>800
            if n in (35,36):
                x,y,r,b=d.getbbox()
                assert x>=370 and r<450 and y>=420 and b<=565
    clip=Image.open('grafica/ballistica.gif')
    assert clip.n_frames==48
    for i in range(48):
        clip.seek(i)
        src=frame('ballistica',27+i).crop((326,420,568,606)).resize(clip.size,0)
        assert not ImageChops.difference(src,clip.convert('RGB')).getbbox(),i
    print('PASS isolated Uzi spill, dark frames identical, 48 exact VGA frames')
