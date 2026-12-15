#!/usr/bin/env python3
"""Check final terrain overlays, retained loader regressions and real map startup."""
from pathlib import Path
import argparse,hashlib,json,os,subprocess,tempfile
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('--engine-dir',type=Path,default=root/'native-engine');p.add_argument('--map',type=Path,action='append',default=[]);p.add_argument('--frames',type=int,default=1800);p.add_argument('--skip-build',action='store_true');a=p.parse_args()
stage=a.engine_dir.resolve();out=root/'build-native/ums-regions92';out.mkdir(parents=True,exist_ok=True)
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
inputs=[Path(__file__),*[root/'tests'/name for name in ['native_ums_regions92.cpp','native_ums_mapdata89.cpp','native_ums_integration89.cpp']],root/'patches/native-ums-regions92.patch',root/'native/runtime.cpp',root/'native/save_state.h',root/'native/generated/wasm_main.cpp',root/'native/generated/wasm_backend.cpp',stage/'bwgame.h',stage/'game_types.h',stage/'web/sandbox.h']
def hashes():return {os.path.relpath(f,root):digest(f) for f in inputs}
before=hashes();results=[]
names=['native-ums-regions92','native-mapdata-regions92','native-integration-regions92'];binaries=[out/name for name in names]
if not a.skip_build:
 smacker=out/'smacker.o';subprocess.run(['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],check=True)
 flags=['g++','-std=c++17','-O0','-g1','-pthread',*['-I'+str(x) for x in [stage,stage/'ui',stage/'web']]]
 for source,exe in zip(['native_ums_regions92.cpp','native_ums_mapdata89.cpp','native_ums_integration89.cpp'],binaries):
  extra=['-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',str(root/'native/generated/wasm_backend.cpp'),str(smacker)] if source.endswith('integration89.cpp') else []
  subprocess.run(flags+[str(root/'tests'/source),*extra,'-o',str(exe)],check=True)
files={p.name.casefold():p.resolve() for p in a.data.iterdir() if p.is_file()}
def run(name,args,env=None):
 r=subprocess.run(list(map(str,args)),cwd=root,capture_output=True,text=True,timeout=240,env=env);print(r.stdout+r.stderr,end='',flush=True);results.append({'name':name,'returncode':r.returncode,'output':r.stdout+r.stderr})
with tempfile.TemporaryDirectory(prefix='data-',dir=out) as tmp:
 for name in ['StarDat.mpq','BrooDat.mpq','Patch_rt.mpq','patch_rt.mpq']:(Path(tmp)/name).symlink_to(files[name.casefold()])
 maps=[m.resolve() for m in a.map]
 run('terrain-overlay-graph-parity',[binaries[0],tmp,*maps])
 run('retained-mapdata89',[binaries[1],tmp,root/'app/src/main/assets/native/weave.scx'])
 for m in maps:run('corpus-'+m.name,[binaries[2],tmp,'corpus',m,a.frames],dict(os.environ,UMS90_KEEP_HUMANS='1'))
after=hashes();passed=before==after and all(r['returncode']==0 for r in results)
report={'passed':passed,'buildSkipped':a.skip_build,'sourceUnchangedDuringRun':before==after,'sources':before,'binaries':{b.name:digest(b) for b in binaries},'maps':{m.name:digest(m) for m in a.map},'scope':'Exact graph equivalence to final merged MTXM bytes plus bounded real map simulation/save continuation; not a full gameplay completion or retail-engine comparison.','results':results}
(root/'validation/ums-regions92.json').write_text(json.dumps(report,indent=2)+'\n')
if not passed:raise SystemExit(1)
