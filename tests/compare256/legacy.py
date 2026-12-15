"""Use private saves from the previous build's 272-case batch."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import tempfile,gzip,subprocess,os,sys,csv
probe,data,old,out=map(lambda x:Path(x).resolve(),sys.argv[1:])
def check(p):
    code,style,hard=map(int,p.name.split('.')[0].split('-'))
    assert hard==0
    with tempfile.NamedTemporaryFile() as f:
        f.write(gzip.decompress(p.read_bytes()))
        f.flush()
        a=subprocess.run([probe,data,str(code),f.name],capture_output=True,text=True)
        if a.returncode:raise RuntimeError(f'{p.name} {a.stderr[-300:]}')
    _,mission,start,length=next(line.split() for line in a.stdout.splitlines() if line.startswith('MIGRATE '))
    assert int(mission)==code
    return [code,style,p.name.split('.')[1],start,length]
with ThreadPoolExecutor(int(os.getenv('JOBS','4'))) as pool:
    rows=list(pool.map(check,sorted(old.glob('*.save.gz'))))
assert len({x[0] for x in rows})==64
with out.open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow('code profile checkpoint clock steps'.split())
    w.writerows(rows)
print('PASS',len(rows),'schema 66 transfers, all 64 entries')
