#!/usr/bin/env python3
"""Bind bounded64 resource/AI consumer tests to exact sources and caller assets."""
import argparse,hashlib,json,pathlib,re,subprocess,time
ROOT=pathlib.Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def sources():
    paths=[p for root in ('native-engine','native','vendor') for p in (ROOT/root).rglob('*') if p.is_file() and p.suffix in ('.h','.hpp','.c','.cc','.cpp','.cxx','.inc','.ipp','.inl')]
    paths += [ROOT/'tests/native_eud_wireframe109.cpp',ROOT/'tests/create_eud_wireframe109.py',ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/create_eud_vm95.py',ROOT/'tests/create_ums_fixtures89.py',ROOT/'tests/eud_universe109_references.json',ROOT/'scripts/rebuild_mission_mpq.py',pathlib.Path(__file__).resolve()]
    return {str(p.relative_to(ROOT)):sha(p) for p in sorted(set(paths))}
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--data',type=pathlib.Path,required=True);ap.add_argument('--universe',type=pathlib.Path);ap.add_argument('--out',type=pathlib.Path,required=True);ap.add_argument('--exe',type=pathlib.Path);ap.add_argument('--skip-build',action='store_true');ap.add_argument('--compile-lock',type=pathlib.Path);ap.add_argument('--expected-engine',type=int,default=109);a=ap.parse_args()
    out=a.out.resolve();out.mkdir(parents=True,exist_ok=True);fixtures=out/'fixtures';exe=a.exe.resolve() if a.exe else out/'native-eud-wireframe109';before=sources();steps=[]
    inputs={str(p.resolve()):sha(p) for p in [*[a.data/name for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],*([a.universe]if a.universe else [])]}
    def run(name,cmd,timeout=900):
        start=time.monotonic();r=subprocess.run(list(map(str,cmd)),cwd=ROOT,capture_output=True,text=True,timeout=timeout);(out/(name+'.log')).write_text(r.stdout+r.stderr);steps.append({'name':name,'command':list(map(str,cmd)),'exitCode':r.returncode,'seconds':time.monotonic()-start});return r
    receipt=exe.with_suffix('.sources.json');okay=True
    if a.skip_build:
        prior=json.loads(receipt.read_text());okay=exe.is_file() and prior.get('sourceSha256')==before and prior.get('binarySha256')==sha(exe)
        if not okay:raise RuntimeError('Skip-build binary or source receipt differs from current sources')
    else:
        okay=run('build-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']).returncode==0
        command=['g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')],ROOT/'tests/native_eud_wireframe109.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe]
        if a.compile_lock:command=['flock',str(a.compile_lock),*command]
        if okay:okay=run('build',command).returncode==0
        if okay and sources()!=before:raise RuntimeError('Sources changed during build')
        if okay:receipt.write_text(json.dumps({'sourceSha256':before,'binarySha256':sha(exe)},indent=2)+'\n')
    binary=sha(exe) if exe.exists() else None
    if okay:okay=run('create-inert',['python3',ROOT/'tests/create_eud_wireframe109.py','--output-dir',fixtures]).returncode==0
    if okay:okay=run('export-metadata',[exe,a.data.resolve(),fixtures/'wireframe109-inert.scx','export',out/'headers109.json']).returncode==0
    if okay:okay=run('create-authored',['python3',ROOT/'tests/create_eud_wireframe109.py','--output-dir',fixtures,'--headers',out/'headers109.json']).returncode==0
    generated={str(p.resolve()):sha(p) for p in [*fixtures.glob('*'),out/'headers109.json'] if p.is_file()} if okay else {}
    result=run('wireframe-ai',[exe,a.data.resolve(),fixtures/'wireframe109-inert.scx','test',fixtures/'wireframe109-authored.scx'],240) if okay else None
    def parse(result):
        if not result:return None
        matches=re.findall(r'^RESULT (\{.+\})$',result.stdout,re.M)
        return json.loads(matches[-1]) if result.returncode==0 and matches else None
    focused=parse(result);original=None
    if focused and a.universe:original=parse(run('universe',[exe,a.data.resolve(),a.universe.resolve(),'universe',out/'universe109'],900))
    stable=sources()==before;unchanged=all(sha(pathlib.Path(p))==h for p,h in inputs.items())
    generated_unchanged=all(sha(pathlib.Path(p))==h for p,h in generated.items())
    binary_unchanged=bool(binary and exe.exists() and sha(exe)==binary)
    actual_engine=focused.get('engineVersion') if focused else None
    engine_verified=bool(actual_engine==a.expected_engine and (not a.universe or original and original.get('engineVersion')==a.expected_engine))
    report={'build':actual_engine,'expectedEngineVersion':a.expected_engine,'engineVersionVerified':engine_verified,'passed':bool(focused and focused.get('passed') and (not a.universe or original and original.get('passed')) and stable and unchanged and generated_unchanged and binary_unchanged and engine_verified),'focused':focused,'originalUniverse':original,'sourceSha256':before,'binarySha256':binary,'binaryUnchangedDuringRun':binary_unchanged,'inputSha256':inputs,'sourcesUnchangedDuringRun':stable,'originalInputsUnchangedDuringRun':unchanged,'generatedInputSha256':generated,'generatedInputsUnchangedDuringRun':generated_unchanged,'steps':steps,'limits':['Explicit bounded eudplib64 virtual resource ABI; not full native SC:R pointer or graphics emulation.','InitialWireframe full copy is required before compact remaps; partial or malformed headers retain exact bytes and use the existing explicit raster fallback.','Original Universe run is bounded startup/control/save/replay coverage, not a full playthrough.','Caller-owned artwork and the original Universe map are not embedded in this fixture, source archive or APK. The unchanged original map remains in the separate compatibility map pack.']}
    (out/'report.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:report[k]for k in ('build','engineVersionVerified','passed','focused','originalUniverse')}));return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
