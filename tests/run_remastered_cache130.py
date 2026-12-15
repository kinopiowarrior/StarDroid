#!/usr/bin/env python3
"""Compare every retail sprite pose with a supplied previous source tree; keep data private."""
import argparse, hashlib, json, os, shutil, statistics, subprocess, tempfile, time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
HEADERS=('assets.h','runtime.h','geometry.h','lighting.h','catalog.h')
LEGACY=(0,1,2,3,4,5,6,7,13,24,36,45,63,81,100,122,145,177,202,228,325,348,527,545,723,747,758,862,893)
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--pack',type=Path,required=True)
    ap.add_argument('--baseline',type=Path,required=True,help='Previous native directory containing remastered/runtime.h')
    ap.add_argument('--output',type=Path,default=ROOT/'build-native/cache130')
    ap.add_argument('--report',type=Path,default=ROOT/'validation/remastered-cache130.json')
    ap.add_argument('--rounds',type=int,default=3)
    ap.add_argument('--sanitize',action='store_true')
    mode=ap.add_mutually_exclusive_group();mode.add_argument('--compile-only',action='store_true');mode.add_argument('--run-only',action='store_true')
    a=ap.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    if not 1<=a.rounds<=5:ap.error('Use 1–5 bounded timing rounds')
    baseline=a.baseline.resolve()/'remastered';previous=baseline/'runtime.h'
    tracked=['native/remastered/'+x for x in HEADERS]+['native/remastered/compositor.h','native/remastered/gpu_scene.h','native/remastered/memory_policy133.h','tests/native_hd2_cache130.cpp','tests/native_hd2_full126.cpp','tests/run_remastered_cache130.py']
    def binding():return {'sourceSha256':{p:sha(ROOT/p) for p in tracked},'baselineSha256':{p:sha(baseline/p) for p in HEADERS}}
    bound=binding();steps=[]
    def run(label,cmd,env=None):
        start=time.monotonic();p=subprocess.run(list(map(str,cmd)),cwd=ROOT,capture_output=True,text=True,env=env,timeout=900)
        if p.returncode:raise RuntimeError(label+' failed:\n'+p.stdout[-3000:]+'\n'+p.stderr[-3000:])
        results=[json.loads(line[7:]) for line in p.stdout.splitlines() if line.startswith('RESULT ')]
        steps.append({'name':label,'seconds':round(time.monotonic()-start,3),'result':results[-1] if results else None})
        print(label,results[-1] if results else 'PASS',flush=True)
        return results[-1] if results else None
    binaries=['baseline','candidate','full']+(['candidate-asan'] if a.sanitize else [])
    buildfile=out/'build-binding.json'
    if not a.run_only:
        flags=[os.environ.get('CXX','g++'),'-std=c++17','-O2','-g0','-pthread']
        run('compile baseline',flags+['-DHD2_BASELINE','-DHD2_RUNTIME_HEADER="'+str(previous)+'"','tests/native_hd2_cache130.cpp','-o',out/'baseline'])
        run('compile candidate',flags+['tests/native_hd2_cache130.cpp','-o',out/'candidate'])
        run('compile complete cache regression',flags+['tests/native_hd2_full126.cpp','-o',out/'full'])
        if a.sanitize:run('compile sanitizer',flags+['-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','tests/native_hd2_cache130.cpp','-o',out/'candidate-asan'])
        if binding()!=bound:raise RuntimeError('Sources changed during compilation')
        buildfile.write_text(json.dumps({**bound,'binarySha256':{p:sha(out/p) for p in binaries}},indent=2)+'\n')
    compiled=json.loads(buildfile.read_text())
    if any(compiled[k]!=bound[k] for k in bound) or compiled['binarySha256']!={p:sha(out/p) for p in binaries}:
        raise RuntimeError('Run-only binaries do not match their bound sources')
    if a.compile_only:return
    runs={k:[] for k in ('baseline','candidate','candidateOff')}
    for i in range(a.rounds):
        # Alternate order so gradual host clock/load drift does not always favor one decoder.
        for variant in (('baseline','candidate') if i%2==0 else ('candidate','baseline')):
            runs[variant].append(run(variant+' all poses '+str(i+1),[out/variant,a.pack]))
        runs['candidateOff'].append(run('candidate baked-only '+str(i+1),[out/'candidate',a.pack,'--off']))
    reference=runs['baseline'][0]
    for variant,rounds in runs.items():
        for result in rounds:
            if result['frames']!=22735 or result['acceptedCapFailures'] or result['baseOutputHash']!=reference['baseOutputHash']:
                raise RuntimeError('Frame coverage or diffuse/geometry comparison failed: '+variant)
            if variant!='candidateOff' and result['outputHash']!=reference['outputHash']:
                raise RuntimeError('Default material bytes differ: '+variant)
    if a.sanitize:run('ASan UBSan all images and injected failures',[out/'candidate-asan',a.pack,'--quick'],{**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})
    with tempfile.TemporaryDirectory(prefix='hd2-legacy29-') as directory:
        legacy=Path(directory)
        for ident in LEGACY:shutil.copyfile(a.pack/f'main_{ident:03}.anim',legacy/f'main_{ident:03}.anim')
        cache=run('all crop pixels, bounded LRU, effects and legacy29',[out/'full',a.pack,legacy])
    if binding()!=bound:raise RuntimeError('Sources changed during validation')
    medians={variant:round(statistics.median(v['decodeMilliseconds'] for v in rounds),3) for variant,rounds in runs.items()}
    report={**bound,'passed':True,'scope':'Exact aggregate diffuse/material/pose hash comparison with previous decoder for all22,735retail poses;202,106,319diffuse pixels independently compared with whole-atlas decoding. Host -O2 CPU timings only, not Android FPS. Optional allocation, optional format, optional size admission, pinned cache and metadata allocation failures are deliberate injections, not a natural phone reproduction.',
        'binarySha256':compiled['binarySha256'],'optimization':'O2','rounds':a.rounds,'allPoseRuns':runs,'medianDecodeMilliseconds':medians,
        'defaultDecodeSpeedup':round(medians['baseline']/medians['candidate'],3),'peakTransientAllocationReduction':round(1-runs['candidate'][0]['maximumDecodeAllocationBytes']/reference['maximumDecodeAllocationBytes'],5),
        'cache':cache,'sanitizers':{'addressAndUndefinedBehavior':a.sanitize,'leaks':False},'steps':steps}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
