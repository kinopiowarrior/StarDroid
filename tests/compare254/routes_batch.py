from pathlib import Path
import sys,os,concurrent.futures,subprocess,csv,gzip
src,data,probes,folder=[Path(x).resolve() for x in sys.argv[1:5]]
def one(f):
 name=f.name.split('.')[0]
 out=folder/(name+'.pc.csv')
 count=int((folder/(name+'.summary')).read_text().split()[3])
 if not count:return True
 if not out.exists() or len(out.read_text().splitlines())!=count+1:
  result=subprocess.run([sys.executable,Path(__file__).with_name('pc_routes.py'),src,data/'StarCraft.exe',probes,folder,folder/name],capture_output=True,text=True)
  if result.returncode:
   print('FAIL',name,result.stderr[-450:],flush=True);return False
 rows=list(csv.DictReader(out.open()))
 assert len(rows)==count
 diffs=[r for r in rows if any(r['native_'+a]!=r['pc_'+a] for a in ('stage','goal','rng'))]
 print(name,count,'differences',len(diffs),flush=True);return True
with concurrent.futures.ThreadPoolExecutor(max_workers=int(os.environ.get('JOBS',3))) as pool:
 results=list(pool.map(one,sorted(folder.glob('*.routes.gz'))))
print(sum(results),'of',len(results))
