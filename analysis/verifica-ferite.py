"""Check packed fall poses, garment masks and the four trajectories."""
from pathlib import Path
from PIL import Image

art=Path(__file__).resolve().parents[1]/'mods/metro/impermeabile-vga'
rows=(art/'caduta.txt').read_text().splitlines()
assert len(rows)==384
paths=[[] for _ in range(4)]
marks=set()
for i,line in enumerate(rows):
    n,dy=line.split()
    assert int(n)==i and -.05<=float(dy)<.5
    if i%4==0:
        color=Image.open(art/f'caduta-{i//4:03}.png').getchannel('A')
        zones=Image.open(art/f'zone-caduta-{i//4:03}.png')
        assert color.size==zones.size==(256,256)
        for _,v in zones.getcolors():
            assert v&7<=5
            marks.add(v>>3)
    x,y=128*(i%2),128*(i//2%2)
    tile=color.crop((x,y,x+128,y+128))
    l,t,r,b=tile.getbbox()
    assert min(l,t)>0 and max(r,b)<128,i
    paths[i//96].append(tile.tobytes())
assert {1,2,5,6,8,9,10,12,13}<=marks
assert len(set(map(tuple,paths)))==4
print('PASS 384 pose, 4 cadute, 8 direzioni, maschere del tessuto')
