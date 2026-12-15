from live import *
for l in sys.stdin:
    if not l.startswith('p '):continue
    z=list(map(int,l.split()[1:]))
    vals=[]
    for flag in (0,1):
        for seed in (0,0x739ad25b):
            vals.extend(live(z,profiles,flag,seed))
    print(*z,*vals)
