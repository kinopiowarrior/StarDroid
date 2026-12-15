import os,subprocess,sys,json,collections,gzip,csv,concurrent.futures
from pathlib import Path

from compare_live import read,compare
base=Path(__file__).resolve().parent/'pc'
exe,data,d=[Path(k).resolve() for k in sys.argv[1:]]
d.mkdir(exist_ok=True)

cases=json.loads((base/'references.json').read_bytes())
def table(path):
 with gzip.open(path,'rt')as f:
  rd=csv.reader(f);next(rd)
  return {int(r[0]):list(map(int,r)) for r in rd}
def test(item):
 tag=str(item['code']);c=int(tag.rstrip('bc'))
 file=d/(tag+'.sd')
 pc=table(base/(tag+'-pc.csv.gz'))
 if not file.exists():
  e={**os.environ,'SD_TRACE_SEED':str(item['seed']),'SD_TRACE_TYPES':str(d/(tag+'.types'))}
  with file.open('w') as log:subprocess.run([exe,data,data/('StarCraft.mpq' if c<300 else 'BroodWar.mpq'),str(c),'-1','0','0',str(item['pc_end'])],env=e,stdout=log,check=True)
 sd=read(file);r=compare(d,tag,pc,sd)
 r['source_pairs']=item['pairs']
 print(tag,len(sd),*(key+':'+str(item.get(key,['n/a'])[0])+'->'+str(r[key][0])+'('+str(r[key][1])+')' for key in ('unit_totals','stocks','stage','composition','thread_head')),flush=True)
 return r
with concurrent.futures.ThreadPoolExecutor(max_workers=4)as pool:
 rows=list(pool.map(test,cases))
(d/'summary.json').write_text(json.dumps(rows,indent=2)+'\n')
