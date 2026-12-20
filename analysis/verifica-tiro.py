"""Check rendered muzzle light, pose metadata and foot registration."""
from pathlib import Path
import math
from PIL import Image, ImageChops

root = Path(__file__).resolve().parent
art = root.parent / 'mods/metro/impermeabile-vga'
tips = (art/'tiro.txt').read_text().splitlines()
assert len(tips)==96
for i,line in enumerate(tips):
    pose,x,y,angle = map(float,line.split())
    assert pose==i and 0<x<1 and 0<y<1 and math.isfinite(angle)
    alpha=Image.open(art/f'tiro-{i}.png').getchannel('A')
    assert alpha.crop((x*256-6,y*256-6,x*256+6,y*256+6)).getbbox(), i
    zone=Image.open(art/f'settori-{i}.png')
    assert all((v&7)<=6 and (v>>3)<=13 for _,v in zone.getcolors())
    aim = Image.open(art/f'tiro-{i-i%32+i%8}.png').getchannel('A')
    assert ImageChops.difference(aim,alpha).crop((0,235,256,256)).getbbox() is None, i

lit=[]
for line in (root/'work/tiro-test2.log').read_text().splitlines():
    if not line.startswith('GL combat frame=') or 'flash=1' not in line: continue
    f,slot,pose,size,x,y,flash = [float(t.split('=')[1]) for t in line.split()[2:]]
    if (f-42)%24!=6: continue
    frame=int(f-42)//2
    path=root/'work/gl/1280x720'/f'tiro-{frame:03}.bmp'
    with Image.open(path) as im:
        patch=im.crop((int(x)-3,int(y)-3,int(x)+4,int(y)+4))
        lit.append(max(sum(rgb[:3]) for rgb in patch.getdata()))
print('poses=96, peak light at muzzle',len(lit),min(lit),max(lit))
assert len(lit)==32 and min(lit)>400
