#!/usr/bin/env python3
"""Exercise live SD/HD and effects changes against real saves, commands, multiplayer and replays."""
import argparse, hashlib, json, os, shlex, subprocess, tempfile, time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  for chunk in iter(lambda:f.read(4*1024*1024),b''):h.update(chunk)
 return h.hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--data',required=True,type=Path);p.add_argument('--pack',required=True,type=Path)
 p.add_argument('--map',type=Path,default=ROOT/'app/src/main/assets/native/weave.scx')
 p.add_argument('--work',required=True,type=Path);p.add_argument('--report',type=Path,default=ROOT/'validation/hd2-toggle127.json')
 a=p.parse_args();a.work.mkdir(parents=True,exist_ok=True)
 native=ROOT/'native-engine';cxx=os.environ.get('CXX','g++')
 flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(native/x) for x in ('','ui','web')]]
 units=[ROOT/'tests/native_hd2_toggle127.cpp',ROOT/'native/generated/wasm_backend.cpp'];dependencies={Path(__file__).resolve()}
 for command in ([cxx,*flags,'-MM','-MT','toggle-deps',*units],['gcc','-MM','-MT','smacker-deps',ROOT/'vendor/libsmacker/smacker.c']):
  out=subprocess.check_output([str(x) for x in command],text=True,cwd=ROOT)
  for line in out.replace('\\\n',' ').splitlines():
   for name in shlex.split(line.partition(':')[2]):
    path=(ROOT/name).resolve()
    if path.is_relative_to(ROOT):dependencies.add(path)
 def binding():return {str(path.relative_to(ROOT)):sha(path) for path in sorted(dependencies)}
 bound=binding();inputs={f.name:sha(f) for f in a.data.glob('*.mpq')};inputs['map']=sha(a.map)
 assets={str(f.relative_to(a.pack)):sha(f) for f in a.pack.rglob('*') if f.is_file() and (f.suffix=='.anim' or f.name=='images.rel' or any(part in f.parts for part in ('tileset','parallax','effect')))}
 steps=[]
 for name,command in [('compile smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',a.work/'smacker.o']),('compile live toggle renderer',[cxx,*flags,*units,a.work/'smacker.o','-o',a.work/'toggle127']),('campaign, replay, network and cache lifetime',[a.work/'toggle127',a.data.resolve(),a.pack.resolve(),a.map.resolve()])]:
  start=time.monotonic();result=subprocess.run([str(x) for x in command],text=True,capture_output=True,timeout=1200,cwd=ROOT)
  (a.work/(name.split(',')[0].replace(' ','-')+'.log')).write_text(result.stdout+'\n'+result.stderr)
  if result.returncode:raise RuntimeError(name+' failed:\n'+result.stdout[-4000:]+'\n'+result.stderr[-4000:])
  lines=[line for line in result.stdout.splitlines() if line.startswith('PASS ')]
  steps.append({'name':name,'seconds':round(time.monotonic()-start,2),'results':lines})
  for line in lines:print(line,flush=True)
 if bound!=binding():raise RuntimeError('Sources changed during tests; rerun against final inputs')
 if any(sha(a.pack/name)!=digest for name,digest in assets.items()):raise RuntimeError('Private graphics changed during tests')
 a.report.parent.mkdir(parents=True,exist_ok=True)
 a.report.write_text(json.dumps({'passed':True,'sourceSha256':bound,'inputSha256':inputs,'assetSha256':assets,'steps':steps,'scope':'Real host native campaign/custom renderer, byte-identical saves and world, unchanged commands and effects setting, Classic cache/mapping purge with identical HD reload and safe borrowed frame lifetime, deterministic replay/seek and two-viewer network continuation; no physical Android performance claim.'},indent=2)+'\n')
 print(a.report)
if __name__=='__main__':main()
