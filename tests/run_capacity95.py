#!/usr/bin/env python3
"""Verify bounded native capacity against independent source92 save/replay fixtures."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,re,shutil,subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--baseline-source',type=Path,required=True)
p.add_argument('--baseline-engine',type=Path,required=True)
p.add_argument('--engine-dir',type=Path,default=root/'native-engine')
p.add_argument('--report',type=Path,default=root/'validation/capacity95.json')
a=p.parse_args();data=a.data.resolve();baseline=a.baseline_source.resolve();oldengine=a.baseline_engine.resolve();engine=a.engine_dir.resolve()
out=root/'build-native/capacity95-validation';out.mkdir(parents=True,exist_ok=True)
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def sources():
 paths=[Path(__file__).resolve(),root/'tests/native_capacity95.cpp',root/'tests/native_ums_triggers89.cpp',root/'patches/native-capacity93.patch']
 for project,stage in [(root,engine),(baseline,oldengine)]:
  paths+=list((project/'native').glob('*.h'))+list((project/'native').glob('*.cpp'))+list((project/'native/generated').glob('*.cpp'))
  paths+=list(stage.glob('*.h'))+list((stage/'web').glob('*.h'))+list((stage/'web').glob('*.cpp'))+list((stage/'ui').glob('*.h'))
 return {str(f):sha(f) for f in sorted(set(paths))}
before=sources();archives={str(data/f):sha(data/f) for f in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']}
mapfile=root/'app/src/main/assets/native/weave.scx';assert sha(mapfile)==sha(baseline/'app/src/main/assets/native/weave.scx'),'Baseline fixture map changed'
commands=[]
def run(command):commands.append([str(x) for x in command]);subprocess.run(command,cwd=root,check=True)
def prepare(name,project,stage):
 host=out/name;(host/'native/generated').mkdir(parents=True,exist_ok=True);(host/'tests').mkdir(exist_ok=True)
 for f in (project/'native').iterdir():
  if f.is_file():shutil.copy2(f,host/'native'/f.name)
 for file in ['wasm_main.cpp','wasm_backend.cpp']:
  text=(stage/'web'/file).read_text();text=re.sub(r'__attribute__\(\(import_module\("env"\), import_name\("[^"]+"\)\)\)','',text).replace('__attribute__((export_name(#name))) ','').replace('fprintf(stderr, "openbw fatal: %s\\n", str.c_str()); abort();','throw std::runtime_error(str.c_str());')
  (host/'native/generated'/file).write_text(text)
 for directory in ['vendor','app']:
  if not(host/directory).exists():(host/directory).symlink_to(project/directory,target_is_directory=True)
 shutil.copy2(root/'tests/native_capacity95.cpp',host/'tests/native_capacity95.cpp')
 shutil.copy2(project/'tests/native_ums_triggers89.cpp',host/'tests/native_ums_triggers89.cpp')
 return host
current=prepare('candidate',root,engine);old=prepare('source92',baseline,oldengine)
run(['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')])
results=[]
for name,host,stage,extra in [('source92',old,oldengine,['-DCAPACITY93_BASELINE']),('candidate',current,engine,[])]:
 binary=host/'capacity-test93'
 run([os.environ.get('CXX','g++'),'-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*extra,*['-I'+str(x) for x in [stage,stage/'ui',stage/'web']],str(host/'tests/native_capacity95.cpp'),str(host/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(binary)])
 command=[str(binary),str(data),str(out/'source92.sav')];commands.append(command)
 process=subprocess.run(command,cwd=root,text=True,capture_output=True,timeout=240)
 print(process.stdout+process.stderr,end='',flush=True);results.append({'name':name,'exitCode':process.returncode,'stdout':process.stdout,'stderr':process.stderr,'binarySha256':sha(binary)})
 if process.returncode:break
after=sources();passed=before==after and len(results)==2 and all(x['exitCode']==0 for x in results)
report={'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':passed,'sourceUnchangedDuringRun':before==after,'scope':'Bounded1700/3400 allocation and stable pool indices; independent original-source92 schema5 generation67/cargo/cache migration; independent classic120-frame replay parity; native extended selection/orders/cargo, state copy, current-schema AI save/hash, guest multiplayer fog reset, rendering, extended replay admission, opaque CHK trailer versus truncated gameplay rejection and explicit EUD detection. Real Lurker/Maze progression is recorded separately.','commands':commands,'sourcesBefore':before,'sourcesAfter':after,'callerArchiveSha256':archives,'mapSha256':sha(mapfile),'results':results,'fixtures':{str(f.name):sha(f) for f in out.glob('source92.sav*')}}
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if not passed:raise SystemExit(1)
