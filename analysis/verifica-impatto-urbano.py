"""Compare true collapse timing and resting geometry across camera angles."""
from pathlib import Path
import sys
def check(path):
    log=Path(path).read_text()
    assert 'outside=0 HUD mismatches=0' in log
    def rows(tag):
        for line in log.splitlines():
            if line.startswith('GL '+tag+' frame='):
                yield dict(pair.split('=') for pair in line.split()[2:])
    events=list(rows('collision'))
    assert events and int(events[-1]['groups'])==1 and int(events[-1]['landed'])==24
    assert all(int(r['solids'])>0 for r in events if int(r['landed']))
    assert any(int(r["split"]) >= 2 for r in events), "no staggered floors"
    sequence=[(int(r['tick']),int(r['landed'])) for r in events]
    assert all(a[1]<=b[1] for a,b in zip(sequence,sequence[1:]))
    anchor={r['anchor'] for r in rows('ruin') if int(r['frame'])>=450}
    assert len(anchor)==1 and '00000000' not in anchor
    print('PASS 24 landings, visible geometry, stable anchor',next(iter(anchor)))
    return sequence,anchor
baseline=check(sys.argv[1])
for path in sys.argv[2:]:
    assert check(path)==baseline
    print('PASS identical timing and final positions under camera rotation')
