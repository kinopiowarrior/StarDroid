import random,sys,json
from pathlib import Path
r=random.Random(1272); cases=[]
def add(suite,c,k,t,n,a,b,x=950,y=944,dx=64,dy=0):
 v=c,k,t,n,a,b,x,y,x+dx,y+dy,r.randrange(1,1<<29),1
 cases.append(dict(suite=suite,case=' '.join(map(str,v))))
for t in [7,37,38,0,2,65,66,41,9,64,12,108]:
 for k in (74,78,85):add('expire',2,k,90,12,t,9 if k!=85 else 0)
for t in [7,37,0,32,1]:
 for k in (76,77):add('heal',2,k,120,1,t,5,dx=32)
 for k in (87,88,89):add('rescue',3,k,270,8,t,20,dx=48)
for t in [37,38,39,41,46,50,103]:
 for k in (79,80):add('consume',3,k,100,18,t,7)
for t in [61,67]:
 for k in (81,82):
  for dx in (48,86,172,228):add('meld',3,k,378,1,t,5,dx=dx)
for t in [7,37,38,39,41,0,2,5,65,66]:
 for k in (83,84):add('spawn',3,k,148,12,t,7)
for t in [61,63,64,65,66,67,68,69,70,71,72,83]:
 for e in (4,100):add('recharge',2,86,230,2,t,e,dx=143)
for t in [72,83]:
 for k in range(90,95):
  for b in (0,1):add('hangar',2,k,175,2,t,b,dx=140)
for t in [7,37,38,39,41,0,2,3,5,12,65,66,8]:
 for k in (30,31):add('mend',3,k,210,2,7,t,dx=184)
for t in [0,37,7,41,65,66,67,64]:
 for k in (32,33):
  for b in (11,42,69,125):add('load',4,k,204,3,t,b,dx=185)
for t in [0,1,9,34,37,39,41,46,64,65,66,67,71]:
 for k in (21,22,23):add('air',4,k,260,2,t,72,dx=210)
Path(sys.argv[1]).write_text(json.dumps({'cases':cases}))
print(len(cases))
