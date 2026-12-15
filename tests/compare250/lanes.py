"""Cross-map movement, mid-route reversals and targets beyond the visible area."""
from pathlib import Path
import json,random,sys
rng=random.Random(0x250FACE)
walk=[0,2,3,5,7,32,37,38,39,41,50,64,65,66,83,103]
# Fighting Spirit 1.4. Use the imported competitive map with original actors
# cleared, all other tests in these release measurements start on Weave.
lanes=[(488,480),(992,1056),(1552,1808),(2320,2032),(3136,3024),
       (3536,3696),(3520,480),(411,3592),(2336,3200),(944,2832)]
tests=[]
for j in range(432):
    a,b=rng.choice(walk),rng.choice(walk)
    start,dest=rng.sample(lanes,2)
    n=(1,1,1,2,2,3)[j%6]
    k=(0,1,2,3,4,506,514,652,900,905,909,915)[(j//6)%12]
    if k>=500:b=228
    def jitter(pair):return [i+rng.randrange(-64,64)for i in pair]
    v=[n*(2 if k==4 else 1),k,504,n,a,b,*jitter(start),*jitter(dest),rng.randrange(1,1<<29),rng.randint(1,10)]
    tests.append(dict(suite='spirit',case=' '.join(map(str,v))))
Path(sys.argv[1]).write_text(json.dumps({'cases':tests},separators=(',',':'))+'\n')
