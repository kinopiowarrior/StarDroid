#!/usr/bin/env python3
"""Validate imported material lighting and real renderer visibility without bundling game data."""
import argparse, hashlib, json, os, shlex, subprocess, time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for field in ('stardat','broodat','patch','map','pack','captures'):
        ap.add_argument('--'+field,type=Path,required=True)
    ap.add_argument('--output',type=Path,default=ROOT/'build-native/lighting127')
    ap.add_argument('--report',type=Path,default=ROOT/'validation/remastered-lighting127.json')
    ap.add_argument('--optimization',choices=('0','1','2'),default='2')
    ap.add_argument('--sanitize',action='store_true')
    a=ap.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    if a.captures.resolve().is_relative_to(ROOT):ap.error('Keep caller-owned artwork outside the source tree')
    a.captures.mkdir(parents=True,exist_ok=True)
    tracked=['native/remastered/'+p for p in ('assets.h','runtime.h','compositor.h','lighting.h','terrain.h','terrain_foliage.h','geometry.h','catalog.h','gpu_scene.h','memory_policy133.h')]
    tracked+=['patches/native-hd2-lighting127.patch','patches/native-terrainambient127.patch','patches/native-hd2-memory133.patch','native-engine/ui/ui.h','native/runtime.cpp','native/save_state.h','native/replay.h','native/generated/wasm_backend.cpp','tests/native_hd2_lighting127.cpp','tests/native_hd2_lighting_renderer127.cpp','tests/native_hd2_renderer126.cpp','tests/run_remastered_lighting127.py']
    compiler=os.environ.get('CXX','g++')
    dependency_flags=['-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
    dependencies=subprocess.check_output([compiler,'-std=c++17',*dependency_flags,'-MM','-MT','deps','tests/native_hd2_lighting_renderer127.cpp','native/generated/wasm_backend.cpp'],cwd=ROOT,text=True)
    for line in dependencies.replace('\\\n',' ').splitlines():
        for name in shlex.split(line.partition(':')[2]):
            path=(ROOT/name).resolve()
            tracked.append(path.relative_to(ROOT).as_posix())
    tracked=sorted(set(tracked+['vendor/libsmacker/smacker.c']))
    def sha(path):
        digest=hashlib.sha256()
        with path.open('rb') as stream:
            for block in iter(lambda:stream.read(4*1024*1024),b''):digest.update(block)
        return digest.hexdigest()
    def hashes():return {p:sha(ROOT/p) for p in tracked}
    def inputs():
        return {**{str(f.relative_to(a.pack)):sha(f) for f in sorted(a.pack.rglob('*')) if f.is_file()},
            'classic/StarDat.mpq':sha(a.stardat),'classic/BrooDat.mpq':sha(a.broodat),
            'classic/patch_rt.mpq':sha(a.patch),'map':sha(a.map)}
    bound=hashes();assets=inputs();steps=[]
    def run(name,args,env=None):
        start=time.monotonic();p=subprocess.run(list(map(str,args)),cwd=ROOT,env=env,capture_output=True,text=True,timeout=1200)
        if p.returncode:raise RuntimeError(name+' failed:\n'+p.stdout[-5000:]+'\n'+p.stderr[-5000:])
        results=[json.loads(x[7:]) for x in p.stdout.splitlines() if x.startswith('RESULT ')]
        steps.append({'name':name,'seconds':round(time.monotonic()-start,3),'results':results})
        print(name,results or 'PASS',flush=True)
        return results[-1] if results else None
    base=[os.environ.get('CXX','g++'),'-std=c++17','-O'+a.optimization,'-g0','-pthread']
    run('compile materials',base+['tests/native_hd2_lighting127.cpp','-o',out/'materials'])
    material=run('material channels, alpha, LIT bounds and cache',[out/'materials',a.pack,a.captures/'materials.ppm'])
    if a.sanitize:
        run('compile sanitized materials',base+['-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','tests/native_hd2_lighting127.cpp','-o',out/'materials-asan'])
        run('address and undefined behavior',[out/'materials-asan',a.pack],{**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})
    run('compile smacker',['gcc','-O2','-c','vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
    flags=['-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
    run('compile actual renderer',base+flags+['tests/native_hd2_lighting_renderer127.cpp','native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'renderer'])
    renderer=run('visibility, effects toggle and busy battle',[out/'renderer',a.stardat,a.broodat,a.patch,a.map,a.pack,a.captures])
    if hashes()!=bound or inputs()!=assets:raise RuntimeError('Sources or assets changed during validation')
    report={'passed':True,'scope':'Caller-owned retail asset validation and native host renderer. Not Android device timings or pixel-identical retail rendering.','optimization':'O'+a.optimization,'sourceSha256':bound,'assetSha256':assets,'assetsVerifiedBeforeAndAfter':True,'material':material,'renderer':renderer,'sanitizers':a.sanitize,'steps':steps}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
