#!/usr/bin/env python3
"""Run the real Java import/cache and native campaign consumers, without legacy MPQs.

The --generation input is a caller-owned complete CASC extraction containing
classic/ and classic-webm/. Owned data and all generated files stay in --output.
--build-only compiles the native consumers ahead of data recovery; use
--skip-build afterwards to reuse only hash-identical native inputs.
"""
from pathlib import Path
import argparse, hashlib, json, shutil, subprocess, time
from run_remastered_classic144 import NAMES

ROOT=Path(__file__).resolve().parents[1]
def sha(p):
    h=hashlib.sha256()
    with Path(p).open('rb') as f:
        for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
    return h.hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--generation',type=Path);p.add_argument('--output',type=Path,required=True)
    p.add_argument('--jdk',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True)
    p.add_argument('--build-only',action='store_true');p.add_argument('--skip-build',action='store_true')
    p.add_argument('--report',type=Path,default=ROOT/'validation/campaign-import146.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    engine=ROOT/'native-engine';app=ROOT/'app/src/main/java/org/openbw/androidtest'
    native=[x for top in ['native-engine','native','vendor/libsmacker'] for x in (ROOT/top).rglob('*')
            if x.is_file() and x.suffix in {'.c','.cpp','.h','.hpp','.inc'}]
    native += [ROOT/'tests/native_campaign_assets146.cpp',ROOT/'tests/native_campaign_launch146.cpp']
    native_hash={x.relative_to(ROOT).as_posix():sha(x)for x in sorted(set(native))}
    steps=[]
    def run(label,cmd,expected=0,timeout=1200):
        started=time.monotonic();r=subprocess.run(list(map(str,cmd)),cwd=ROOT,text=True,capture_output=True,timeout=timeout)
        log=out/(label+'.log');log.write_text(r.stdout+r.stderr)
        if r.returncode!=expected:raise RuntimeError(label+': '+(r.stdout+r.stderr)[-10000:])
        values=[json.loads(l[7:])for l in r.stdout.splitlines()if l.startswith('RESULT ')]
        result=values[-1]if values else None
        steps.append({'name':label,'seconds':round(time.monotonic()-started,3),'result':result,'logSha256':sha(log)})
        print(label,result if result is not None else 'PASS',flush=True);return r
    if a.skip_build:
        assert json.loads((out/'compiled-native.json').read_text())==native_hash,'Native inputs changed after compilation'
    else:
        run('compile-reader',['g++','-std=c++17','-O2','-I'+str(engine),ROOT/'tests/native_campaign_assets146.cpp','-o',out/'reader'])
        base=out/'baseline-include';base.mkdir(exist_ok=True);shutil.copyfile(engine/'data_loading.h',base/'data_loading.h')
        reversed_patch=subprocess.run(['patch','--batch','--no-backup-if-mismatch','-R','-p1','-i',str(ROOT/'patches/native-mpq-single-unit146.patch')],cwd=base,text=True,capture_output=True)
        assert reversed_patch.returncode==0,reversed_patch.stdout+reversed_patch.stderr
        expected=json.loads((ROOT/'validation/source-reproduction145.json').read_text())['preparedEngineSources']['data_loading.h']
        assert sha(base/'data_loading.h')==expected,'Baseline reader does not match released1.8.3'
        run('compile-baseline-reader',['g++','-std=c++17','-O2','-I'+str(base),'-I'+str(engine),ROOT/'tests/native_campaign_assets146.cpp','-o',out/'reader-baseline'])
        run('compile-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        cmd=['g++','-std=c++17','-O0','-g0','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
        cmd += ['-I'+str(x)for x in [engine,engine/'ui',engine/'web']]
        cmd += [ROOT/'tests/native_campaign_launch146.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'campaigns']
        run('compile-campaign-runtime',cmd)
        assert native_hash=={x.relative_to(ROOT).as_posix():sha(x)for x in sorted(set(native))},'Native inputs changed while compiling'
        (out/'compiled-native.json').write_text(json.dumps(native_hash,sort_keys=True))
    if a.build_only:return
    if not a.generation:raise SystemExit('--generation required for full test')
    java=[app/(n+'.java')for n in NAMES]+[ROOT/'tests/CampaignImport146.java']
    sources=sorted(set(native+java+[Path(__file__),ROOT/'tests/run_remastered_classic144.py',ROOT/'scripts/prepare_native.py',ROOT/'patches/native-mpq-single-unit146.patch']))
    before={x.relative_to(ROOT).as_posix():sha(x)for x in sources}
    classes=out/'classes';classes.mkdir(exist_ok=True)
    run('compile-java',[a.jdk/'bin/javac','--release','8','-cp',a.json_jar,'-d',classes,*java])
    prefix=[a.jdk/'bin/java','-Xmx256m','-ea','-cp',str(classes)+':'+str(a.json_jar.resolve()),'org.openbw.androidtest.CampaignImport146']
    fixture=out/'fixture';run('production-writer-export-cache',prefix+['fixture',fixture])
    rows=(fixture/'read.tsv').read_text().splitlines()
    baseline_failures=[]
    for index,row in enumerate(rows):
        single=out/('baseline-'+str(index)+'.tsv');single.write_text(row+'\n')
        r=run('baseline-failure-'+str(index),[out/'reader-baseline',single],expected=1)
        assert 'campaign\\expprotoss\\protoss01\\staredit\\scenario.chk: invalid sector offset' in r.stderr
        baseline_failures.append(r.stderr.strip())
    run('fixed-writer-export-cache',[out/'reader',fixture/'read.tsv'])
    fresh=out/'fresh';run('fresh-remastered-only-conversion',prefix+['fresh',a.generation.resolve(),fresh,ROOT/'app/src/main/assets/missions'])
    print('FRESH_GAME '+str(fresh/'game'),flush=True)
    run('all-imported-campaign-assets',[out/'reader',fresh/'campaign-assets.tsv'])
    run('all-native-campaign-launches',[out/'campaigns',fresh/'game/mpq',fresh/'campaigns.tsv'])
    assert before=={x.relative_to(ROOT).as_posix():sha(x)for x in sources},'Sources changed during validation'
    core={name:sha(fresh/'game/mpq'/name)for name in ['STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq']}
    assert len(set(core.values()))==1,'Generated core set differs'
    report={'passed':True,'build':146,'sourceSha256':before,'sourceUnchangedDuringRun':True,'physicalAndroid':False,
        'scope':'Real Java conversion from caller-owned Remastered-only generation with no legacy MPQs, original campaign export and cache reconstruction, native decompression of every exported campaign asset, all64 native campaign initialization/tick/render paths.',
        'baselineFailures':baseline_failures,'coreSha256':core,'steps':steps,
        'limitations':['Host native rendering and Java import; no physical Android playback, file picker or full campaign playthrough.','Caller-owned game assets are not bundled.']}
    a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
