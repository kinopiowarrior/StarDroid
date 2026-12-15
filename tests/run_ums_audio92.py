#!/usr/bin/env python3
"""Validate native WAV/Ogg playback with the caller's Lurker Defense map and MPQs.

No original audio, map, or game data is included in the source tree. The runner
extracts recordings only into its ignored build directory and records hashes.
"""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--map',type=Path,required=True)
p.add_argument('--engine-dir',type=Path,default=ROOT/'native-engine')
p.add_argument('--skip-build',action='store_true')
p.add_argument('--sanitize',action='store_true')
a=p.parse_args();stage=a.engine_dir.resolve();out=ROOT/'build-native/audio92';out.mkdir(parents=True,exist_ok=True)
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def label(path):return os.path.relpath(path,ROOT)
tracked=[ROOT/'native/audio.h',ROOT/'native/runtime.cpp',ROOT/'native/replay.h',ROOT/'native/save_state.h',ROOT/'native/generated/wasm_main.cpp',ROOT/'native/generated/wasm_backend.cpp',ROOT/'vendor/stb/stb_vorbis.c',ROOT/'vendor/stb/LICENSE',ROOT/'tests/native_audio92.cpp',ROOT/'tests/native_ums_audio92.cpp',Path(__file__),*stage.glob('*.h'),stage/'web/campaign.h',stage/'web/sandbox.h',stage/'ui/ui.h']
def hashes():return {label(x):sha(x) for x in tracked}
before=hashes();map_sha=sha(a.map);core={p.name:sha(p) for p in a.data.iterdir() if p.is_file() and p.name.casefold() in {'stardat.mpq','broodat.mpq','patch_rt.mpq'}}
commands=[]
def build(cmd):commands.append(list(map(str,cmd)));subprocess.run(commands[-1],cwd=ROOT,check=True)
extract=out/'extract';decoder=out/'test-audio92';runtime=out/'test-runtime-audio92';sanitized=out/'test-audio92-asan'
if not a.skip_build:
 build(['g++','-std=c++17','-O1','-I'+str(stage),ROOT/'tests/extract_interface46.cpp','-o',extract])
 build(['g++','-std=c++17','-O1','-g1','-pthread',ROOT/'tests/native_audio92.cpp','-o',decoder])
 build(['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
 build(['g++','-std=c++17','-O1','-g1','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(stage/x) for x in ['.','ui','web']],ROOT/'tests/native_ums_audio92.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',runtime])
 if a.sanitize:build(['g++','-std=c++17','-O1','-g1','-pthread','-fsanitize=address,undefined','-fno-omit-frame-pointer',ROOT/'tests/native_audio92.cpp','-o',sanitized])
for path in [extract,decoder,runtime]+([sanitized] if a.sanitize else []):path.chmod(path.stat().st_mode|0o111)
subprocess.run([str(extract),str(a.map.resolve()),'(listfile)',str(out/'listfile.txt')],check=True)
clips=[];assets=[]
for index,name in enumerate((out/'listfile.txt').read_text().splitlines()):
 if not name.lower().endswith('.ogg'):continue
 target=out/f'clip-{index:02}.ogg';subprocess.run([str(extract),str(a.map.resolve()),name,str(target)],check=True)
 clips.append(target);assets.append({'archiveName':name,'bytes':target.stat().st_size,'sha256':sha(target)})
assert len(clips)==24,'Unexpected Lurker Defense map recordings'
results=[]
def run(name,cmd,env=None):
 r=subprocess.run(list(map(str,cmd)),cwd=ROOT,capture_output=True,text=True,timeout=240,env=env)
 print(r.stdout+r.stderr,end='',flush=True);(out/(name+'.log')).write_text(r.stdout+r.stderr)
 results.append({'name':name,'exitCode':r.returncode,'stdout':r.stdout,'stderr':r.stderr,'binarySha256':sha(Path(cmd[0]))})
run('decoder',[decoder,*clips]);run('runtime',[runtime,a.data.resolve(),a.map.resolve()])
if a.sanitize:
 env=os.environ.copy();env['ASAN_OPTIONS']='detect_leaks=0:halt_on_error=1';env['UBSAN_OPTIONS']='halt_on_error=1'
 run('asan-ubsan',[sanitized,*clips],env)
unchanged=before==hashes();input_unchanged=map_sha==sha(a.map) and core=={p.name:sha(p) for p in a.data.iterdir() if p.is_file() and p.name in core}
report={'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':unchanged and input_unchanged and all(r['exitCode']==0 for r in results),'sourcesUnchangedDuringRun':unchanged,'callerInputsUnchangedDuringRun':input_unchanged,'sourceSha256':before,'mapSha256':map_sha,'callerArchiveSha256':core,'mapAudio':assets,'buildCommands':commands,'results':results,'limits':['Uploaded map exceeds classic 1700-unit capacity; initial Play WAV plays but missing difficulty chooser blocks later natural gameplay/audio triggers','Host native playback/mixing; no physical Android speaker test','Bounded scenario run, not a completed winning playthrough','LeakSanitizer disabled because this execution environment uses ptrace; ASan and UBSan remain enabled when requested','Single-stream mono/stereo Ogg Vorbis, plus existing PCM8/16 and IMA WAV; other codecs are not claimed']}
(ROOT/'validation/ums-audio92.json').write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit(1)
