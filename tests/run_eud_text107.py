#!/usr/bin/env python3
"""Verify native text selection, operand widths, PCM routing and exact save/replay."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def snapshot():
    paths=[Path(__file__),*[ROOT/'tests'/n for n in ('native_eud_text107.cpp','native_eud_text_probe106.cpp','native_ums_integration89.cpp','create_eud_text106.py','create_audio_flow102.py','create_eud_archive101.py','create_eud_vm95.py','create_ums_fixtures89.py')],ROOT/'scripts/rebuild_mission_mpq.py']
    # Include embedded vendor C sources and all local C/C++ headers.
    paths.extend(p for folder in ('native','native-engine','vendor') for p in (ROOT/folder).rglob('*')
                 if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl'))
    return {str(p.relative_to(ROOT)):sha(p) for p in paths}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/text-native107')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-text-native107.json')
    p.add_argument('--compile-lock',type=Path,default=ROOT/'build-native/compile107.lock')
    p.add_argument('--legacy-source',type=Path,required=True);p.add_argument('--original-map',type=Path,required=True);p.add_argument('--skip-build',action='store_true');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
    before=snapshot();legacy=a.legacy_source.resolve();legacy_files={str(p):sha(p)for folder in ('native','native-engine','vendor')for p in (legacy/folder).rglob('*')if p.is_file()and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl')};legacy_files[str(legacy/'tests/native_ums_integration89.cpp')]=sha(legacy/'tests/native_ums_integration89.cpp');inputs={str((a.data/n).resolve()):sha(a.data/n) for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
    inputs[str(a.original_map.resolve())]=sha(a.original_map);exe=out/'native-eud-text107';fixtures=out/'fixtures';steps=[]
    binary_receipt=exe.with_suffix('.sources.json')
    if a.skip_build:
        prior=json.loads(binary_receipt.read_text())
        if prior.get('sourceSha256')!=before or prior.get('binarySha256')!=sha(exe):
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
    okay=run('fixtures',[os.environ.get('PYTHON','python3'),ROOT/'tests/create_eud_text106.py','--output-dir',fixtures])
    fixture_hashes={str(path):sha(path)for path in sorted(fixtures.glob('*.scx'))}
    if okay and not a.skip_build:okay=run('build-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
    if okay and not a.skip_build:okay=run('build-native',['flock',a.compile_lock,'g++','-std=c++17','-O0','-g0','-rdynamic','-pthread',
        '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')],
        ROOT/'tests/native_eud_text107.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
    binary=sha(exe) if exe.exists() else None
    if okay and not a.skip_build:
        binary_receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=binary),indent=2)+'\n')
    if okay:
        olddriver=out/'old105-writer.cpp';olddriver.write_text((ROOT/'tests/native_eud_text_probe106.cpp').read_text().replace('#include "native_ums_integration89.cpp"','#include "'+str(legacy/'tests/native_ums_integration89.cpp')+'"'))
        oldexe=out/'old105-writer'
        oldreceipt=out/'old105-writer.sources.json';oldinputs=dict(legacy_files);oldinputs['driverSha256']=sha(olddriver)
        reusable=False
        if oldreceipt.exists()and oldexe.exists():
            prior=json.loads(oldreceipt.read_text());reusable=prior.get('sourceSha256')==oldinputs and prior.get('binarySha256')==sha(oldexe)
        if reusable:
            steps.append(dict(name='build-105-writer',passed=True,exitCode=0,buildReused=True,binarySha256=sha(oldexe)))
        else:
            okay=run('build-105-writer',['flock',a.compile_lock,'g++','-std=c++17','-O0','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(legacy/'native-engine'/s)for s in ('','ui','web')],olddriver,legacy/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',oldexe])
            if okay:oldreceipt.write_text(json.dumps(dict(sourceSha256=oldinputs,binarySha256=sha(oldexe)),indent=2)+'\n')
        if okay:okay=run('genuine105-affected-save',[oldexe,a.data.resolve(),a.original_map.resolve(),'0',out/'single-dark105.save'],180)
        if okay:okay=run('genuine105-unaffected-save',[oldexe,a.data.resolve(),fixtures/'classic-valid.scx','0',out/'unaffected105.save'],180)
    if okay:okay=run('text-native107',[exe,a.data.resolve(),fixtures,a.original_map.resolve(),out],600)
    stable=before==snapshot() and (not binary or binary==sha(exe));unchanged=all(sha(p)==v for p,v in legacy_files.items())and all(sha(p)==v for p,v in inputs.items())and all(sha(p)==v for p,v in fixture_hashes.items())
    report=dict(build=107,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged,
        sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,sourceSha256=before,inputSha256=inputs,
        legacy105SourceSha256=legacy_files,legacy105BinarySha256=sha(oldexe)if 'oldexe'in locals()and oldexe.exists()else None,genuine105SaveSha256={p.name:sha(p)for p in out.glob('*105.save')},binarySha256=binary,buildSkipped=a.skip_build,fixtureSha256=fixture_hashes,steps=steps,
        limits=['Visibility is verified separately through production Java text consumers and renderer/font pixels; this gate verifies canonical text bytes and actual native PCM.',
                'Genuine delivered105 saves with the incomplete old STR allocation are rejected atomically; fresh matches are required only for those affected saves.',
                'No physical Android test is implied.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
