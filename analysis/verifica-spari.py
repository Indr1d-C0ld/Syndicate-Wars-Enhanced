"""Measure the rendered trail between the two anchors of the London fixture."""
from pathlib import Path
from subprocess import check_output

root = Path(__file__).resolve().parent / 'grafica'
profiles = {
    18: lambda r,g,b: r > g + 15 and g > b + 12,
    33: lambda r,g,b: b > r + 38 and g > r + 25,
    48: lambda r,g,b: b > g + 28 and r > g + 10,
    63: lambda r,g,b: r > g + 50 and r > b + 42,
    78: lambda r,g,b: g > r + 36 and g > b + 9,
}
for frame, match in profiles.items():
    img = root / f'spari-{frame:03}.png'
    data = check_output(['ffmpeg','-loglevel','error','-i',str(img),
                         '-vf','crop=226:224:240:160','-pix_fmt','rgb24','-f','rawvideo','-'])
    rows = set()
    for i in range(0,len(data),3):
        y,x = divmod(i//3,226)
        if abs(x+240-(221.44+(y+160-128.88)*264.96/295.2))<13 and match(*data[i:i+3]):
            rows.add(y)
    print(f'{img.name}  {len(rows)}/224')
    if len(rows)<60:
        raise SystemExit(f'Scia mancante o colore errato in {img.name}')
