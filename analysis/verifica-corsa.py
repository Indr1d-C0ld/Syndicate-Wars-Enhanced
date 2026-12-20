"""Validate the packed rig and the measured flash in all eight headings."""
from pathlib import Path
import math
from PIL import Image

root=Path(__file__).resolve().parent
art=root.parent/'mods/metro/impermeabile-vga'
rows=(art/'moto.txt').read_text().splitlines()
assert len(rows)==672
feet=[set() for _ in range(96)]
for i,line in enumerate(rows):
    if i%4==0:
        color=Image.open(art/f'moto-{i//4:03}.png').getchannel('A')
        zones=Image.open(art/f'zone-moto-{i//4:03}.png')
        assert color.size==zones.size==(256,256) and all((v&7)<=6 and (v>>3)<=13 for _,v in zones.getcolors())
    n,x,y,theta,px,py=map(float,line.split())
    assert n==i and math.isfinite(theta)
    u=128*(i%2);v=128*(i//2%2)
    a=color.crop((u,v,u+128,v+128))
    l,t,r,b=a.getbbox()
    assert min(l,t)>0 and max(r,b)<128,i
    if i<648:
        for xx,yy in ((x,y),(px,py)):
            assert 0<xx<1 and 0<yy<1
            assert a.crop((128*xx-4,128*yy-4,128*xx+4,128*yy+4)).getbbox(),i
    if i<576:
        feet[i%96].add(a.crop((0,93,128,128)).tobytes())
assert min(map(len,feet))>=4
light=[]
for line in (root/'opengl/prove/corsa-1280x720.log').read_text().splitlines():
    if not line.startswith('GL combat frame='):continue
    f,slot,pose,size,x,y,flash=[float(pair.split('=')[1]) for pair in line.split()[2:]]
    if (f-42)%24!=6:continue
    assert flash==1 and 96<=pose<672
    with Image.open(root/f'work/gl/1280x720/corsa-{(int(f)-42)//2:03}.bmp') as im:
        patch=im.crop((int(x)-3,int(y)-3,int(x)+4,int(y)+4))
        light.append(max(sum(rgb[:3]) for rgb in patch.getdata()))
print('Running 576, impacts 96, muzzle flashes',len(light),'minimum peak',min(light))
assert len(light)==32 and min(light)>400
