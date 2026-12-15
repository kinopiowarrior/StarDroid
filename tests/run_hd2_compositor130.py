#!/usr/bin/env python3
"""Check exact opaque-terrain output and bounded allocation-failure recovery."""
import argparse, hashlib, json, os, shlex, subprocess, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report',type=Path,default=ROOT/'validation/hd2-compositor130.json')
    args=parser.parse_args();compiler=os.environ.get('CXX','g++');unit=ROOT/'tests/native_hd2_compositor130.cpp'
    output=subprocess.check_output([compiler,'-std=c++17','-MM','-MT','deps',unit],text=True)
    files={Path(p).resolve() for p in shlex.split(output.replace('\\\n',' ').partition(':')[2])}
    files.add(Path(__file__).resolve())
    def binding():return {str(p.relative_to(ROOT)):sha(p) for p in sorted(files)}
    before=binding();runs=[]
    with tempfile.TemporaryDirectory(prefix='compositor130-') as temp:
        for mode,flags in [('optimized',['-O2']),('asan-ubsan',['-O1','-g','-fno-omit-frame-pointer','-fsanitize=address,undefined'])]:
            exe=Path(temp)/mode
            subprocess.run([compiler,'-std=c++17',*flags,unit,'-o',exe],check=True)
            env=dict(os.environ)
            if mode=='asan-ubsan':env['ASAN_OPTIONS']='detect_leaks=0:halt_on_error=1';env['UBSAN_OPTIONS']='halt_on_error=1'
            output=subprocess.check_output([exe],text=True,timeout=120,env=env)
            result=json.loads(next(line[7:] for line in output.splitlines() if line.startswith('RESULT ')))
            assert result['passed'] and result['checks']>=23000 and result['allocationAttemptsFor200Failures']==1
            runs.append({'mode':mode,'leakDetection':False if mode=='asan-ubsan' else None,**result})
            print(output,end='',flush=True)
    if before!=binding():raise RuntimeError('Compositor test inputs changed during validation')
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps({'passed':True,'sourceSha256':before,'runs':runs,
        'scope':'Synthetic exact-raster comparison between generic and opaque-terrain compositing, indexed fallback parity, clipping/crops, fog and foreground ownership, empty/local lighting, transparent overlays, injected allocator failures after partial opaque/translucent drawing with independent ordered-fallback reference, bounded growth retry, next-frame recovery, zero-opacity no-op, padded3200x960 viewport capacity and wide/small/disabled lifecycle. Faults are deliberately injected; no claim of natural out-of-memory reproduction or physical-device performance.'},indent=2)+'\n')
    print(args.report)
if __name__=='__main__':main()
