"""Compare the current host's allocations and PC applies, rejecting partial data."""
from pathlib import Path
import hashlib,sys,json
pc,native,out=map(Path,sys.argv[1:4])
def rows(p):
    result={}
    for line in p.read_text().splitlines():
        if not line or not line[0].isdigit():continue
        unit,mode,*values=map(int,line.split())
        if len(values)!=27 or (unit,mode) in result:raise ValueError(line)
        result[unit,mode]=values
    return result
a,b=rows(pc),rows(native)
assert len(a)==460 and len(b)==len(a) and a.keys()==b.keys()
assert all((key[0],mode) in a for key in a for mode in range(4))
for key,values in a.items():
    if values!=b[key]:raise SystemExit(f'Slot mismatch {key} {values} {b[key]}')
def digest(m):
    return hashlib.sha256(''.join(' '.join(map(str,(*k,*m[k])))+'\n' for k in sorted(m)).encode()).hexdigest()
out.write_text(json.dumps(dict(types=sorted({k[0] for k in a}),cases=len(a),checks=len(a)*27,differences=0,
    fields='speed nextSpeed vx vy direction desired heading nextHeading flags destX destY wayX wayY faceX faceY splashIndex airStrength groundStrength flightFlags flightDirection gridX gridY activeFlags activeDirection activeX activeY rng'.split(),
    modes=['unused','previous motion','same destination','low flight flags only'],native=digest(b),pc=digest(a)),
    indent=2)+'\n')
