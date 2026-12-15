#!/usr/bin/env python3
"""Bounded, exact-raster CPU zoom comparison against the delivered compositor."""
import argparse, hashlib, json, os, shutil, statistics, subprocess, zipfile
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def execute(command, log, env=None):
    run = subprocess.run([str(x) for x in command], capture_output=True, text=True, env=env, timeout=600)
    log.write_text(run.stdout + run.stderr)
    if run.returncode: raise RuntimeError(run.stderr[-6000:] + run.stdout[-1000:])
    return run.stdout
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-archive', type=Path, required=True)
    parser.add_argument('--work', type=Path, required=True)
    parser.add_argument('--report', type=Path, required=True)
    args = parser.parse_args(); work = args.work.resolve(); work.mkdir(parents=True, exist_ok=True)
    paths = [*sorted((ROOT/'native/remastered').glob('*.h')), ROOT/'tests/native_zoom137.cpp', ROOT/'tests/native_fog137.cpp', Path(__file__)]
    def binding(): return {str(p.relative_to(ROOT)):sha(p) for p in paths}
    before = binding(); compiler=os.environ.get('CXX','g++')
    with zipfile.ZipFile(args.baseline_archive) as archive:
        name = next(n for n in archive.namelist() if n.endswith('/native/remastered/compositor.h'))
        baseline = archive.read(name)
    variants={}
    for label in ('baseline','candidate'):
        stage=work/label; shutil.copytree(ROOT/'native/remastered',stage/'native/remastered',dirs_exist_ok=True)
        (stage/'tests').mkdir(exist_ok=True);shutil.copy2(ROOT/'tests/native_zoom137.cpp',stage/'tests/native_zoom137.cpp')
        if label=='baseline':(stage/'native/remastered/compositor.h').write_bytes(baseline)
        exe=work/(label+'.bin')
        execute([compiler,'-std=c++17','-O2',stage/'tests/native_zoom137.cpp','-o',exe],work/(label+'.compile.log'))
        variants[label]={'binary':exe,'binarySha256':sha(exe),'runs':[]}
    for round in range(2):
        for label in (('baseline','candidate') if round==0 else ('candidate','baseline')):
            log=work/(label+'-'+str(round)+'.log');text=execute([variants[label]['binary']],log)
            records=[json.loads(line[5:]) for line in text.splitlines() if line.startswith('CASE ')]
            result=json.loads(next(line[7:] for line in text.splitlines() if line.startswith('RESULT ')))
            assert result['passed'] and len(records)==12
            variants[label]['runs'].append({'logSha256':sha(log),'records':records})
    comparisons=[]
    for i in range(12):
        base=[r['records'][i] for r in variants['baseline']['runs']]
        candidate=[r['records'][i] for r in variants['candidate']['runs']]
        for b,c in zip(base,candidate):
            for key in ('zoomPercent','width','height','padding','lights','rasterSequence','memoryBytes'):assert b[key]==c[key],(key,b,c)
        timing={}
        for key in ('terrainMedianMs','spritesMedianMs','fogMedianMs','presentMedianMs','totalMedianMs'):
            old=statistics.median(x[key] for x in base);new=statistics.median(x[key] for x in candidate)
            timing[key]={'baseline':old,'candidate':new,'improvementPercent':100*(old-new)/old}
        comparisons.append({**{key:base[0][key] for key in ('zoomPercent','width','height','padding','lights','rasterSequence','memoryBytes')},'timings':timing})
    fog=[]
    for label,flags in [('optimized',['-O2']),('asan-ubsan',['-O1','-g','-fno-omit-frame-pointer','-fsanitize=address,undefined'])]:
        exe=work/('fog-'+label+'.bin');execute([compiler,'-std=c++17',*flags,ROOT/'tests/native_fog137.cpp','-o',exe],work/('fog-'+label+'.compile.log'))
        log=work/('fog-'+label+'.log');text=execute([exe],log,dict(os.environ,ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1'))
        result=json.loads(next(line[7:] for line in text.splitlines() if line.startswith('RESULT ')));assert result['passed']
        fog.append({'mode':label,'binarySha256':sha(exe),'logSha256':sha(log),**result})
    assert before==binding(),'Renderer source changed during comparison'
    for v in variants.values():v.pop('binary')
    report={'passed':True,'sourceSha256':before,'baselineArchiveSha256':sha(args.baseline_archive),'baselineCompositorSha256':hashlib.sha256(baseline).hexdigest(),
        'comparisons':comparisons,'packedFog':fog,'runs':variants,'hardwarePerformanceEvidence':False,
        'scope':'Only compositor.h differs between native header snapshots. Two alternating-order host runs; deterministic synthetic terrain, alpha sprites, fog, clipped tiles, padded rows,100/75/50% zoom;13 measured frames after3 warmups. Every full output sequence and allocated memory footprint matches. These timings isolate CPU composition work; no full-engine or phone FPS claim. Actual full-native/GLES coverage is reported separately.'}
    args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps(report,indent=2)+'\n');print(args.report)
if __name__=='__main__':main()
