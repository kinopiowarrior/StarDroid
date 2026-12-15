import sys,collections
from pathlib import Path
pc={tuple(l.split()[:4]):int(l.split()[4]) for l in Path(sys.argv[1]).read_text().splitlines()}
host={tuple(l.split()[1:5]):tuple(map(int,l.split()[5:])) for l in Path(sys.argv[2]).read_text().splitlines() if l.startswith('late ')}
assert len(pc)==145 and host.keys()==pc.keys(),(len(pc),len(host),list(pc.keys()-host.keys())[:3])
errors=collections.Counter()
diff=[]
for k,v in pc.items():
    e,s=host[k]
    if v!=e or (v!=-1 and s!={45:1,46:1,63:3,67:3}.get(int(k[1]),2)):
        errors[(k[0],e,v,s)]+=1;diff.append((k,v,e,s))
print(len(pc),'late orders',sum(errors.values()),'different',sum(v>0 for v in pc.values()),'rejections')
if errors:
    print(errors.most_common(18));print(diff[:3]);raise SystemExit(1)
