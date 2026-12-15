#!/usr/bin/env python3
"""Verify retained animation effects and mutable-bytecode semantics on engine101."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def snapshot():
    paths=[*sorted((ROOT/'vendor/libsmacker').glob('*.c')),*sorted((ROOT/'vendor/libsmacker').glob('*.h')),*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native').rglob('*.h')),
           *sorted((ROOT/'native').rglob('*.cpp')),Path(__file__),ROOT/'tests/native_eud_iscript101.cpp',ROOT/'tests/native_eud_iscript99.cpp',ROOT/'tests/native_eud_iscript98.cpp',ROOT/'tests/native_eud_ai96.cpp',
           ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/create_eud_ai96.py',ROOT/'tests/create_eud_iscript98.py',ROOT/'tests/create_eud_iscript100.py',ROOT/'tests/create_eud_vm95.py',ROOT/'tests/create_ums_fixtures89.py']
    return {str(p.relative_to(ROOT)):sha(p) for p in paths}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-iscript102')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-iscript102.json')
    p.add_argument('--skip-build',action='store_true');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    before=snapshot();inputs={str((a.data/n).resolve()):sha(a.data/n) for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
    exe=out/'native-eud-iscript102';build_receipt=out/'build-source.json';fixtures=out/'fixtures';steps=[]
    def run(name,command,timeout=900):
        command=list(map(str,command));start=time.monotonic()
        try:
            result=subprocess.run(command,cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout)
            code,text=result.returncode,result.stdout
        except subprocess.TimeoutExpired as e:
            code=-1;text=(e.stdout.decode('utf-8','replace') if isinstance(e.stdout,bytes) else e.stdout or '')+'\nTIMEOUT\n'
        log=out/(name+'.log');log.write_text(text);row=dict(name=name,command=command,exitCode=code,passed=code==0,seconds=round(time.monotonic()-start,3),log=log.name,logSha256=sha(log))
        for line in text.splitlines():
            if line.startswith('RESULT '):row['summary']=json.loads(line[7:])
        steps.append(row);print(name,'PASS' if code==0 else 'FAIL',flush=True)
        if code:print(text[-6000:],flush=True)
        return code==0
    if a.skip_build:
        previous=json.loads(build_receipt.read_text())
        if previous['sourceSha256']!=before or previous['binarySha256']!=sha(exe):raise ValueError('Skipped build does not match current native sources')
    okay=run('fixtures',[os.environ.get('PYTHON','python3'),ROOT/'tests/create_eud_ai96.py','--output-dir',fixtures])
    if okay:okay=run('mutable-fixtures',[os.environ.get('PYTHON','python3'),ROOT/'tests/create_eud_iscript98.py','--output-dir',fixtures])
    if okay:okay=run('standalone-fixtures',[os.environ.get('PYTHON','python3'),ROOT/'tests/create_eud_iscript100.py','--output-dir',fixtures])
    if okay:inputs.update({str(path.resolve()):sha(path) for path in sorted(fixtures.glob('*.scx'))})
    if okay and not a.skip_build:okay=run('build-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
    if okay and not a.skip_build:okay=run('build-native',['g++','-std=c++17','-O1','-g1','-rdynamic','-pthread',
        '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')],
        ROOT/'tests/native_eud_iscript101.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
    binary=sha(exe) if exe.exists() else None
    if okay and not a.skip_build:
        build_receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=binary),indent=2)+'\n')
    if okay:okay=run('iscript',[exe,a.data.resolve(),fixtures],300)
    stable=before==snapshot() and (not binary or binary==sha(exe));unchanged=all(sha(p)==v for p,v in inputs.items())
    report=dict(build=102,retainedSuiteBuild=100,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged,
        sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,sourceSha256=before,inputSha256=inputs,
        binarySha256=binary,buildSkipped=a.skip_build,steps=steps,
        limits=['The 69 recognized opcode handlers are an inventory, not complete EUD or authored-combination support.',
                'Standalone Init reentry, immediate main-image end during Death transition, and raw standalone-pool pointer access remain unsupported.',
                'Arbitrary x86 callbacks are not emulated; no physical Android test is implied.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed'] else 1

# Candidate102 retains prior assertions and records all transitive native inputs.
from retained_sources102 import augment_sources102
_historical_snapshot102=snapshot
def snapshot(*args,**kwargs):
    return augment_sources102(ROOT,_historical_snapshot102(*args,**kwargs),__file__)

if __name__=='__main__':raise SystemExit(main())
