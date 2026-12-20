"""Check 16 frames per heading, premultiplied colours and planted feet."""
from pathlib import Path
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1]/'mods/metro/impermeabile-vga'
for heading in range(8):
    bodies=set()
    bases=[]
    for phase in range(16):
        k=phase*8+heading
        for layer in ('corpo','leggera','pesante','zone'):
            with Image.open(root/f'attesa-{layer}-{k:03}.png') as im:
                assert im.size==(256,256)
                if layer=='zone':
                    assert im.mode=='L' and all(v&7<=5 and v>>3<=13 for _,v in im.getcolors())
                    continue
                assert im.mode=='RGBA'
                r,g,b,a=im.split()
                for rgb in (r,g,b):
                    assert ImageChops.subtract(rgb,a).getbbox() is None
                if layer=='corpo':
                    bodies.add(im.tobytes())
                    bases.append(a.getbbox()[3])
                    assert len(a.getcolors())>2
    assert len(bodies)==16 and max(bases)-min(bases)<=1,(heading,bases)
print('PASS 512 idle maps, distinct poses, antialiased coverage and foot anchors')
