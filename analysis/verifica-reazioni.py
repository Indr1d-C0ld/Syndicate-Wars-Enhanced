"""Verify the VGA capture against native positions and renderer counters."""
from pathlib import Path
import sys
mode,path=sys.argv[1:]
def records(tag):
    for line in Path(path).read_text().splitlines():
        if line.startswith("GL "+tag+" "):
            yield dict((k,int(v)) for k,v in (field.split('=') for field in line.split()[2:]))
if mode=='attesa':
    rows=list(records('breathe'))
    for slot in range(4):
        agent=[s for s in rows if s['slot']==slot and 130<=s['frame']<=230]
        assert len({s['pose']//8 for s in agent})==16
        assert len({(s['x'],s['y'],s['size'],s['pose']%8) for s in agent})==1
    assert max(s['scale'] for s in rows)>1.5*min(s['scale'] for s in rows)
    print('PASS 16 phases per agent, stable framing after zoom')
else:
    rows=list(records('reaction'))
    assert any(r['waves'] and r['flying'] and r['frame']<130 for r in rows)
    assert any(r['wheels'] and r['flying'] and 154<=r['frame']<170 for r in rows)
    assert any(r['heat'] and r['flames'] for r in rows)
    assert all(not r['flames'] and not r['flying'] for r in rows if r['frame']>=220)
    assert not any(r['heat'] or r['waves'] or r['wheels'] for r in rows if r['frame']<116)
    print('PASS blast, vehicle sweep, ignition and cooling')
