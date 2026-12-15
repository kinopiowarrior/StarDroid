#!/usr/bin/env python3
"""Read genuine immutable95/96/97/98 saves with the99/schema12 implementation."""
from pathlib import Path
import argparse,datetime,hashlib,importlib.util,json,os,shutil,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('save98',ROOT/'tests/run_eud_save98.py')
old=importlib.util.module_from_spec(spec);spec.loader.exec_module(old)
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
    result=old.sources(ROOT)
    for name in ('run_eud_save99.py','native_eud_save99.cpp','native_eud_save99_base.cpp','native_eud99_legacy.cpp','eud99_legacy_digest.h','create_eud_colors99.py','eud99_colors_checks.h'):
        result['tests/'+name]=sha(ROOT/'tests'/name)
    for p in (ROOT/'vendor').rglob('*'):
        if p.is_file()and p.suffix in('.h','.c'):result[p.relative_to(ROOT).as_posix()]=sha(p)
    return result

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',required=True,type=Path)
    for build in range(95,99):p.add_argument('--baseline'+str(build),type=Path,default=ROOT.parent/('StarDroid-1.1.1-UMS-test'+str(build)))
    p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-save99')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-save99.json')
    p.add_argument('--baseline-cache',type=Path)
    p.add_argument('--baseline-receipt',type=Path)
    p.add_argument('--baseline98-cache',type=Path)
    p.add_argument('--baseline98-receipt',type=Path)
    p.add_argument('--skip-build',action='store_true')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    baselines={n:getattr(a,'baseline'+str(n)).resolve()for n in range(95,99)}
    old_before={n:old.sources(path)for n,path in baselines.items()}
    data=a.data.resolve();ordinary=ROOT/'app/src/main/assets/native/weave.scx'
    inputs={str(path):sha(path)for path in [*[data/f for f in('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],ordinary]}
    before=sources();results=[];commands=[];complete=False;reused=[]
    def run(name,command,timeout=1200):
        cmd=list(map(str,command));commands.append(cmd)
        executable=Path(cmd[0])
        if executable.is_file()and not os.access(executable,os.X_OK):executable.chmod(executable.stat().st_mode|0o111)
        try:
            r=subprocess.run(cmd,cwd=ROOT,text=True,capture_output=True,timeout=timeout)
            code,output=r.returncode,r.stdout+r.stderr
        except subprocess.TimeoutExpired as e:
            decode=lambda v:v.decode('utf-8','replace')if isinstance(v,bytes)else(v or'')
            code,output=-1,decode(e.stdout)+decode(e.stderr)+'\nFAIL timeout\n'
        log=out/(name+'.log');log.write_text(output)
        good=code==0;results.append(dict(name=name,passed=good,exitCode=code,log=str(log),logSha256=sha(log),summary=[s for s in output.splitlines()if s.startswith(('PASS','FAIL'))]))
        print(('PASS 'if good else'FAIL ')+name,flush=True)
        if not good:raise RuntimeError(output[-10000:])
    copied=set()
    try:
        run('fixture',[sys.executable,ROOT/'tests/create_eud_save95.py',out/'eud-save95.scx'])
        run('color-fixture',[sys.executable,ROOT/'tests/create_eud_colors99.py',out/'eud-colors99.scx'])
        if bool(a.baseline_cache)!=bool(a.baseline_receipt):raise ValueError('Provide both prior exporter cache and receipt')
        if a.baseline_cache:
            receipt=json.loads(a.baseline_receipt.read_text());cache=a.baseline_cache.resolve()
            for n in range(95,98):
                if not receipt.get('untouched'+str(n)+'BaselineUnchanged')or receipt.get('baseline'+str(n)+'SourceSha256')!=old_before[n]:raise ValueError('Immutable baseline differs: '+str(n))
            # The working copy moved from98 to99; compare each immutable input
            # by its recorded filename and content, never by a changed directory.
            canonical=lambda items:{Path(path).name:digest for path,digest in items.items()}
            if len(canonical(inputs))!=len(inputs)or canonical(receipt.get('inputSha256',{}))!=canonical(inputs)or not receipt.get('originalArchivesUnchanged'):raise ValueError('Exporter game inputs differ')
            generators=('native_eud96_legacy.cpp','native_eud97_legacy.cpp','native_eud98_legacy.cpp','eud97_legacy_digest.h','eud98_legacy_digest.h')
            for name in generators:
                if receipt.get('sourceSha256',{}).get('tests/'+name)!=sha(ROOT/'tests'/name):raise ValueError('Immutable exporter source differs: '+name)
            for name in ('legacy','legacy96','legacy97'):
                digest=sha(cache/name)
                if receipt.get('artifactSha256',{}).get(name)!=digest:raise ValueError('Immutable exporter binary differs: '+name)
                shutil.copy2(cache/name,out/name);copied.add(name)
            if receipt.get('artifactSha256',{}).get('eud-save95.scx')!=sha(out/'eud-save95.scx'):raise ValueError('Authored EUD fixture differs')
            reused.append(dict(generations=[95,96,97],receipt=str(a.baseline_receipt.resolve()),receiptSha256=sha(a.baseline_receipt),allSourceAndInputHashesVerified=True,oldSavesFreshlyExported=True))
        if bool(a.baseline98_cache)!=bool(a.baseline98_receipt):raise ValueError('Provide both98 exporter cache and receipt')
        if a.baseline98_cache:
            receipt=json.loads(a.baseline98_receipt.read_text());cache=a.baseline98_cache.resolve()
            if not receipt.get('passed')or receipt.get('baselineSourceSha256')!=old_before[98]:raise ValueError('Immutable98 baseline differs')
            for path,digest in receipt['sourceSha256'].items():
                if sha(path)!=digest:raise ValueError('Immutable98 exporter source differs: '+path)
            if sha(cache/'legacy98')!=receipt['binarySha256']:raise ValueError('Immutable98 exporter binary differs')
            shutil.copy2(cache/'legacy98',out/'legacy98');copied.add('legacy98')
            reused.append(dict(generations=[98],receipt=str(a.baseline98_receipt.resolve()),receiptSha256=sha(a.baseline98_receipt),allSourceHashesVerified=True,oldSavesFreshlyExported=True))
        flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
        includes=lambda root:['-I'+str(root/'native-engine'/part)for part in('','ui','web')]
        run('smacker-build',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        names={95:'legacy',96:'legacy96',97:'legacy97',98:'legacy98'}
        for n,name in names.items():
            if name in copied:continue
            root=baselines[n]
            run('baseline'+str(n)+'-build',['g++',*flags,*includes(root),'-DSTARDROID_BASELINE_RUNTIME="'+str(root/'native/runtime.cpp')+'"',ROOT/('tests/native_eud'+str(n+1)+'_legacy.cpp'),root/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/name])
        binary=out/'current';recorded=out/'candidate-inputs99.json'
        if a.skip_build:
            proof=json.loads(recorded.read_text())
            if proof.get('sourceSha256')!=before or proof.get('binarySha256')!=sha(binary):raise ValueError('Candidate binary does not match current sources')
        else:
            run('candidate-build',['g++',*flags,*includes(ROOT),ROOT/'tests/native_eud_save99.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',binary])
            if sources()!=before:raise ValueError('Candidate sources changed during compilation')
            recorded.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(binary)),indent=2)+'\n')
        for n,name in names.items():
            run('baseline'+str(n)+'-export',[out/name,data,ordinary,out/('source'+str(n)+'.save')])
            run('baseline'+str(n)+'-eud-export',[out/name,data,out/'eud-save95.scx',out/('eud'+str(n)+'.save')])
        for kind,fixture in [('source',ordinary),('eud',out/'eud-save95.scx')]:
            run('baseline98-'+kind+'-replay',[out/'legacy98',data,fixture,out/(kind+'98.rep'),'replay'])
        run('native',[binary,data,ordinary,out/'eud-save95.scx',*[out/(kind+str(n)+'.save')for n in range(95,99)for kind in('source','eud')],out/'source98.rep',out/'eud98.rep',out/'eud-colors99.scx'])
        complete=True
    finally:
        stable=sources()==before;old_stable={n:old.sources(root)==old_before[n]for n,root in baselines.items()}
        input_stable=all(sha(path)==digest for path,digest in inputs.items())
        report=dict(build=99,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=complete and stable and all(old_stable.values())and input_stable,
            complete=complete,sourcesUnchangedDuringRun=stable,originalArchivesUnchanged=input_stable,sourceSha256=before,inputSha256=inputs,
            buildSkipped=a.skip_build,reusedImmutableExporters=reused,commands=commands,results=results,
            artifactSha256={p.name:sha(p)for p in out.iterdir()if p.is_file()and not p.name.endswith('.log')},
            scope='Authored COLR22 preserves header/live/save/replay identity on both timing profiles, including480 live movement frames,320 saved-continuation frames and1440 exact replay-viewpoint frames; UMS255 admits while256/UINT32_MAX and ordinary16/22 reject atomically. Genuine schema8/9/10/11 migration into12;240-frame independent98 ordinary/EUD saved-world continuation including original25-byte host and live raw animation cursors/extent; genuine98 ordinary/EUD replays self-verified720frames on98 then explicitly rejected by99 with clear version errors and unchanged live state; legacy timing contract migration and framezero restore; retained memory/DAT/graphics/button/AI/terrain/input validation and exact replay.',
            limitations=['Schema8/9 ordinary fixtures were already ended; they establish ended-state migration only. Their EUD fixtures and schema10/11 ordinary/EUD fixtures advance240 actual frames.','Older native replays require their matching engine build; original98 replay self-checks are fixture provenance, not99 playback compatibility.','Native host verification with caller-owned original assets, not a physical Android test.'])
        for n in range(95,99):
            report['untouched'+str(n)+'BaselineUnchanged']=old_stable[n]
            report['baseline'+str(n)+'SourceSha256']=old_before[n]
        a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
