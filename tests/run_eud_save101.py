#!/usr/bin/env python3
"""Verify current schema against genuine immutable95..100 saves and100 replay rejection."""
from pathlib import Path
import argparse, datetime, hashlib, importlib.util, json, os, shutil, subprocess, sys

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('save100', ROOT/'tests/run_eud_save100.py')
old = importlib.util.module_from_spec(spec); spec.loader.exec_module(old)

def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def sources():
    result = old.sources()
    for name in ('run_eud_save101.py', 'native_eud_save101.cpp', 'native_eud_save101_base.cpp',
                 'native_eud101_legacy.cpp', 'eud101_legacy_digest.h'):
        result['tests/'+name] = sha(ROOT/'tests'/name)
    return result

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', required=True, type=Path)
    for version in range(95,101):
        parser.add_argument('--baseline'+str(version), type=Path,
            default=ROOT.parent/('StarDroid-1.1.1-UMS-test'+str(version)))
    parser.add_argument('--output', type=Path, default=ROOT/'build-native/eud-save101')
    parser.add_argument('--report', type=Path, default=ROOT/'validation/eud-save101.json')
    parser.add_argument('--baseline-cache', type=Path, help='Verified prior100 run directory with95..99 exporters.')
    parser.add_argument('--baseline-receipt', type=Path)
    parser.add_argument('--baseline100-cache', type=Path)
    parser.add_argument('--baseline100-receipt', type=Path)
    parser.add_argument('--exporter-only', action='store_true', help='Build an immutable100 exporter/cache receipt without candidate compilation.')
    parser.add_argument('--skip-build', action='store_true')
    args = parser.parse_args(); out=args.output.resolve(); out.mkdir(parents=True, exist_ok=True)
    baselines={n:getattr(args,'baseline'+str(n)).resolve() for n in range(95,101)}
    baseline_sources={n:old.old.old.sources(root) for n,root in baselines.items()}
    data=args.data.resolve(); ordinary=ROOT/'app/src/main/assets/native/weave.scx'
    inputs={str(path):sha(path) for path in [*[data/name for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],ordinary]}
    before=sources(); results=[]; commands=[]; complete=False; reused=[]; copied=set()
    flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
    includes=lambda root:['-I'+str(root/'native-engine'/part) for part in ('','ui','web')]
    def run(name, command, timeout=1200):
        command=list(map(str,command)); commands.append(command)
        exe=Path(command[0])
        if exe.is_file() and not os.access(exe,os.X_OK):exe.chmod(exe.stat().st_mode|0o111)
        try:
            result=subprocess.run(command,cwd=ROOT,text=True,capture_output=True,timeout=timeout)
            code,output=result.returncode,result.stdout+result.stderr
        except subprocess.TimeoutExpired as error:
            decode=lambda value:value.decode('utf-8','replace') if isinstance(value,bytes) else value or ''
            code,output=-1,decode(error.stdout)+decode(error.stderr)+'\nFAIL timeout\n'
        log=out/(name+'.log');log.write_text(output)
        results.append(dict(name=name,passed=code==0,exitCode=code,log=str(log),logSha256=sha(log),
            summary=[line for line in output.splitlines() if line.startswith(('PASS','FAIL'))]))
        print(('PASS ' if code==0 else 'FAIL ')+name,flush=True)
        if code:raise RuntimeError(output[-12000:])
    def build_legacy100():
        root=baselines[100]
        run('baseline100-build',['g++',*flags,*includes(root),
            '-DSTARDROID_BASELINE_RUNTIME="'+str(root/'native/runtime.cpp')+'"',
            ROOT/'tests/native_eud101_legacy.cpp',root/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'legacy100'])
        unchanged=old.old.old.sources(root)==baseline_sources[100]
        if not unchanged:raise ValueError('Immutable100 source changed while compiling')
        receipt=dict(passed=True,baselineSourceSha256=baseline_sources[100],
            sourceSha256={str(ROOT/'tests'/name):sha(ROOT/'tests'/name) for name in ('native_eud101_legacy.cpp','eud101_legacy_digest.h')},
            binarySha256=sha(out/'legacy100'),command=commands[-1])
        (out/'legacy100-receipt.json').write_text(json.dumps(receipt,indent=2)+'\n')
    if args.exporter_only:
        run('smacker-build',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        build_legacy100();return 0
    try:
        run('fixture',[sys.executable,ROOT/'tests/create_eud_save95.py',out/'eud-save95.scx'])
        run('color-fixture',[sys.executable,ROOT/'tests/create_eud_colors99.py',out/'eud-colors99.scx'])
        if bool(args.baseline_cache)!=bool(args.baseline_receipt):raise ValueError('Provide prior cache and receipt together')
        if args.baseline_cache:
            receipt=json.loads(args.baseline_receipt.read_text());cache=args.baseline_cache.resolve()
            if not receipt.get('passed'):raise ValueError('Prior exporter run did not pass')
            for n in range(95,100):
                if not receipt.get('untouched'+str(n)+'BaselineUnchanged') or receipt.get('baseline'+str(n)+'SourceSha256')!=baseline_sources[n]:
                    raise ValueError('Immutable baseline differs: '+str(n))
            canonical=lambda table:{Path(path).name:digest for path,digest in table.items()}
            if len(canonical(inputs))!=len(inputs) or canonical(receipt.get('inputSha256',{}))!=canonical(inputs) or not receipt.get('originalArchivesUnchanged'):
                raise ValueError('Prior exporter input differs')
            for name in ('native_eud96_legacy.cpp','native_eud97_legacy.cpp','native_eud98_legacy.cpp','native_eud99_legacy.cpp',
                         'eud97_legacy_digest.h','eud98_legacy_digest.h','eud99_legacy_digest.h','native_eud100_legacy.cpp','eud100_legacy_digest.h'):
                if receipt.get('sourceSha256',{}).get('tests/'+name)!=sha(ROOT/'tests'/name):raise ValueError('Exporter source differs: '+name)
            for name in ('legacy','legacy96','legacy97','legacy98','legacy99'):
                if receipt.get('artifactSha256',{}).get(name)!=sha(cache/name):raise ValueError('Exporter binary differs: '+name)
                shutil.copy2(cache/name,out/name);copied.add(name)
            if receipt.get('artifactSha256',{}).get('eud-save95.scx')!=sha(out/'eud-save95.scx'):raise ValueError('EUD fixture differs')
            reused.append(dict(generations=[95,96,97,98,99],receipt=str(args.baseline_receipt.resolve()),
                receiptSha256=sha(args.baseline_receipt),allSourcesAndInputsVerified=True,oldSavesFreshlyExported=True))
        if bool(args.baseline100_cache)!=bool(args.baseline100_receipt):raise ValueError('Provide100 cache and receipt together')
        if args.baseline100_cache:
            receipt=json.loads(args.baseline100_receipt.read_text());cache=args.baseline100_cache.resolve()
            if not receipt.get('passed') or receipt.get('baselineSourceSha256')!=baseline_sources[100]:raise ValueError('Immutable100 differs')
            expected={str(ROOT/'tests'/name):sha(ROOT/'tests'/name) for name in ('native_eud101_legacy.cpp','eud101_legacy_digest.h')}
            if receipt.get('sourceSha256')!=expected:raise ValueError('Immutable100 exporter sources differ')
            if receipt.get('binarySha256')!=sha(cache/'legacy100'):raise ValueError('Immutable100 exporter binary differs')
            shutil.copy2(cache/'legacy100',out/'legacy100');copied.add('legacy100')
            reused.append(dict(generations=[100],receipt=str(args.baseline100_receipt.resolve()),
                receiptSha256=sha(args.baseline100_receipt),allSourcesVerified=True,oldSavesFreshlyExported=True))
        run('smacker-build',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        names={95:'legacy',96:'legacy96',97:'legacy97',98:'legacy98'}
        for n,name in names.items():
            if name in copied:continue
            root=baselines[n]
            run('baseline'+str(n)+'-build',['g++',*flags,*includes(root),'-DSTARDROID_BASELINE_RUNTIME="'+str(root/'native/runtime.cpp')+'"',
                ROOT/('tests/native_eud'+str(n+1)+'_legacy.cpp'),root/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/name])
        if 'legacy99' not in copied:
            root=baselines[99]
            run('baseline99-build',['g++',*flags,*includes(root),'-DSTARDROID_BASELINE_RUNTIME=\"'+str(root/'native/runtime.cpp')+'\"',ROOT/'tests/native_eud100_legacy.cpp',root/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'legacy99'])
        if 'legacy100' not in copied:build_legacy100()
        binary=out/'current';recorded=out/'candidate-inputs101.json'
        if args.skip_build:
            proof=json.loads(recorded.read_text())
            if proof.get('sourceSha256')!=before or proof.get('binarySha256')!=sha(binary):raise ValueError('Candidate does not match current sources')
        else:
            run('candidate-build',['g++',*flags,*includes(ROOT),ROOT/'tests/native_eud_save101.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',binary])
            if sources()!=before:raise ValueError('Sources changed during compilation')
            recorded.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(binary)),indent=2)+'\n')
        for n,name in names.items():
            for kind,fixture in [('source',ordinary),('eud',out/'eud-save95.scx')]:
                run('baseline'+str(n)+'-'+kind+'-export',[out/name,data,fixture,out/(kind+str(n)+'.save')])
        for kind,fixture in [('source',ordinary),('eud',out/'eud-save95.scx')]:
            run('baseline98-'+kind+'-replay',[out/'legacy98',data,fixture,out/(kind+'98.rep'),'replay'])
        extra=[];replays=[]
        for kind,fixture,profile in [('source',ordinary,0),('classic',out/'eud-save95.scx',1),('modern',out/'eud-save95.scx',2)]:
            path=out/(kind+'99.save');replay=out/(kind+'99.rep');extra.append(path);replays.append(replay)
            run('baseline99-'+kind+'-export',[out/'legacy99',data,fixture,path,profile])
            run('baseline99-'+kind+'-replay',[out/'legacy99',data,fixture,replay,profile,'replay'])
        extra100=[];replays100=[]
        for kind,fixture,profile in [('source',ordinary,0),('classic',out/'eud-save95.scx',1),('modern',out/'eud-save95.scx',2)]:
            path=out/(kind+'100.save');replay=out/(kind+'100.rep');extra100.append(path);replays100.append(replay)
            run('baseline100-'+kind+'-export',[out/'legacy100',data,fixture,path,profile])
            run('baseline100-'+kind+'-replay',[out/'legacy100',data,fixture,replay,profile,'replay'])
        run('native',[binary,data,ordinary,out/'eud-save95.scx',
            *[out/(kind+str(n)+'.save') for n in range(95,99) for kind in ('source','eud')],
            out/'source98.rep',out/'eud98.rep',out/'eud-colors99.scx',*extra,*replays,*extra100,*replays100])
        complete=True
    finally:
        stable=sources()==before;baseline_stable={n:old.old.old.sources(root)==baseline_sources[n] for n,root in baselines.items()}
        input_stable=all(sha(path)==digest for path,digest in inputs.items())
        report=dict(build=101,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
            passed=complete and stable and all(baseline_stable.values()) and input_stable,complete=complete,
            sourcesUnchangedDuringRun=stable,originalArchivesUnchanged=input_stable,sourceSha256=before,inputSha256=inputs,
            buildSkipped=args.skip_build,outputDirectory=str(out),reusedImmutableExporters=reused,commands=commands,results=results,
            artifactSha256={path.name:sha(path) for path in out.iterdir() if path.is_file() and not path.name.endswith('.log')},
            scope='Genuine95..100 saved-world migration, including100 ordinary/Classic/Modern snapshots with complete schema13 comparison for240 actual continuation frames each, old timing/host/raw-animation/terrain/memory state and active/dormant independent-flingy motion. Genuine100 recordings self-replay720 frames per mode before101 verifies friendly atomic rejection; earlier99/98 replay rejection and all retained save/admission/color checks remain covered.',
            limitations=['Schema8/9 ordinary fixtures were already ended; these establish ended-state migration only.',
                'Old native replays require their matching engine. Original100 self-parity establishes fixture provenance, not101 playback compatibility.',
                'Native host verification with caller-owned original assets; no physical Android test.'])
        for n in range(95,101):
            report['untouched'+str(n)+'BaselineUnchanged']=baseline_stable[n]
            report['baseline'+str(n)+'SourceSha256']=baseline_sources[n]
        args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed'] else 1

if __name__=='__main__':raise SystemExit(main())
