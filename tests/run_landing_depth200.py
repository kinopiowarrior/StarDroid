#!/usr/bin/env python3
"""Build the real Classic/HD landing-order raster test on CPU and GLES."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess

ROOT=Path(__file__).resolve().parents[1]

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',type=Path,required=True,help='Directory containing the three Classic game MPQs')
    p.add_argument('--work',type=Path,required=True)
    p.add_argument('--gl-include',type=Path,help='EGL and GLES3 headers if outside the default include path')
    p.add_argument('--baseline',type=Path,help='Optional prepared 1.9.18 source directory')
    p.add_argument('--cxx',default=os.environ.get('CXX','c++'),help='Host C++17 compiler, with optional target flags')
    args=p.parse_args();work=args.work.resolve();work.mkdir(parents=True,exist_ok=True)
    variants=[('candidate',ROOT)]
    if args.baseline:variants.insert(0,('baseline',args.baseline.resolve()))
    results={}
    for label,source in variants:
        out=work/label;out.mkdir(exist_ok=True)
        include=[f'-I{source/d}' for d in ('native','native-engine','native-engine/ui','native-engine/web')]
        if args.gl_include:include.append(f'-I{args.gl_include.resolve()}')
        smacker=out/'smacker.o'
        subprocess.run([os.environ.get('CC','cc'),'-O2','-c',source/'vendor/libsmacker/smacker.c','-o',smacker],check=True)
        binary=out/'test'
        subprocess.run([*shlex.split(args.cxx),'-std=c++17','-O0','-g0','-pthread','-DUSE_OZONE','-D__GBM__','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
                        *include,ROOT/'tests/native_landing_depth200.cpp',source/'native/generated/wasm_backend.cpp',source/'native/gpu_renderer.cpp',smacker,'-l:libGL.so.1','-l:libEGL.so.1','-o',binary],check=True)
        log=subprocess.check_output([binary,args.data.resolve(),out/'art',label],cwd=ROOT,text=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'))
        (out/'run.log').write_text(log);results[label]=json.loads(next(s[7:] for s in log.splitlines() if s.startswith('RESULT ')))
        print(label,results[label],flush=True)
    receipt={'pass':True,'results':results,'sourceSha256':{str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in
             [ROOT/'patches/native-landing-depth200.patch',ROOT/'tests/native_landing_depth200.cpp',Path(__file__).resolve()]}}
    (work/'results.json').write_text(json.dumps(receipt,indent=2)+'\n')

if __name__=='__main__':main()
