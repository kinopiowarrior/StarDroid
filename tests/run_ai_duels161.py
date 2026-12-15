#!/usr/bin/env python3
"""Source-bound natural two-bot survey; time limits are observations, not losses."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse, hashlib, json, os, shlex, shutil, subprocess, time, zipfile

ROOT=Path(__file__).resolve().parents[1]
BASELINE_SHA='f73caaffb94970bb30df3eff83907e95767b432407c60c9c9846dceff885ccc0'
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def write(path,data):
 path=Path(path);path.parent.mkdir(parents=True,exist_ok=True);temp=path.with_suffix('.tmp');temp.write_text(json.dumps(data,indent=2)+'\n');temp.replace(path)
def verify(values):
 for name,digest in values.items():
  if sha(name)!=digest:raise RuntimeError('Changed bound input: '+name)
def run(label,cmd,out,cwd=ROOT,timeout=1800):
 path=out/(label+'.log');start=time.monotonic();cmd=list(map(str,cmd))
 with path.open('w') as f:r=subprocess.run(cmd,cwd=cwd,stdout=f,stderr=subprocess.STDOUT,timeout=timeout)
 text=path.read_text(errors='replace');row=dict(label=label,command=cmd,exitCode=r.returncode,seconds=round(time.monotonic()-start,3),log=str(path),logSha256=sha(path))
 print(label,r.returncode,flush=True)
 return text,row
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--data',type=Path,required=True);ap.add_argument('--baseline-archive',type=Path,required=True)
 ap.add_argument('--baseline',action='store_true');ap.add_argument('--skip-build',action='store_true');ap.add_argument('--compile-only',action='store_true');ap.add_argument('--frames',type=int,default=120000)
 ap.add_argument('--output',type=Path,default=ROOT/'build-native/ai161');ap.add_argument('--label',default='survey');ap.add_argument('--jobs',type=int,default=3)
 ap.add_argument('--quick',action='store_true');a=ap.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 data=a.data.resolve();archive=a.baseline_archive.resolve();assert sha(archive)==BASELINE_SHA
 inputs={str(p):sha(p)for p in [archive,*[data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]}
 sources={str(ROOT/n):sha(ROOT/n)for n in ('tests/run_ai_duels161.py','tests/native_ai_duels161.cpp','tests/create_ai_duels161.py','tests/create_ums_fixtures89.py','scripts/rebuild_mission_mpq.py')}
 _,step=run('generate',['python3',ROOT/'tests/create_ai_duels161.py','--output-dir',out/'maps'],out);assert not step['exitCode']
 inputs.update({str(p):sha(p)for p in(out/'maps').glob('*')if p.is_file()});steps=[step]
 tree=ROOT
 if a.baseline:
  tree=out/'baseline160'
  if not a.skip_build:
   with zipfile.ZipFile(archive)as z:
    for n in z.namelist():
     rel=Path(*Path(n).parts[1:]);assert '..'not in rel.parts
     if n.endswith('/')or not rel.parts:continue
     if len(rel.parts)==1 or rel.parts[0]in('native','vendor','third_party','scripts','patches')or str(rel)=='tests/native_ums_integration89.cpp':
      p=tree/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(z.read(n))
   _,step=run('baseline-prepare',['python3',tree/'scripts/prepare_native.py'],out,cwd=tree);steps.append(step);assert not step['exitCode']
   (tree/'tests/native_ai_duels161.cpp').write_bytes((ROOT/'tests/native_ai_duels161.cpp').read_bytes())
 cxx=os.environ.get('CXX',str(ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++'))
 flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*(['-DAI161_BASELINE']if a.baseline else[]),*['-I'+str(tree/'native-engine'/x)for x in('','ui','web')]]
 exe=out/('duels161-'+a.label);receipt_path=out/(a.label+'-compiled161.json')
 if not a.skip_build:
  units=[tree/'tests/native_ai_duels161.cpp',tree/'native/generated/wasm_backend.cpp'];deps,step=run(a.label+'-deps',[cxx,*flags,'-MM',*units],out);steps.append(step);assert not step['exitCode']
  bound={}
  for line in deps.replace('\\\n',' ').splitlines():
   for token in shlex.split(line.partition(':')[2]):
    p=Path(token);p=p if p.is_absolute()else ROOT/p;bound[str(p.resolve())]=sha(p)
  for p in(tree/'vendor/libsmacker').glob('*'):
   if p.suffix in('.c','.h'):bound[str(p.resolve())]=sha(p)
  translated=[]
  for index,unit in enumerate(units):
   pp=out/(a.label+str(index)+'.ii');_,step=run(a.label+'-preprocess'+str(index),[cxx,*flags,'-E',unit,'-o',pp],out);steps.append(step);assert not step['exitCode'];translated.append(pp)
  obj=out/(a.label+'-smacker.o');_,step=run(a.label+'-smacker',['gcc','-O2','-c',tree/'vendor/libsmacker/smacker.c','-o',obj],out);steps.append(step);assert not step['exitCode']
  _,step=run(a.label+'-compile',['flock','/tmp/stardroid-compile161.lock',cxx,'-std=c++17','-O1','-g0','-pthread',*translated,obj,'-o',exe],out);steps.append(step)
  if step['exitCode']:raise RuntimeError((out/(a.label+'-compile.log')).read_text()[-6000:])
  verify(bound);verify(sources)
  receipt=dict(sourceRoot=str(tree),baseline=a.baseline,baselineArchiveSha256=sha(archive),dependenciesSha256=bound,sourceSha256=sources,preprocessedSha256={str(p):sha(p)for p in translated},executableSha256=sha(exe),compiler=subprocess.check_output([cxx,'--version'],text=True).splitlines()[0],flags=flags)
  write(receipt_path,receipt)
 else:
  receipt=json.loads(receipt_path.read_text());assert receipt['sourceSha256']==sources and receipt['executableSha256']==sha(exe);verify(receipt['dependenciesSha256']);verify(receipt['preprocessedSha256'])
 if a.compile_only:return
 jobs=[]
 layouts=['diagonal']if a.quick else['diagonal','across','near']
 for layout in layouts:
  for expansion in (0,1):
   for first in range(3):
    for second in range(3):jobs.append((layout,first,second,expansion,3))
 if not a.quick:
  for expansion in(0,1):
   for race in range(3):jobs.append(('diagonal',race,race,expansion,2))
 def play(job):
  layout,first,second,expansion,difficulty=job;label=f'{a.label}-{layout}-{first}-{second}-{expansion}-{difficulty}';mapfile=out/'maps'/('duel161-'+layout+'.scx');snapshot=out/(label+'.sav')
  text,step=run(label,[exe,data,mapfile,first,second,expansion,difficulty,a.frames,snapshot],out)
  rows=[json.loads(line[7:])for line in text.splitlines()if line.startswith('RESULT ')]
  if step['exitCode']or len(rows)!=1:return dict(job=job,passed=False,step=step,error=text[-5000:])
  row=rows[0];row.update(layout=layout,snapshotSha256=sha(snapshot),snapshot=str(snapshot),log=step['log']);return dict(job=job,passed=True,step=step,result=row)
 with ThreadPoolExecutor(max_workers=max(1,min(3,a.jobs)))as pool:results=list(pool.map(play,jobs))
 verify(sources);verify(receipt['dependenciesSha256']);verify(inputs)
 report=dict(build=161,passed=all(r['passed']for r in results),scope='Natural two-computer matches; normal costs/health/orders and finite1500/5000resources; authored connected flat-terrain layouts only. Time caps and idle metrics are diagnostic observations, not automatic defects or losses.',baseline=a.baseline,label=a.label,inputsSha256=inputs,sourceSha256=sources,compiled=receipt,steps=steps,results=results,physicalAndroidTested=False)
 write(out/(a.label+'-survey161.json'),report)
 print(json.dumps(dict(passed=report['passed'],games=len(results),completed=sum(r.get('result',{}).get('completedNaturally',False)for r in results),frames=sum(r.get('result',{}).get('frames',0)for r in results))))
 if not report['passed']:raise SystemExit(1)
if __name__=='__main__':main()
