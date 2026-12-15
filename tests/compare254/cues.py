"""Read specific visible changes straight from the seeded opening traces."""
import sys, json
from pathlib import Path
folder=Path(sys.argv[1])
def values(code, owner, unit, end):
    prefix=f'{owner},{unit},'
    for line in (folder/(str(code)+'.types')).open():
        if not line[:1].isdigit():
            continue
        f,*cells=line.split()
        if int(f)>end:
            break
        yield int(f),next((int(x.rsplit(',',1)[1]) for x in cells if x.startswith(prefix)),0)
def changes(*args):
    prev=None
    for frame,val in values(*args):
        if prev is not None and val!=prev:
            yield [frame,val-prev]
        prev=val
def at(code,owner,unit,value,end):
    return next((f for f,v in values(code,owner,unit,end) if v==value),None)
tanks=list(changes(8,4,30,375))
assert tanks==[[277,-4]],tanks
ammo=sorted([f,t,n]for t in (73,85) for f,n in changes(510,1,t,625))
assert ammo==[[18,73,1],[19,85,1],[21,73,1],[126,85,1],[233,85,1],[320,73,1],[323,73,1],
              [340,85,1],[447,85,1],[622,73,1],[625,73,1]],ammo
handover=at(505,3,131,2,750)
loss=at(501,1,143,13,500)
assert handover is not None and loss is not None
first=[]
for line in (folder/'401.sd').open():
    if not line[:1].isdigit():
        continue
    x=line.split()
    if not first or first[-1][1]!=int(x[7]):
        first.append([int(x[0]),int(x[7])])
assert first[1]==[1883,127] and first[2][1]==0
report={'trueColorsTransfer':handover,'vileDisruptionFirstLoss':loss,'firstStrikeStage':first,
        'trumpCardDeployedChange':tanks,'omegaAmmo':ammo}
print(json.dumps(report,indent=2))
