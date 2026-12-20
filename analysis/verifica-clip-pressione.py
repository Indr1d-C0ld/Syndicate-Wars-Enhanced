"""Verify the VGA palette, visual response and paired camera framing."""
from PIL import Image,ImageChops
def shot(tag,n):
    with Image.open(f'work/front-{tag}/flash-{n:03}.bmp') as src:
        return src.convert('RGB')
clip=Image.open('grafica/pressione.gif')
assert clip.n_frames==96
for i in range(96):
    clip.seek(i)
    src=shot(1 if i<48 else 4,21+i%48).crop((82,88,370,284)).resize(clip.size,0)
    assert ImageChops.difference(clip.convert('RGB'),src).getbbox() is None,i
def blue(tag):
    return sum(b>105 and b>r+35 for r,g,b in shot(tag,60).crop((113,87,312,178)).getdata())
def neon(n):
    return sum(r>b*.82 and r>135 and r>g+55 for r,g,b in shot(4,n).crop((70,88,350,193)).getdata())
assert blue(166)>blue(55)>100
assert neon(22)>100 and neon(64)>100
print('PASS 96 exact VGA frames, broken glass',blue(55),blue(166),'neon before/after',neon(22),neon(64))
