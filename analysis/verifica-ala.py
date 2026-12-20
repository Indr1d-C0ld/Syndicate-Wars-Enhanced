"""Check the partial collapse, the standing interval and its final handoff."""
from pathlib import Path
import sys

def check(name):
    lines = Path(name).read_text().splitlines()
    def data(tag):
        for line in lines:
            if line.startswith('GL '+tag+' '):
                yield dict(pair.split('=') for pair in line.split()[2:])
    source, = data('wingSource')
    sector = source['sector']
    assert 0 < int(source['after']) <= int(source['before'])*.60
    states = {int(r['frame']):r for r in data('wing')}
    assert states[80]['part'] == '0'
    assert all(r['part']==sector for t,r in states.items() if 90<=t<388)
    assert all(int(states[t]['panels'])>0 and states[t]['standing']=='1'
               and states[t]['rooms']=='36' for t in range(300,381,10))
    assert all(r['part']=='0' and r['inherited']==sector for t,r in states.items() if t>=390)
    assert states[390]['rooms']=='36' and states[760]['rooms']=='0'
    skin = {int(r['frame']):r for r in data('shell')}
    assert any(int(r['held']) and int(r['falling']) for t,r in skin.items() if 90<t<300)
    assert all(skin[t]['held']==skin[t]['falling']=='0' for t in range(330,381,10))
    assert skin[380]['gone']==skin[330]['gone']!='0'
    assert int(skin[380]['gone']) + int(skin[740]['gone']) == 1050
    contacts = [(int(r['tick']),int(r['landed'])) for r in data('collision')]
    assert contacts[-1][1]==18 and all(a[1]<=b[1] for a,b in zip(contacts,contacts[1:]))
    assert all('HUD mismatches=0' in line for line in lines if line.startswith('GL VGA frame='))
    print('PASS', name, 'HP', source['before'], '->', source['after'], 'sector', sector,
          'detached', skin[380]['gone'], 'remaining', skin[740]['gone'], '18 final contacts')
    return [(t,r['part'],r['rooms'],r['inherited'],skin[t]['gone']) for t,r in states.items()], contacts

baseline=check(sys.argv[1])
for path in sys.argv[2:]:
    assert check(path)==baseline
    print('PASS same sector, rooms, timing and contact counts under rotation')
