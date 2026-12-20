"""Structural sequence checks on the two London fixtures."""
from pathlib import Path
import sys
def series(text,tag):
    result={}
    for line in text.splitlines():
        if line.startswith(f'GL {tag} frame='):
            row=dict(f.split('=') for f in line.split()[2:])
            result[int(row['frame'])]=row
    return result
if '--gif' in sys.argv:
    from PIL import Image,ImageChops
    im=Image.open('grafica/strutture.gif')
    assert im.n_frames==93
    for n in range(93):
        im.seek(n)
        with Image.open(f'work/gl/1280x720/breach-{25+n*2:03}.bmp') as frame:
            src=frame.convert('RGB').crop((68,52,356,248)).resize(im.size,0)
            assert not ImageChops.difference(im.convert('RGB'),src).getbbox(),n
    print('PASS 93 frames, exact VGA colours')
    sys.exit(0)
for path in sys.argv[1:]:
    text=Path(path).read_text()
    assert 'GL VGA frame=480' in text and 'outside=0 HUD mismatches=0' in text
    state=series(text,'frameDamage')
    if 'GL ruin frame=' in text:
        ruin=series(text,'ruin')
        assert state[90]['haze']=='0'
        assert any(int(r['haze'])>0 for r in state.values())
        assert ruin[480]['clouds']=='0' and int(state[480]['haze'])>0
        assert ruin[450]['anchor']==ruin[480]['anchor']!='00000000'
        print(path,'PASS 6 floors, settled debris and residual dust')
        continue
    heat=series(text,'heat')
    part=series(text,'partial')
    assert state[240]['exposed']=='3' and state[240]['snapped']=='0'
    assert any(int(r['flakes'])>0 for r in state.values())
    assert part[240]['panels']=='6'
    assert int(heat[480]['burnt'],16).bit_count()>=5
    assert int(state[480]['snapped'])>=5 and int(state[480]['dropped'])>=4
    assert int(part[480]['panels'])==2*int(part[480]['open'],16).bit_count()
    assert part[480]['native']=='0'
    print(path,'PASS joint separation, panel release and propagation')
