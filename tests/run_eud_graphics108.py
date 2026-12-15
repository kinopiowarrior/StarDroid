#!/usr/bin/env python3
"""Verify native sprite hit consumers, render parity and retained saves/replays."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def snapshot():
    paths=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native').rglob('*.h')),
           *sorted((ROOT/'native').rglob('*.cpp')),Path(__file__),ROOT/'tests/native_eud_image105.cpp',ROOT/'tests/native_eud_graphics108.cpp',ROOT/'tests/run_eud_image105.py',ROOT/'tests/native_eud_ai96.cpp',ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java',
           ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/create_eud_image105.py',ROOT/'tests/create_eud_replay100.py',ROOT/'tests/create_eud_save95.py',ROOT/'tests/create_eud_chat101.py',ROOT/'tests/create_eud_vm95.py',ROOT/'tests/create_ums_fixtures89.py',
           ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'vendor/libsmacker/smacker.c',ROOT/'vendor/libsmacker/smacker.h']
    # Include embedded vendor C sources and all local C/C++ headers.
    paths.extend(p for folder in ('native','native-engine','vendor') for p in (ROOT/folder).rglob('*')
                 if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl'))
    return {str(p.relative_to(ROOT)):sha(p) for p in paths}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/graphics108')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-graphics108.json')
    p.add_argument('--compile-lock',type=Path,default=ROOT/'build-native/compile108.lock')
    p.add_argument('--expected-engine',type=int,default=108);p.add_argument('--skip-build',action='store_true');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
    before=snapshot();inputs={str((a.data/n).resolve()):sha(a.data/n) for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
    exe=out/'native-eud-graphics108';fixtures=out/'fixtures';steps=[]
    # Reuse unchanged historical helpers without their standalone main; the
    # original test file and this adapter producer are in the source receipt.
    adapter=out/'image105_retained108.h'
    historical=(ROOT/'tests/native_eud_image105.cpp').read_text()
    adapter.write_text(historical[:historical.index('int main(int argc,')])
    generated={str(adapter):sha(adapter)}
    binary_receipt=exe.with_suffix('.sources.json')
    if a.skip_build:
        prior=json.loads(binary_receipt.read_text())
        if prior.get('sourceSha256')!=before or prior.get('binarySha256')!=sha(exe) or prior.get('adapterSha256')!=sha(adapter):
            raise RuntimeError('Native binary does not match current source inputs')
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
    okay=run('fixtures',[os.environ.get('PYTHON','python3'),ROOT/'tests/create_eud_image105.py','--output-dir',fixtures])
    fixture_hashes={str(path):sha(path)for path in sorted(fixtures.glob('*.scx'))}
    generated.update(fixture_hashes);inputs.update(fixture_hashes)
    if okay and not a.skip_build:okay=run('build-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
    if okay and not a.skip_build:okay=run('build-native',['flock',a.compile_lock,'g++','-std=c++17','-O0','-g0','-rdynamic','-pthread',
        '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')],
        '-I'+str(ROOT/'tests'),'-I'+str(out),ROOT/'tests/native_eud_graphics108.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
    binary=sha(exe) if exe.exists() else None
    if okay and not a.skip_build:
        binary_receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=binary,adapterSha256=sha(adapter)),indent=2)+'\n')
    if okay:okay=run('graphics108',[exe,a.data.resolve(),fixtures],300)
    stable=before==snapshot() and (not binary or binary==sha(exe));unchanged=all(sha(p)==v for p,v in inputs.items())and all(sha(p)==v for p,v in generated.items())
    tested=next((step['summary']['engineVersion'] for step in steps if 'summary' in step and 'engineVersion' in step['summary']),None)
    report=dict(build=108,testedBuild=tested,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged and tested==a.expected_engine,expectedEngine=a.expected_engine,
        sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,sourceSha256=before,inputSha256=inputs,generatedInputSha256=generated,
        binaryPath=str(exe),binarySha256=binary,buildSkipped=a.skip_build,fixtureSha256=fixture_hashes,steps=steps,
        limits=['Corrects two declared-frame hit-test consumers; nonempty undeclared data words remain unproven resident pointers and are rejected.',
                'Uses actual imported Marine declared frames, independent synthetic row references and retained105 CC0 scenes; no new map pass is claimed.',
                'No physical Android test is implied.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
