"""Verify the opened rooms in the exported 720p frames, independent of GL counters."""
from pathlib import Path
from subprocess import check_output

gallery = Path(__file__).resolve().parent / 'grafica'

def rooms(side,frame):
    src=gallery/f'breccia-{side}-{frame:03}.png'
    data=check_output(['ffmpeg','-loglevel','error','-i',str(src),'-pix_fmt','rgb24','-f','rawvideo','-'])
    counts=[]
    for level in range(2):
        for col in range(3):
            cx,cy=150+65*col,189-13*col-49*level
            lit=0
            for y in range(cy-13,cy+13):
                for x in range(cx-18,cx+18):
                    i=3*(y*1280+x)
                    r,g,b=data[i:i+3]
                    lit+=b>88 and b>r+30 and g>r+12
            counts.append(lit)
    return counts

for side in ('sinistra','destra'):
    for frame in (47,90):
        values=rooms(side,frame)
        print(side,frame,values)
        mask=sum(1<<i for i,n in enumerate(values) if n>190)
        expected={'sinistra':{47:0x01,90:0x0b},'destra':{47:0x20,90:0x34}}
        if mask!=expected[side][frame]:
            raise SystemExit(f'Controllare le aperture a {side}, fotogramma {frame}')
