#!/usr/bin/env python3
"""Verify pinned upstream compact-table producer layouts through the real EUD VM."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def snapshot():
    paths=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native').rglob('*.h')),
           *sorted((ROOT/'native').rglob('*.cpp')),Path(__file__),ROOT/'tests/native_eud_producer101.cpp',
           ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/create_eud_producer101.py',ROOT/'tests/create_eud_vm95.py',ROOT/'tests/create_ums_fixtures89.py',
           ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'tests/fixtures/eudplib101/jumptable.py',ROOT/'tests/fixtures/eudplib101/LICENSE',ROOT/'vendor/libsmacker/smacker.c',ROOT/'vendor/libsmacker/smacker.h']
    return {str(p.relative_to(ROOT)):sha(p) for p in paths}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-producer102')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-producer102.json')
    p.add_argument('--skip-build',action='store_true');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    before=snapshot();inputs={str((a.data/n).resolve()):sha(a.data/n) for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
    exe=out/'native-eud-producer102';fixtures=out/'fixtures';steps=[]
    binary_receipt=exe.with_suffix('.sources.json')
    if a.skip_build:
        prior=json.loads(binary_receipt.read_text())
        if prior.get('sourceSha256')!=before or prior.get('binarySha256')!=sha(exe):
            raise RuntimeError('Producer binary does not match current source inputs')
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
    okay=run('fixtures',[os.environ.get('PYTHON','python3'),ROOT/'tests/create_eud_producer101.py','--output-dir',fixtures])
    fixture_rows=json.loads((fixtures/'fixtures.json').read_text()) if okay else []
    fixture_hashes={str((fixtures/row['file']).resolve()):row['sha256'] for row in fixture_rows}
    if okay:okay=all(sha(path)==digest for path,digest in fixture_hashes.items())
    if okay and not a.skip_build:okay=run('build-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
    if okay and not a.skip_build:okay=run('build-native',['g++','-std=c++17','-O1','-g1','-rdynamic','-pthread',
        '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')],
        ROOT/'tests/native_eud_producer101.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
    binary=sha(exe) if exe.exists() else None
    if okay and not a.skip_build:
        binary_receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=binary),indent=2)+'\n')
    if okay:okay=run('producer',[exe,a.data.resolve(),fixtures],300)
    stable=before==snapshot() and (not binary or binary==sha(exe));unchanged=all(sha(p)==v for p,v in inputs.items())
    fixture_stable=bool(fixture_hashes) and all(sha(p)==v for p,v in fixture_hashes.items())
    report=dict(build=102,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged and fixture_stable,
        sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,sourceSha256=before,inputSha256=inputs,
        binarySha256=binary,buildSkipped=a.skip_build,steps=steps,fixtures=fixture_rows,
        fixtureSha256=fixture_hashes,fixturesUnchangedDuringRun=fixture_stable,
        limits=['Audited upstream WritePayload only; no full compiler package was installed or executed.',
                'Original authored regression scene, not a claim of a complete community-map playthrough.',
                'No physical Android test is implied.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed'] else 1

# Candidate102 retains prior assertions and records all transitive native inputs.
from retained_sources102 import augment_sources102
_historical_snapshot102=snapshot
def snapshot(*args,**kwargs):
    return augment_sources102(ROOT,_historical_snapshot102(*args,**kwargs),__file__)

if __name__=='__main__':raise SystemExit(main())
