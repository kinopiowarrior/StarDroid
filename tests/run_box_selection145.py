#!/usr/bin/env python3
"""Full native box-input regression with caller-owned core MPQs and a CC0 fixture."""
from pathlib import Path
import argparse,hashlib,json,struct,subprocess,time
from create_ums_fixtures89 import scenario,mpq,chunk,unit
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--core',type=Path,required=True);p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=ROOT/'build-native/box-selection145';out.mkdir(parents=True,exist_ok=True)
 source=scenario('settings');sections={};at=0
 while at<len(source):
  name=source[at:at+4];n=struct.unpack_from('<I',source,at+4)[0];at+=8;sections[name]=source[at:at+n];at+=n
 placements=[(111,0,624,688),(0,1,610,920),(176,11,1010,920),(5,0,972,688)]
 placements += [(0,0,700+x*48,680+y*48)for y in range(6)for x in range(4)]
 sections[b'OWNR']=bytes([6,5,0,0,0,0,0,0,0,0,0,7])
 sections[b'UNIT']=b''.join(unit(*u,i+1)for i,u in enumerate(placements));sections[b'TRIG']=b''
 mapfile=out/'box-selection145.scx';mapfile.write_bytes(mpq(b''.join(chunk(k.decode('ascii'),v)for k,v in sections.items())))
 engine=ROOT/'native-engine'
 tracked=[Path(__file__),ROOT/'tests/native_box_selection145.cpp',ROOT/'tests/create_ums_fixtures89.py',ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'scripts/prepare_native.py',ROOT/'patches/native-selection145.patch']
 tracked+=sorted(x for folder in ('native','native-engine')for x in (ROOT/folder).rglob('*')if x.is_file()and x.suffix in {'.h','.hpp','.inc','.cpp','.c'})
 before={str(x.relative_to(ROOT)):sha(x)for x in tracked}
 if not a.skip_build:
  subprocess.run(['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')],check=True)
  cmd=['g++','-std=c++17','-O0','-g0','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
  cmd+=['-I'+str(d)for d in (engine,engine/'ui',engine/'web')]+[str(ROOT/'tests/native_box_selection145.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(out/'test')]
  r=subprocess.run(cmd,capture_output=True,text=True);(out/'compile.log').write_text(r.stdout+r.stderr)
  if r.returncode:raise RuntimeError((r.stdout+r.stderr)[-10000:])
  (out/'compiled-inputs.json').write_text(json.dumps({k:v for k,v in before.items()if not k.endswith('.py')},sort_keys=True))
 else:assert json.loads((out/'compiled-inputs.json').read_text())=={k:v for k,v in before.items()if not k.endswith('.py')},'Stale native executable'
 start=time.monotonic();r=subprocess.run([str(out/'test'),str(a.core.resolve()),str(mapfile)],cwd=ROOT,capture_output=True,text=True,timeout=180)
 print(r.stdout+r.stderr,end='');(out/'run.log').write_text(r.stdout+r.stderr)
 result=[json.loads(s[7:])for s in r.stdout.splitlines()if s.startswith('RESULT ')]
 stable=before=={str(x.relative_to(ROOT)):sha(x)for x in tracked}
 report={'passed':r.returncode==0 and len(result)==1 and result[0].get('passed',False)and stable,'build':145,'sourceSha256':before,'result':result[0]if result else {},'coreSha256':{n:sha(a.core/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')},'binarySha256':sha(out/'test'),'mapSha256':sha(mapfile),'physicalAndroid':False,'scope':'Real native pointer events, drag candidate collection, actual selection handler/card updates and command application on a syntheticflat UMS map. Both touch-command and desktop/gamepad-command routes. Not a physicalAndroid test.','sourcesUnchangedDuringRun':stable,'runSeconds':round(time.monotonic()-start,3),'outputSha256':hashlib.sha256((r.stdout+r.stderr).encode()).hexdigest()}
 (ROOT/'validation/box-selection145.json').write_text(json.dumps(report,indent=2)+'\n')
 if not report['passed']:raise SystemExit(1)
 print('PASS validation/box-selection145.json')
if __name__=='__main__':main()
