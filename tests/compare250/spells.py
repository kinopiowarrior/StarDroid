"""Cast from an ordinary, initially enabled formation. Track bodies and attached actors through recovery."""
from pathlib import Path
import json,sys,random
items=[]
rng=random.Random(2501206)
for k,a in [(115,1),(347,71)]:
    for b in (3,5,17,23,25,30,2,7,66,83):
        for n in (1,2):
            x,y=1008,1712
            args=[n+1,k,1176,n,a,b,x,y,x+rng.randint(138,244),y+16,rng.randint(1,1<<29),1]
            items.append(dict(suite='lockdown_cast' if k==115 else 'stasis_cast',case=' '.join(map(str,args))))
Path(sys.argv[1]).write_text(json.dumps({'cases':items},separators=(',',':'))+'\n')
