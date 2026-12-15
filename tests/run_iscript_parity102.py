#!/usr/bin/env python3
"""Compare compiled and raw execution of unchanged imported iscript bytecode."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, re, subprocess, sys, time
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def snapshot():
    files=[p for folder in ('native','native-engine','vendor') for p in(ROOT/folder).rglob('*')
           if p.is_file()and p.suffix in('.cpp','.h','.c','.hpp')]
    files += [Path(__file__),*[ROOT/'tests'/name for name in ('native_iscript_parity98.cpp','native_ums_integration89.cpp','create_ums_fixtures89.py')]]
    return {p.relative_to(ROOT).as_posix():sha(p)for p in sorted(set(files))}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/iscript-parity102')
    p.add_argument('--report',type=Path,default=ROOT/'validation/iscript-parity102.json')
    p.add_argument('--skip-build',action='store_true')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);data=a.data.resolve()
    binary=out/'native-iscript-parity102';build_receipt=out/'binary-inputs101.json'
    before=snapshot();inputs={str((data/name).resolve()):sha(data/name)for name in('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
    results=[];complete=False
    def run(name,command,timeout=900):
        command=list(map(str,command));started=time.monotonic()
        try:
            result=subprocess.run(command,cwd=ROOT,capture_output=True,text=True,timeout=timeout)
            code,output=result.returncode,result.stdout+result.stderr
        except subprocess.TimeoutExpired as exc:
            decode=lambda value:value.decode('utf-8','replace')if isinstance(value,bytes)else(value or'')
            code,output=-1,decode(exc.stdout)+decode(exc.stderr)+'\nTIMEOUT\n'
        log=out/(name+'.log');log.write_text(output)
        row=dict(name=name,passed=code==0,exitCode=code,seconds=round(time.monotonic()-started,3),command=command,
                 log=str(log),logSha256=sha(log),output=output)
        for line in output.splitlines():
            if line.startswith('RESULT '):row['summary']=json.loads(line[7:])
        results.append(row);print(('PASS 'if code==0 else'FAIL ')+name,flush=True)
        if code:raise RuntimeError(output[-10000:])
    try:
        run('fixtures',[sys.executable,ROOT/'tests/create_ums_fixtures89.py','--output-dir',out/'fixtures'])
        inputs.update({str(path):sha(path)for path in sorted((out/'fixtures').glob('*.scx'))})
        if a.skip_build:
            recorded=json.loads(build_receipt.read_text())
            if recorded['sourceSha256']!=before or recorded['binarySha256']!=sha(binary):raise RuntimeError('Binary does not match current frozen inputs')
        else:
            run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
            run('compile',[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-pthread','-rdynamic',
                 '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
                 *['-I'+str(ROOT/'native-engine'/part)for part in('','ui','web')],
                 ROOT/'tests/native_iscript_parity98.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',binary])
            if snapshot()!=before:raise RuntimeError('Production changed during compilation')
            build_receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(binary)),indent=2)+'\n')
        run('parity',[binary,data,out/'fixtures']);complete=True
    finally:
        stable=snapshot()==before;unchanged=all(sha(path)==value for path,value in inputs.items())
        report=dict(build=102,passed=complete and stable and unchanged and all(row['passed']for row in results),complete=complete,
                    sourceSha256=before,inputSha256=inputs,sourcesUnchangedDuringRun=stable,inputsUnchangedDuringRun=unchanged,
                    binarySha256=sha(binary)if binary.exists()else None,results=results,buildSkipped=a.skip_build,
                    createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                    scope='Unchanged imported bytecode: normalized complete-world parity between compiled and raw execution during ordinary UMS movement, delayed spawns, five enemy waves and real combat/deaths.',
                    limitations=['Live images are converted before each tick; new-image raw Init and custom modified bytecode are tested separately.',
                                 'Cursor representation is normalized on a deep copy only; this is native host verification, not physical Android testing.'])
        a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed']else 1

# Candidate102 retains prior assertions and records all transitive native inputs.
from retained_sources102 import augment_sources102
_historical_snapshot102=snapshot
def snapshot(*args,**kwargs):
    return augment_sources102(ROOT,_historical_snapshot102(*args,**kwargs),__file__)

if __name__=='__main__':raise SystemExit(main())
