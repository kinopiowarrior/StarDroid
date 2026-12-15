#!/usr/bin/env python3
"""Validate passive and bounded EUP admission, exact save/replay, and untouched93 save import."""
from pathlib import Path
import argparse,hashlib,json,os,subprocess,sys,datetime
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--baseline93',type=Path,required=True)
p.add_argument('--java-home',type=Path,required=True)
p.add_argument('--corpus-dir',type=Path,default=ROOT/'build-native/ums92-maps/maps')
p.add_argument('--skip-build',action='store_true')
p.add_argument('--output',type=Path,default=ROOT/'build-native/owners95')
p.add_argument('--report',type=Path,default=ROOT/'validation/owners95.json')
a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);fixtures=out/'fixtures';commands=[];results=[]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def hashes(base):
    files=[*list((base/'native').rglob('*.h')),*list((base/'native').rglob('*.cpp')),*list((base/'native-engine').rglob('*.h')),*list((base/'native-engine/web').glob('*.cpp'))]
    if base.resolve()==ROOT.resolve():
        files += [ROOT/'tests'/name for name in ['run_owners95.py','native_owners95.cpp','native_owners94_legacy.cpp','native_ums_integration89.cpp','create_owners94.py','create_ums_fixtures89.py','Owners95Test.java','create_owners95.py','create_eud_unit95.py']]
        files += [ROOT/'app/src/main/java/org/openbw/androidtest/NativeMapInfo.java',ROOT/'patches/native-owners94.patch']
    return {str(x.relative_to(base)):sha(x)for x in sorted(files)}
def run(name,command,timeout=900,expected=0,contains=None,env=None):
    commands.append(list(map(str,command)));exe=Path(command[0])
    if exe.is_file()and not os.access(exe,os.X_OK):exe.chmod(exe.stat().st_mode|0o111)
    r=subprocess.run(commands[-1],cwd=ROOT,capture_output=True,text=True,timeout=timeout,env=env);text=r.stdout+r.stderr
    (out/(name+'.log')).write_text(text)
    okay=r.returncode==expected and(contains is None or contains in text)
    results.append(dict(name=name,passed=okay,exitCode=r.returncode,log=str((out/(name+'.log')).relative_to(ROOT)),summary=[line for line in text.splitlines()if line.startswith(('PASS','RESULT','FAIL'))]))
    print(('PASS 'if okay else 'FAIL ')+name,flush=True)
    if not okay:raise RuntimeError(text[-6000:])
    return text
before=hashes(ROOT);baseline_before=hashes(a.baseline93)
inputs={};maps=[]
for ident in ['3zsxYgH3','zhDrgBd7','G4Dqc2dr']:
    path=next(a.corpus_dir.glob(ident+'-*')).resolve();maps.append(path);inputs[str(path)]=sha(path)
for name in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']:inputs[str(a.data.resolve()/name)]=sha(a.data/name)
complete=False
try:
    run('fixtures',[sys.executable,ROOT/'tests/create_owners95.py',fixtures])
    common=['-std=c++17','-O1','-g1','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
    def flags(base):return ['-I'+str(base/'native-engine'/n)for n in ('','ui','web')]
    if not a.skip_build:
        run('smacker-build',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        run('native-build',['g++',*common,*flags(ROOT),ROOT/'tests/native_owners95.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'owners'])
        run('legacy-build',['g++',*common,'-DSTARDROID_BASELINE_RUNTIME="'+str(a.baseline93.resolve()/'native/runtime.cpp')+'"',*flags(a.baseline93.resolve()),ROOT/'tests/native_owners94_legacy.cpp',a.baseline93/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'legacy'])
        run('integration-build',['g++',*common,*flags(ROOT),ROOT/'tests/native_ums_integration89.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'integration'])
        run('extract-build',['g++','-std=c++17','-O1','-I'+str(ROOT/'native-engine'),ROOT/'tests/native_mission_extract.cpp','-o',out/'extract'])
    run('legacy-export',[out/'legacy',a.data.resolve(),fixtures/'owners-legacy.scx',out/'schema6.save'])
    run('native',[out/'owners',a.data.resolve(),fixtures,*maps,out/'schema6.save'])
    for path in maps:run('extract-'+path.name.split('-')[0],[out/'extract',path,'staredit/scenario.chk',out/(path.name.split('-')[0]+'.chk')])
    for path in maps[:2]:run('actual-'+path.name.split('-')[0],[out/'integration',a.data.resolve(),'corpus',path,6000],env=dict(os.environ,UMS90_KEEP_HUMANS='1'))
    # Compiled EUD progression/save/replay is recorded by run_eud_maps95.py.
    java=out/'java';java.mkdir(exist_ok=True)
    run('metadata-build',[a.java_home/'bin/javac','--release','8','-d',java,ROOT/'app/src/main/java/org/openbw/androidtest/NativeMapInfo.java',ROOT/'tests/Owners95Test.java'])
    names=['passive','legacy','reject-armed','reject-memory','reject-live-powerup','reject-dying','pure-sprites']
    run('metadata',[a.java_home/'bin/java','-cp',java,'org.openbw.androidtest.Owners95Test',*[fixtures/('owners-'+name+'.chk')for name in names],*[out/(path.name.split('-')[0]+'.chk')for path in maps],fixtures/'owners-bounded-eup.chk',fixtures/'owners-reject-hallucinated.chk'])
    complete=True
finally:
    source_unchanged=before==hashes(ROOT);baseline_unchanged=baseline_before==hashes(a.baseline93)
    unchanged=all(sha(Path(path))==digest for path,digest in inputs.items())
    report=dict(build=95,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=complete and source_unchanged and baseline_unchanged and unchanged,complete=complete,sourcesUnchangedDuringRun=source_unchanged,untouched93BaselineUnchanged=baseline_unchanged,originalArchivesUnchanged=unchanged,sourceSha256=before,baseline93SourceSha256=baseline_before,inputSha256=inputs,buildSkipped=a.skip_build,commands=commands,results=results,binarySha256={name:sha(out/name)for name in ['owners','legacy','integration']if(out/name).is_file()},schema6FixtureSha256=sha(out/'schema6.save')if(out/'schema6.save').exists()else None,limits=['Only invincible powerups and invincible/disabled empty Bunker or Science Facility records use the passive neutral-color fallback.','Raw owner identity is excluded from ordinary player triggers until an actual ownership transfer.','General extended-owner color/memory overflow remains unsupported; the exact bounded zero-HP Command Center admission/counters are checked here and all36owner values plus replay are covered by the unit suite.','Compiled EUD owner map admission is verified here; payload progression/save/replay are tested separately and no admission-only run is counted as playable.','Actual maps use idle human peers for6000-frame smoke, and single-human1200-frame replay checks; no complete human playthrough claimed.','No physical Android testing.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit(1)
