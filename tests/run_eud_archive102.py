#!/usr/bin/env python3
"""Build and run native archive-list/resource/save/replay regression coverage."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def sources():
    files=list((ROOT/'native-engine').rglob('*.h'))+list((ROOT/'native').rglob('*.h'))+list((ROOT/'native').rglob('*.cpp'))
    files += [p for p in (ROOT/'vendor').rglob('*') if p.is_file() and p.suffix in ('.h','.c','.cpp')]
    files+=[ROOT/'tests'/name for name in ('native_eud_archive102.cpp','native_eud_camera95.cpp','native_ums_integration89.cpp','create_eud_archive101.py','create_ums_fixtures89.py')]
    files+=[ROOT/'scripts/rebuild_mission_mpq.py',Path(__file__)]
    return {p.relative_to(ROOT).as_posix():sha(p)for p in sorted(set(files))}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-archive-list102.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    binary=out/'native-eud-archive102';before=sources();steps=[];complete=False;generated={}
    inputs={str((a.data/name).resolve()):sha(a.data/name)for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
    def run(name,command):
        command=list(map(str,command));result=subprocess.run(command,cwd=ROOT,capture_output=True,text=True,timeout=1200)
        log=out/(name+'.log');log.write_text(result.stdout+result.stderr);print(name+': '+('PASS'if result.returncode==0 else 'FAIL')+' '+str(log),flush=True)
        if result.returncode:print(log.read_text()[-5000:],flush=True)
        steps.append(dict(name=name,passed=result.returncode==0,command=command,log=str(log),logSha256=sha(log),output=log.read_text().strip()))
        if result.returncode:raise RuntimeError(name+' failed')
    try:
        run('generate',['python3',ROOT/'tests/create_eud_archive101.py',out])
        generated={str(path):sha(path)for path in sorted([*out.glob('*.mpq'),*(out/name for name in ('eud-archive-search101.scx','eud-archive-invalid101.scx','eud-repulse-read101.scx'))])}
        run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        run('compile',[os.environ.get('CXX','g++'),'-std=c++17','-Wno-attributes','-O1','-g1','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
            *['-I'+str(ROOT/'native-engine'/name)for name in ('','ui','web')],ROOT/'tests/native_eud_archive102.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',binary])
        run('native',[binary,a.data.resolve(),out]);complete=True
    finally:
        stable=before==sources();input_stable=all(sha(path)==digest for path,digest in inputs.items());generated_stable=bool(generated)and all(sha(path)==digest for path,digest in generated.items());fixture=out/'eud-archive-search101.scx'
        report=dict(build=102,passed=complete and stable and input_stable and generated_stable,complete=complete,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
            sourcesUnchangedDuringRun=stable,inputsUnchangedDuringRun=input_stable,generatedInputsUnchangedDuringRun=generated_stable,sourceSha256=before,inputSha256=inputs,generatedInputSha256=generated,binary=str(binary),binarySha256=sha(binary)if binary.exists()else None,
            fixture=str(fixture),fixtureSha256=sha(fixture)if fixture.exists()else None,results=steps,
            fixtures=[dict(file=str(out/name),sha256=generated.get(str(out/name)))for name in ('eud-archive-search101.scx','eud-repulse-read101.scx')],
            limits=['Host native tests; not a physical Android test.','Registry covers the four map/Patch/Broo/Star archives opened by the scenario host.','Retail DLL was not executed; field/search behavior comes from pinned SCMLoader, Storm TSList and MPQDraft source references.'])
        a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return not report['passed']
if __name__=='__main__':raise SystemExit(main())
