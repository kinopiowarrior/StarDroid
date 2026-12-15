"""Generate attacks near a lifetime boundary and overlapping status effects."""
import json,sys,random
from pathlib import Path
gen=random.Random(116125010)
items=[]
any_ground=[0,2,3,5,7,32,34,37,38,39,41,46,64,65,66,67,68,83,103]
organic=[0,1,7,32,34,37,38,39,41,46,61,65,67]
air=[8,9,11,12,42,43,44,45,47,60,69,70,71,72]
for mode in range(18):
    eligible={0:[40],1:[0,2,37,38,41,65,66],2:[0,32],3:[0,32],7:[2,3,5,7,64,66,83],
              8:organic,10:air,17:organic}.get(mode,any_ground)
    for a in eligible:
        for j in range(12 if mode<2 else 4):
            name=['expire','illusion','stim','slow_stim','ensnare','plague','stasis','lockdown',
                  'maelstrom','matrix','spores','blind','parasite','slow_plague','frozen_plague',
                  'frozen_matrix','plague_matrix','irradiate'][mode]
            b=gen.choice([0,8,38,66,70] if a in air else [0,2,3,5,12,25,30,38,66,70])
            n=gen.randrange(1,45)if mode<2 else [1,2,5,11][j]
            sx,sy=gen.choice([(1008,1712),(520,940),(1256,1696)])
            dx,dy=sx+gen.randrange(76,274),sy+gen.choice([-24,0,16])
            values=2,1100+mode,128,n,a,b,sx,sy,dx,dy,gen.randrange(1,1<<29),gen.randrange(1,11)
            items.append(dict(suite=name,case=' '.join(map(str,values))))
Path(sys.argv[1]).write_text(json.dumps(dict(cases=items),separators=(',',':'))+'\n')
print(len(items))
