"""Inspect native draw events, including repeated frames and cooldown."""
from pathlib import Path
import sys

kind,source=sys.argv[1:3]
log=Path(source).read_text()
def rows(event):
    for line in log.splitlines():
        if line.startswith('GL '+event+' frame='):
            yield {k:float(v) for k,v in (field.split('=') for field in line.split()[2:])}

events={r['frame']:r for r in rows('postfire')}
assert 'outside=0 HUD mismatches=0' in log
if kind=='ricarica':
    assert {f:r['drop'] for f,r in events.items() if r['drop']}=={112:1,114:1,208:1,210:1}
    magazines=list(rows('magazine'))
    assert {r['weapon'] for r in magazines}=={1,15}
    ids={r['id'] for r in magazines}
    assert len(ids)==4
    for actor in ids:
        seq=[r for r in magazines if r['id']==actor]
        assert seq[0]['age']==0 and seq[-1]['contacts']==3
        assert any(0<r['contacts']<3 for r in seq)
        assert all(a['age']<b['age'] and a['contacts']<=b['contacts'] for a,b in zip(seq,seq[1:]))
        settled=[r for r in seq if r['contacts']==3 and r['frame']>=220]
        assert len({(r['x'],r['y']) for r in settled})==1
    assert events[240]['rest']==4
    print('PASS 4 magazine releases, flight, rebounds and stable rest')
elif kind=='raffica':
    assert not any(r['drop'] for r in events.values())
    assert events[90]['heat']==0 and events[222]['heat']==0
    assert events[168]['heat']>=8 and events[168]['echo']==4
    assert events[204]['echo']==0 and events[204]['heat']>0
    assert any(r['late']>0 and r['frame']>156 for r in rows('brass'))
    print('PASS sustained heat, residual smoke and fading weapon light')
else:
    raise ValueError(kind)
