"""Deterministic follow-up cases. The replay set has separate, unmodified inputs."""
import json,random,sys
from pathlib import Path
rng=random.Random(0x1161250)
cases=[]
def add(suite,count,kind,ticks,n,a,b,origin,goal,timer=None):
    if timer is None:timer=rng.randrange(1,11)
    values=count,kind,ticks,n,a,b,*origin,*goal,rng.randrange(1,1<<30),timer
    cases.append(dict(suite=suite,case=' '.join(map(str,values))))
# Vary the position of the blocker relative to the path including reverse
# approaches, headings just off the axes, two owners, and paired walkers.
walkers=[0,1,2,3,5,7,32,34,37,38,39,41,46,50,61,63,64,65,66,67,68,83,103]
ranged=[0,1,2,3,5,8,12,17,25,30,32,37,38,39,43,44,47,61,65,66,68,70,71,103,100]
for j in range(1920):
    n=1+j%2
    a=[25,30,5,17,3,0,38,65][(j//2)%8]
    b=rng.choice(walkers)
    kind=rng.choice([1060,1061,1062,1063,1064,1065,1066,1067,1068,1069])
    x,y=rng.choice([(1008,1712),(520,940),(900,940),(1040,176),(1240,1696)])
    dx=rng.choice([-1,1])*rng.randrange(65,355)
    add('approach',2*n,kind,175,n,a,b,(x,y),(x+dx,y+rng.randrange(-111,112)))
for j in range(1152):
    n=1 if j%3 else 2
    a=rng.choice(ranged);b=rng.choice(ranged)
    sx,sy=rng.choice([(800,1696),(516,944),(1032,1712),(1064,240),(960,1088)])
    add('duel',n*2,20+j%4,254,n,a,b,(sx,sy),(sx+rng.randrange(70,398),sy+rng.randrange(-104,121)))
for j in range(480):
    a=rng.choice(walkers)
    b=rng.choice([0,7,13,16,25,30,39,41,66,106,109,111,125,131,146,154,156,162,176,188])
    n=1+j%3
    add('occupied',n+1,1040+(j//3)%6,241,n,b,a,(1008,1712),(1008+rng.choice([-1,1])*rng.randrange(122,389),1712+rng.randrange(-105,64)))
for j in range(360):
    n=1+j%3;k=j//3%5
    sx,sy=rng.choice([(448,192),(472,860),(1168,1744),(1200,176),(1640,1600),(984,980),(1392,480)])
    x,y=rng.randrange(180,1850),rng.randrange(150,1810)
    add('transit',n*(1+(k==4)),k,441,n,rng.choice(walkers),rng.choice(walkers),(sx,sy),(x,y))
for j in range(210):
    n=[1,2,3,4,6,7,8][j%7]
    a=(7,41,64)[(j//7)%3]
    k=10+(j//21)%5
    x,y=rng.choice([(520,940),(960,1664),(1120,176)])
    add('income',n+2+(k==14),k,566,n,a,0,(x,y),(x+rng.randrange(160,353),y+rng.randrange(-53,51)))
assert len(set(q['case']for q in cases))==len(cases)
Path(sys.argv[1]).write_text(json.dumps({'cases':cases},separators=(',',':'))+'\n')
