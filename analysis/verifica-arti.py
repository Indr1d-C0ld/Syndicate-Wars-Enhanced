"""Check both sides of each reaction at every angle and grip."""
from pathlib import Path
from PIL import Image
import math
art=Path(__file__).resolve().parents[1]/'mods/metro/impermeabile-vga'
rows=(art/'arti.txt').read_text().splitlines()
assert len(rows)==384
poses=[set() for _ in range(96)]
for i,line in enumerate(rows):
    n,x,y,theta,px,py=map(float,line.split())
    assert n==i and math.isfinite(theta)
    assert all(0<a<1 for a in (x,y,px,py))
    if i%4==0:
        alpha=Image.open(art/f'arti-{i//4:03}.png').getchannel('A')
        zones=Image.open(art/f'zone-arti-{i//4:03}.png')
        assert alpha.size==zones.size==(256,256)
        assert all((v&7)<=6 and ((v>>3)&15)<=13 for _,v in zones.getcolors())
    u=i%2*128;v=i//2%2*128
    tile=alpha.crop((u,v,u+128,v+128))
    l,t,r,b=tile.getbbox()
    assert min(l,t)>0 and max(r,b)<128,i
    poses[i%96].add(tile.tobytes())
    if i%96<72:
        assert tile.crop((128*x-4,128*y-4,128*x+4,128*y+4)).getbbox(),i
assert min(map(len,poses))==4
print('PASS 384 reazioni, 4 varianti per posa, margini e volate')
