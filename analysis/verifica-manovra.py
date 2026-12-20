"""Check weapon transitions, mirrored impacts and ground contacts in GL."""
from pathlib import Path
import sys
log=Path(sys.argv[1]).read_text()
assert 'GL stride poses=21128 slots=128 test=1' in log
assert 'outside=0 HUD mismatches=0' in log
def rows(tag):
    for line in log.splitlines():
        if line.startswith('GL '+tag+' frame='):
            yield dict((k,float(v)) for k,v in (s.split('=') for s in line.split()[2:]))
poses={(int(r['frame']),int(r['slot'])):int(r['pose']) for r in rows('stride')}
for slot,group in enumerate([2,0,1,2],1):
    track=[poses[f,slot] for f in range(80,234,2)]
    base=6336+256*group+3
    assert track[:8]==[base+8*i for i in range(8)]
    assert track[8:12]==[7299+group*24+8*i for i in (0,1,2,2)]
    assert track[12:24]==[base+8*i for i in range(8,20)]
    assert track[32:38]==[base+8*(20+6*((slot-1)%2)+i) for i in range(6)]
    assert track[38:46]==track[:8][::-1]
    assert track[46:]==[7107+96*((slot-1)%2)+8*min(i,11) for i in range(31)]
    # The native opening zoom settles between frames 80 and 82 at 1080p.
    sizes=[r['size'] for r in rows('stride') if r['slot']==slot]
    assert abs(sizes[0]-sizes[1])<=1 and len(set(sizes[1:]))==1
hot=[r for r in rows('combat') if r['flash']]
assert len(hot)==8 and {r['frame'] for r in hot}=={96,98}
print('PASS 4 agents, stable scale from frame 82, 3 grips, 8 muzzle samples, mirrored impacts and 12-stage falls')
if len(sys.argv)>2:
    from PIL import Image,ImageChops
    directory=Path(sys.argv[2])
    with Image.open('grafica/manovra.gif') as clip:
        assert clip.n_frames==46
        y=[int(r['y'])-99 for r in rows('stride') if r['slot']==2]
        for n in range(46):
            clip.seek(n)
            with Image.open(directory/f'manovra-{n+19:03}.bmp') as src:
                box=src.convert('RGB').crop((328,y[n],564,y[n]+186))
                diff=ImageChops.difference(clip.convert('RGB'),box.resize(clip.size,0))
                assert diff.getbbox() is None,n
    print('PASS 46 frames, exact VGA pixel match')
