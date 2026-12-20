"""Verify the hidden two-hit sequence, including the final camera pan."""
from pathlib import Path
import sys
samples={}
for line in Path(sys.argv[1]).read_text().splitlines():
    if line.startswith('GL scraps '):
        values=dict(field.split('=') for field in line.split()[2:])
        row={key:int(value,16 if key=='anchor' else 10) for key,value in values.items()}
        samples[row['frame']]=row
assert samples[90]['rest']==samples[90]['air']==0
assert samples[94]['air']==24
assert sum(s['births'] for s in samples.values())==8
assert any(s['bounce']>0 for s in samples.values())
assert any(s['sparks']>0 and s['smoke']>0 for t,s in samples.items() if t>=160)
assert max(s['smoke'] for s in samples.values())>samples[240]['smoke']
landed=[samples[t] for t in (218,224,230,240)]
assert all(s['rest']==56 and s['burn'] and not s['air'] and not s['bounce'] for s in landed)
assert len({s['camera'] for s in landed})>=3
assert len({s['anchor'] for s in landed})==1 and landed[0]['anchor']
print('PASS 8 impacts, 56 fragments, bounce, cooling, sparks, camera pan')
