"""Count hot pixels on the facade independently of the animation counters."""
from pathlib import Path
from subprocess import check_output

gallery = Path(__file__).resolve().parent / 'grafica'

def hot(side, frame):
    src = gallery / f'incendio-{side}-{frame:03}.png'
    data = check_output(['ffmpeg','-loglevel','error','-i',str(src),'-vf',
                         'crop=240:160:96:56','-pix_fmt','rgb24','-f','rawvideo','-'])
    return sum(r > 180 and r > b + 88 and r > g + 24
               for r,g,b in zip(data[::3],data[1::3],data[2::3]))

for side in ('sinistra','destra'):
    values = [hot(side, frame) for frame in (90,100,116,150,210)]
    print(side,values)
    cold, first, burst, last, dark = values
    tail_ok = dark < 40 if side == 'sinistra' else dark > 100
    if not (cold < 40 and first > 250 and burst > first*2 and last > 100 and tail_ok):
        raise SystemExit(f'Controllare le fiamme a {side}')
