#!/usr/bin/env python3
"""Exercise full HD2 image coverage and the actual game renderer using private caller-owned data."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile
import time
from run_hd2_live import sha, sources
from run_hd2_expanded import IDS, shadow_oracle
ROOT=Path(__file__).resolve().parents[1]
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for name in ('stardat','broodat','patch','starcraft','pack'):
        ap.add_argument('--'+name,type=Path,required=True)
    ap.add_argument('--output',type=Path,default=ROOT/'build-native/remastered126')
    ap.add_argument('--report',type=Path,default=ROOT/'validation/remastered-sprites126.json')
    ap.add_argument('--captures',type=Path,help='Private captures outside the source tree')
    ap.add_argument('--sanitize',action='store_true')
    a=ap.parse_args()
    if a.captures and a.captures.resolve().is_relative_to(ROOT):ap.error('Keep game artwork outside the source tree')
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    bound=sources()
    for name in ('tests/run_remastered_sprites126.py','tests/native_hd2_full126.cpp','tests/native_hd2_renderer126.cpp','tests/native_hd2_scene126.cpp'):
        bound[name]=sha(ROOT/name)
    steps=[]
    def run(label,argv,env=None):
        start=time.monotonic();p=subprocess.run(list(map(str,argv)),capture_output=True,text=True,timeout=900,env=env)
        if p.returncode:raise RuntimeError(label+' failed:\n'+p.stdout[-3000:]+'\n'+p.stderr[-3000:])
        lines=[line for line in p.stdout.splitlines() if line.startswith(('PASS ','RESULT ','IMAGE '))]
        steps.append({'name':label,'seconds':round(time.monotonic()-start,3),'output':lines})
        print(label,':',lines[-1:] or 'PASS',flush=True)
        return lines
    native=ROOT/'native-engine'
    base=[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g0','-pthread']
    run('compile cache test',base+[ROOT/'tests/native_hd2_full126.cpp','-o',out/'full'])
    cache=run('full asset bounds and LRU',[out/'full',a.pack])
    if a.sanitize:
        run('compile sanitized cache',base+['-g','-fsanitize=address,undefined','-fno-omit-frame-pointer',ROOT/'tests/native_hd2_full126.cpp','-o',out/'full-asan'])
        run('address and undefined behavior',[out/'full-asan',a.pack],{**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})
    run('compile smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
    flags=['-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(native/d) for d in ('','ui','web')]]
    for name in ('renderer','scene'):
        run('compile '+name,base+flags+[ROOT/f'tests/native_hd2_{name}126.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/name])
    with tempfile.TemporaryDirectory(prefix='stardroid-hd2-test-') as tmp:
        tmp=Path(tmp);singles=tmp/'singles';captures=a.captures.resolve() if a.captures else tmp/'captures';captures.mkdir(parents=True,exist_ok=True)
        legacy=tmp/'legacy29';legacy.mkdir()
        for ident in IDS:
            p=singles/str(ident);p.mkdir(parents=True)
            # Hard links preserve regular-file validation. Symlinks are intentionally rejected.
            import shutil
            shutil.copyfile(a.pack/f'main_{ident:03}.anim',p/f'main_{ident:03}.anim')
            shutil.copyfile(a.pack/f'main_{ident:03}.anim',legacy/f'main_{ident:03}.anim')
        cache=run('legacy29 continuity plus full cache',[out/'full',a.pack,legacy])
        run('campaigns, fog and ordered effects',[out/'renderer',a.stardat,a.broodat,a.patch,a.starcraft,ROOT/'app/src/main/assets/native/weave.scx',a.pack,singles,captures])
        shadow=shadow_oracle(captures,a.pack/'main_001.anim')
        scene=run('all image hooks and crowded scene',[out/'scene',a.stardat,a.broodat,a.patch,ROOT/'app/src/main/assets/native/weave.scx',a.pack,captures])
    final=sources()
    for name in bound:
        if name not in final:final[name]=sha(ROOT/name)
    if bound!=final:raise RuntimeError('Sources changed during validation')
    report={'passed':True,'scope':'Caller-owned real HD2 assets and host native renderer. No physical Android performance claim; effects and lighting are not a retail pixel-equivalence claim.','sourceSha256':bound,'cache':json.loads(cache[-1][7:]),'scene':json.loads(scene[-1][7:]),'shadowOracle':shadow,'sanitizers':{'addressAndUndefinedBehavior':a.sanitize,'leaks':False},'steps':steps}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
