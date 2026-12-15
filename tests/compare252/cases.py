"""Deterministic, ordinary orders. Seed only the two starting positions and records."""
import json,sys
from pathlib import Path
def groups():
    q=[]
    def add(name,actors,kind,ticks,n,a,b,sx,sy,dx,dy):
        seed=25201720+len(q)
        q.append(dict(suite=name,case=f'{actors} {kind} {ticks} {n} {a} {b} {sx} {sy} {dx} {dy} {seed} {1+seed%10}'))
    for u in (0,1,2,3,5,8,12,30,37,38,39,43,65,66,70):
        for gap in (67,128,180):
            for delay in range(4):
                for hp in (1,4):
                    add('duel',2,1500+delay,142,hp,u,u,1008,1712,1008+gap,1712)
    for i in range(5):
        for j in range(5):
            for timer in (0,1,9,12):
                for unit in (0,65):
                    for skew in (1,2,5):
                        add('spells',5,1510+10*i+j,96,skew,timer,unit,1040,1540,1240,1540)
    for mode in range(1570,1574):
        for attacker in (0,2,5,38,43,66):
            for target in (7,37,64):
                for gap in (1,4,7,11,14,18):
                    add('boarding',3,mode,148,gap,attacker,target,1008,1712,1160,1712)
    for unit in (7,41,64):
        for mode in (1580,1581):
            for minerals in (1,7,8,9,15,16,17):
                for workers in (2,4,6):
                    add('depletion',workers+2+mode-1580,mode,439,workers,unit,minerals,520,940,782,938)
    return q
if __name__=='__main__':
    cases=groups()
    print('Inputs',len(cases),sum(int(q['case'].split()[2]) for q in cases))
    Path(sys.argv[1]).write_text(json.dumps(dict(cases=cases),separators=(',',':'))+'\n')
