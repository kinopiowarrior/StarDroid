"""Measure only Lurkers already underground when a campaign entry starts."""
import concurrent.futures, csv, json, os, subprocess, sys
from pathlib import Path
root = Path(__file__).resolve().parents[2]
runner, data, captures, out = [Path(s).resolve() for s in sys.argv[1:]]
captures.mkdir(exist_ok=True, parents=True)
interval = [0, 23, 72, 185, 375]
def run(m):
    code = m['code']
    log = captures/(str(code)+'.scan')
    if not log.exists():
        with log.open('wb') as stream:
            subprocess.run([runner, data, str(code),'375'],stdout=stream,check=True,cwd=root)
    units = [row.split() for row in log.read_text().splitlines() if row.startswith('U ')]
    if not units:
        raise ValueError(f'empty trace for entry {code}')
    ids = {r[4] for r in units if r[1]=='0' and int(r[2]) != m['player'] and r[3]=='103' and r[16]=='1'}
    def count(f):
        return sum(r[4] in ids and int(r[1])==f and r[16]=='1' for r in units)
    return [code,m['title'],*(count(i) for i in interval)]
with concurrent.futures.ThreadPoolExecutor(max_workers=int(os.environ.get('JOBS',3))) as pool:
    rows = list(pool.map(run,json.loads((root/'missions.json').read_text())))
with out.open('w', newline='') as f:
    w = csv.writer(f)
    w.writerow(['code','title',*('buried_'+str(i) for i in interval)])
    w.writerows(rows)
print(len(rows),'entries,',sum(r[2]>0 for r in rows),'with buried Lurkers')
print('counts',*(sum(r[j+2] for r in rows) for j in range(len(interval))))
