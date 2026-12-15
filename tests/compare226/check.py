"""Check order numbers, numeric errors, packet fields, script results and rendered dots."""
import csv, sys, ast, json, re
from pathlib import Path
base=Path(sys.argv[1])
def lines(name):return (base/name).read_text(encoding="utf-8").splitlines()
def fields(l):return dict(re.findall(r'(\w+)=(-?[\d,]+)',l))
cases=[]
for l in lines('cursor.tsv')[1:]:
    v=list(map(int,l.split()))
    assert len(v)==23 and v[10:12]==v[15:17] and v[19:21]==v[21:23],l
    cases.append(v)
assert len(cases)>=17950
extra=lines('extended.tsv')
for line in extra:
    v=list(map(int,line.split()))
    assert len(v)==20 and v[9:11]==v[14:16],line
assert len(extra)>=37740
native=sorted(lines("campaign-native.txt"),key=lambda l:l.startswith("vision"));pc=lines('campaign-pc.txt')
assert len(native)==len(pc)==41
for a,b in zip(native,pc):
    x,y=fields(a),fields(b)
    assert a.split()[:2]==b.split()[:2], (a,b)
    if a.startswith('vision'):
        assert x['failure']=='0' and all(x[k]==y[k] for k in ['op','slot','minerals','bits']),(a,b)
    else:
        assert all(x[k]==y[k] for k in ('passenger','variant','n','enter','secondary')), (a,b)
        assert a.split()[2]==b.split()[2]
        if a.startswith('run 86 '):
            assert x['post']=='112' and x['state']=='0' and x['dest']==x['ship']=='1050,870' and 'exit=[(112, 1050, 870)]' in b,(a,b)
score=lines('scores-java.txt')
ref=lines('scores-pixels-pc.txt')
assert len(score)==6
for j,l in enumerate(score):
    assert l[8:]==ref[j][3:]
audio=lines('feedback-native.txt')
h=[fields(l) for l in audio if l.startswith('dot ')]
assert len(h)==41 and len({d['pixel'] for d in h})==2
for i,f in enumerate(h):
    assert (f['pixel']==f['own'])==(not i&2) and int(f['regular'])==(i<40)
for m in (0,1):
    v=[fields(l) for l in audio if l.startswith('blink mode='+str(m))]
    assert len(v)==10
    assert all(d['pixel']==(str(m+16) if i&2 else d['own']) for i,d in enumerate(v))
assert 'hidden after 25 redraws remaining=20' in audio
for start,sound in [('actor=2 target=8 order=8 ',139),('actor=5 target=8 order=8 ',139),
    ('actor=0 target=176 order=8 ',139),('actor=1 target=2 order=115 energy=0 ',157),
    ('actor=63 target=0 order=184 energy=0 ',3),('actor=9 target=106 order=141 energy=0 ',2)]:
    assert int(fields(next(l for l in audio if l.startswith(start)))['sound'])==sound
print(json.dumps(dict(status='passed',cursor=len(cases),extended=len(extra),script=len(pc),
                      scores=len(score),normalAndSweepFrames=len(h)+20,directAudioChecks=6),indent=2))
