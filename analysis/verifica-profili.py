"""Check colour separation and distinct ground marks on exported game frames."""
from itertools import combinations
from pathlib import Path
from subprocess import check_output

gallery = Path(__file__).resolve().parent / "grafica"
styles = ("convenzionale", "incendiaria", "plasma", "elettromagnetica")

def crop(style, frame):
    image = gallery / f"scoppio-{style}-{frame:03}.png"
    return check_output(["ffmpeg", "-loglevel", "error", "-i", str(image), "-vf",
                         "crop=320:200:100:112", "-pix_fmt", "rgb24", "-f", "rawvideo", "-"])

def difference(a, b):
    return sum(abs(x-y)>12 for x,y in zip(a,b))

marks = {}
for i,style in enumerate(styles):
    start, flash, end = [crop(style, f) for f in (25,30,59)]
    rgb = list(zip(flash[::3],flash[1::3],flash[2::3]))
    red = sum(r>150 and r>b+65 for r,g,b in rgb)
    cyan = sum(g>145 and g>r+50 and b>r+40 for r,g,b in rgb)
    violet = sum(b>140 and b>g+42 and r>g+15 for r,g,b in rgb)
    print(style, red, cyan, violet, difference(start,end))
    if (red,red,cyan,violet)[i]<500 or difference(start,end)<1000:
        raise SystemExit(f"Controllare lampo e residuo del profilo {style}")
    marks[style] = end
for a,b in combinations(styles,2):
    if difference(marks[a],marks[b])<1000:
        raise SystemExit(f"Residui troppo simili per {a} e {b}")
