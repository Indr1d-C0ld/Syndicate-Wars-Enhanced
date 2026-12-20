"""Measure the two distinct fracture sites on the fixed London camera."""
from pathlib import Path
from subprocess import check_output

def sample(material, frame, x, y):
    src = Path(__file__).parent / 'grafica' / f'impronte-{material}-{frame:03}.png'
    data = check_output(['ffmpeg','-loglevel','error','-i',str(src),'-vf',
                         f'crop=80:80:{x-40}:{y-40}', '-f','rawvideo','-pix_fmt','rgb24','-'])
    return [tuple(data[i:i+3]) for i in range(0,len(data),3)]

for material in ('vetro','cemento','metallo'):
    a = [sample(material, f, 131, 176) for f in (25,45,65,90)]
    b = [sample(material, f, 291, 183) for f in (65,90)]
    def bright(pixels):
        return sum(max(rgb)>85 for rgb in pixels)
    print(material, list(map(bright,a)), list(map(bright,b)))
    first, second, third, final = map(bright, a)
    before, after = map(bright, b)
    if not (first > 30 and first < second < third and final > first and before < 15 and after > 40):
        raise SystemExit(f'Controllare la crescita delle fratture su {material}')
