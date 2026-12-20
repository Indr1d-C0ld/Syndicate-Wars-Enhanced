"""Check shell breakage independent of clipping and camera orientation."""
import sys
from pathlib import Path

def check(path):
    frames = [dict((k, int(v)) for k, v in (pair.split('=') for pair in line.split()[2:]))
              for line in Path(path).read_text().splitlines() if line.startswith('GL shell frame=')]
    assert frames and frames[-1]['frame'] == 480
    assert all(not f['drawn'] for f in frames if f['frame'] < 100)
    assert any(f['drawn'] and f['glass'] and f['metal'] for f in frames)
    assert any(f['held'] and f['falling'] and f['gone'] and f['drawn'] for f in frames)
    assert any(f['shards'] and f['splinters'] for f in frames)
    assert all(f['splinters'] % 4 == 0 for f in frames)
    assert all(not f['drawn'] for f in frames if f['frame'] >= 450)
    active = [f for f in frames if f['glass']]
    assert all(a['gone'] <= b['gone'] for a, b in zip(active, active[1:]))
    assert active[-1]['gone'] and not active[-1]['falling'] and not active[-1]['held']
    print('PASS facade', active[-1]['gone'], 'panels,', active[-1]['glass'], 'glass,',
          active[-1]['metal'], 'metal, maximum', max(f['splinters'] for f in frames), 'glass triangles')
    return [tuple(f[k] for k in ('frame','held','falling','gone','glass','metal','splinters')) for f in frames]

if __name__ == '__main__':
    baseline = check(sys.argv[1])
    for name in sys.argv[2:]:
        assert check(name) == baseline
        print('PASS identical fracture sequence under camera rotation')
