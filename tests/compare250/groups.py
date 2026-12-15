"""Compare multi-target spell sequences beyond the opening impact."""
from pathlib import Path
import random,sys,json
rng=random.Random(2503002)
out=[]
# Routes include short and out-of-range casts. Use one through five defenders.
actors=[0,1,2,3,5,7,8,9,11,12,30,32,34,37,38,39,41,42,43,44,45,46,47,50,58,60,61,62,63,64,65,66,67,68,69,71,72,83,84,103]
organic=[0,1,7,32,34,37,38,39,41,42,43,44,45,46,47,50,61,65,67,103]
for label,k,a,options,time in [
    ('storm',342,67,actors,328),('plague_cast',344,46,actors,724),('emp',322,9,actors,328),
    ('web',381,60,actors[:17]+actors[23:],476),('maelstrom_cast',386,63,organic,360),
    ('irradiate_cast',143,9,actors,480),('hallucination',148,67,actors,480),
    ('mind_control',182,63,actors,405),('broodling_cast',121,45,[0,1,3,5,7,30,32,34,37,38,39,41,46,50,61,65,66,67,103],405)]:
    for t in options:
        for j in range(3):
            n=[2,3,5][j]
            x,y=[(944,944),(1216,1696),(480,928)][j]
            d=rng.randint(90,249) if j!=2 else rng.randint(358,545)
            v=n+1,k,time,n,a,t,x,y,x+(-d if j==1 else d),y+rng.randint(-52,52),rng.randint(1,1<<29),rng.randint(1,10)
            out.append(dict(suite=label,case=' '.join(map(str,v))))
Path(sys.argv[1]).write_text(json.dumps(dict(cases=out),separators=(',',':'))+'\n')
print(len(out))
