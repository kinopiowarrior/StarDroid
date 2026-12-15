#!/usr/bin/env python3
"""Run native names/research regressions and actual Java HUD-name methods."""
from pathlib import Path
import argparse,hashlib,json,os,re,shutil,subprocess,tempfile
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('--engine-dir',type=Path,default=root/'native-engine');p.add_argument('--java-home',type=Path,required=True);p.add_argument('--skip-build',action='store_true');a=p.parse_args()
stage=a.engine_dir.resolve();out=root/'build-native/ums-units92';out.mkdir(parents=True,exist_ok=True)
src=root/'app/src/main/java/org/openbw/androidtest'
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
inputs=[root/'tests/native_ums_units92.cpp',root/'tests/native_ums_triggers89.cpp',root/'tests/native_ums_mapdata89.cpp',root/'tests/native_upgrades.cpp',root/'tests/UmsUnitNames92Test.java',root/'tests/UmsText90Test.java',root/'tests/run_ums_text90.py',Path(__file__),root/'patches/native-ums-units92.patch',root/'native/runtime.cpp',root/'native/save_state.h',root/'native/generated/wasm_main.cpp',root/'native/generated/wasm_backend.cpp',stage/'web/sandbox.h',stage/'bwgame.h',src/'NativeHud.java',src/'NativeArt.java',src/'NativeScenarioText.java',src/'NativeMapInfo.java',src/'NativeCampaign.java',src/'GameLanguage.java']
def hashes():return {os.path.relpath(f,root):digest(f) for f in inputs}
before=hashes();results=[]
def run(name,cmd,timeout=240):
 r=subprocess.run(list(map(str,cmd)),cwd=root,capture_output=True,text=True,timeout=timeout);print(r.stdout+r.stderr,end='',flush=True)
 results.append({'name':name,'returncode':r.returncode,'output':r.stdout+r.stderr});return r
binary=out/'native-ums-units92';old=out/'native-upgrades92';smacker=out/'smacker.o'
if not a.skip_build:
 subprocess.run(['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],check=True)
 flags=['g++','-std=c++17','-O0','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(x) for x in [stage,stage/'ui',stage/'web']]]
 for test,dest in [('native_ums_units92.cpp',binary),('native_upgrades.cpp',old)]:
  subprocess.run(flags+[str(root/'tests'/test),str(root/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(dest)],check=True)
files={p.name.casefold():p.resolve() for p in a.data.iterdir() if p.is_file()}
with tempfile.TemporaryDirectory(prefix='data-',dir=out) as tmp:
 for name in ['StarDat.mpq','BrooDat.mpq','Patch_rt.mpq','STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq']:
  (Path(tmp)/name).symlink_to(files[name.casefold()])
 for path in [binary,old]:path.chmod(path.stat().st_mode|0o111)
 run('all228-names-live-research',[binary,tmp])
 run('existing-upgrade-matrix',[old,tmp,root/'app/src/main/assets/native/weave.scx','matrix','1','0','0'])
 run('hero-upgrade-matrix',[old,tmp,root/'app/src/main/assets/native/weave.scx','matrix','1','0','1'])

# Reuse the older shim generator without running its entry-point commands or
# overwriting historical reports. Its method extractor copies production code.
generator=(root/'tests/run_ums_text90.py').read_text();start=generator.index('def method(');end=generator.index('files=[src/')
scope={'root':root,'src':src,'out':out,'re':re};exec(generator[start:end],scope)
java=a.java_home/'bin/java';javac=a.java_home/'bin/javac';jar=root/'build-native/json-20240303.jar'
javafiles=[src/(n+'.java') for n in ['NativeMapInfo','NativeScenarioText','NativeCampaign','GameLanguage']]+[out/'Text90Harness.java',root/'tests/UmsText90Test.java',root/'tests/UmsUnitNames92Test.java']
subprocess.run([str(javac),'-encoding','UTF-8','--release','8','-cp',str(jar),'-d',str(out),*map(str,javafiles)],check=True)
cp=str(out)+os.pathsep+str(jar)
run('all228-java-hud-names',[java,'-cp',cp,'org.openbw.androidtest.UmsUnitNames92Test'])
run('retained-text90-regression',[java,'-cp',cp,'org.openbw.androidtest.UmsText90Test'])
hud=(src/'NativeHud.java').read_text()
routes={
 'selected-title':'c, unitName(type, title[0]), nameX, 388' in hud,
 'cargo-tooltip':'NativeArt.clean(unitName(number(data, 1, -1), "Passenger"))' in hud,
 'command-tooltip':'fields[1] = commandUnitLabel(fields)' in hud,
}
after=hashes();passed=before==after and all(x['returncode']==0 for x in results) and all(routes.values())
report={'passed':passed,'buildSkipped':a.skip_build,'sourceUnchangedDuringRun':before==after,'scope':'Actual native loader, JNI index and selected command-card titles; live native research/cancel/save/completion; production Java HUD name methods with recording shim. Not physical Android or every unit instance selectable.','sources':before,'binaries':{p.name:digest(p) for p in [binary,old]},'hudCallRoutes':routes,'results':results}
(root/'validation/ums-units92.json').write_text(json.dumps(report,indent=2)+'\n')
if not passed:raise SystemExit(1)
