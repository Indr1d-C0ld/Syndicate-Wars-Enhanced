"""Check damage, secondary hit, visual lifetime and deterministic room state."""
import sys
from pathlib import Path

def check(path):
    lines=Path(path).read_text().splitlines()
    def rows(tag):
        for line in lines:
            if line.startswith('GL '+tag+' '):
                yield dict(field.split('=') for field in line.split()[2:])
    hit,=rows('roomHit')
    assert int(hit['before'])-int(hit['after'])==900
    frames={int(r['frame']):r for r in rows('fittings')}
    assert len(frames)==76
    def samples(key):
        return [int(r[key]) for r in frames.values()]
    assert all(max(samples(key))>0 for key in ('leaks','fires','arcs','particles'))
    assert all(int(frames[t]['rooms'])==36 for t in range(260,391,10))
    assert 0<int(frames[270]['broken'])<int(frames[360]['broken'])<=36
    assert len({r['lit'] for t,r in frames.items() if 230<=t<=360})>=3
    # The last ignition precedes collapse. Its damage takes several ticks to appear.
    assert int(frames[380]['broken'])+1==int(frames[390]['broken'])==int(frames[400]['broken'])
    assert int(frames[380]['fires'])+1==int(frames[390]['fires'])
    assert all(sum(int(r[k]) for k in ('rooms','lit','broken','leaks','fires','arcs','particles'))==0
               for t,r in frames.items() if t>=710 or t<=90)
    print('PASS furniture',frames[270]['broken'],'->',frames[360]['broken'],
          'peak leaks',max(samples('leaks')),'fires',max(samples('fires')),'arcs',max(samples('arcs')))
    return [(t,r['state']) for t,r in frames.items()]

states=check(sys.argv[1])
for path in sys.argv[2:]:
    assert check(path)==states
    print('PASS room state under camera rotation')
