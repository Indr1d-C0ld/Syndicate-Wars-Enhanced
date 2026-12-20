"""Check the locomotion rig independently of the OpenGL demo."""
from pathlib import Path
from PIL import Image,ImageChops
from hashlib import sha256
import math
art=Path(__file__).resolve().parents[1]/'mods/metro/impermeabile-vga'
rows=[]
for batch in range(43):
    rows.extend((art/f'andatura-{batch}.txt').read_text().splitlines())
assert len(rows)==21128
reloads=[set() for _ in range(72)]
models=[set() for _ in range(2)]
rotors=[set() for _ in range(64)]
walk=[set() for _ in range(3*8*2)]
run=[set() for _ in range(96*2)]
moves=[set() for _ in range(24)]
falls=[set() for _ in range(16)]
braces=[set() for _ in range(16)]
for n,line in enumerate(rows):
    i,x,y,theta,a,b=map(float,line.split())
    assert n==i and abs(theta)<3.15 and all(0<u<1 for u in (x,y,a,b))
    if n%4==0:
        with Image.open(art/f'andatura-{n//4:03}.png') as tex:
            assert tex.size==(384,384)
            r,g,blue,alpha=tex.split()
            for c in (r,g,blue):
                assert ImageChops.subtract(c,alpha).getbbox() is None
        with Image.open(art/f'zone-andatura-{n//4:03}.png') as mask:
            assert mask.size==(384,384) and mask.mode=='L'
            assert all((v&7)<=6 and (v>>3)<=13 for _,v in mask.getcolors())
    u=192*(n%2);v=192*(n//2%2)
    tile=alpha.crop((u,v,u+192,v+192))
    if 11112<=n<11624:
        rotors[(n-11112)%64].add(sha256(tex.crop((u,v,u+192,v+192)).tobytes()).digest())
    if 11624<=n<12488:
        reloads[(n-11624)//96*8+n%8].add(tex.crop((u,v,u+192,v+192)).tobytes())
    for i,(base,count) in enumerate(((12488,384),(15944,576))):
        if base<=n<base+9*count and (n-base)%count==2:
            models[i].add(tex.crop((u,v,u+192,v+192)).tobytes())
    l,t,r,d=tile.getbbox()
    assert min(l,t)>0 and max(r,d)<192,n
    legs=sha256(tile.crop((0,103,192,192)).tobytes()).digest()
    if n<960:
        if n%320<192:walk[16*(n//320)+8*((n%320)//96)+n%8].add(legs)
    elif 5832<=n<5928:
        braces[(n-5832)//48*8+n%8].add(legs)
    elif 5568<=n<5760:
        falls[(n-5568)//96*8+n%8].add(tile.tobytes())
    else:
        if 4800<=n<5568:
            moves[(n-4800)//256*8+n%8].add(tex.crop((u,v,u+192,v+192)).tobytes())
        for xx,yy in ((x,y),(a,b)):
            assert tile.crop((192*xx-6,192*yy-6,192*xx+6,192*yy+6)).getbbox(),n
        if n<3264:run[(n-960)//1152*96+n%96].add(legs)
assert min(map(len,reloads))>=11  # same raised stance at both ends
assert all(len(bank)==9 for bank in models)
assert min(map(len,rotors))==8
assert min(map(len,walk+run))==12
assert min(map(len,falls))==12
assert min(map(len,braces))==6
assert min(map(len,moves))==30  # both ends of recovery coincide with steady aim
print('PASS 21128 poses, margins, premultiplied colours, masks, 96 unarmed wave reactions, 12 distinct phases and 19880 barrel/port pairs')
