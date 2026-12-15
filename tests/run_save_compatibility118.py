#!/usr/bin/env python3
"""Export genuine117 snapshots/traces; verify explicit118 save, replay and network compatibility policy."""
from pathlib import Path
import argparse, datetime, fcntl, hashlib, json, os, subprocess, time, zipfile

ROOT=Path(__file__).resolve().parents[1]
BASE_SHA='bc517146da76135d75318f16ac3f787a0838d0825f259b8f2daa8e8553707c07'
SUFFIXES={'.h','.hpp','.cpp','.c','.cc','.inc','.ipp','.inl'}
JAVA=('PortText','MatchSetup','RoomProtocol','RoomSnapshot','RoomMatch','NearbyProtocol','NearbyMapCodec','NearbyMatch','MatchSnapshot','EudPause104','PlayerNames96')
def sha(p):
    h=hashlib.sha256()
    with Path(p).open('rb')as f:
        for data in iter(lambda:f.read(1<<20),b''):h.update(data)
    return h.hexdigest()
def stable(rows):return all(Path(p).is_file() and sha(p)==h for p,h in rows.items())
def inventory(root):return {str(p.resolve()):sha(p)for name in ('native','native-engine','vendor')for p in (root/name).rglob('*')if p.is_file()and p.suffix in SUFFIXES}
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('baseline','archive','data','java-home','json-jar'):parser.add_argument('--'+name,type=Path,required=True)
    parser.add_argument('--phase',choices=('export','verify','all'),default='all')
    parser.add_argument('--output',type=Path,default=ROOT/'build-native/save-compatibility118')
    parser.add_argument('--compile-lock',type=Path,default=ROOT.parent/'private/native-compile-a118.lock')
    parser.add_argument('--report',type=Path,default=ROOT/'validation/save-compatibility118.json')
    parser.add_argument('--engine',type=int)
    parser.add_argument('--nearby',type=int)
    parser.add_argument('--room',type=int)
    parser.add_argument('--replay-policy',choices=('accept','reject'))
    args=parser.parse_args()
    if args.phase!='export' and (args.engine is None or args.nearby is None or args.room is None or args.replay_policy is None):parser.error('Verification requires explicit --engine, --nearby, --room and --replay-policy')
    for name,value in vars(args).items():
        if isinstance(value,Path):setattr(args,name,value.resolve())
    out=args.output;out.mkdir(parents=True,exist_ok=True);args.compile_lock.parent.mkdir(parents=True,exist_ok=True)
    archive=args.archive;baseline=args.baseline;assert sha(archive)==BASE_SHA,'Wrong baseline archive'
    with zipfile.ZipFile(archive)as z:
        prefix='StarDroid-1.1.1-UMS-test117/'
        snapshot=json.loads(z.read(prefix+'SOURCE-SNAPSHOT.json'))
        native=json.loads(z.read(prefix+'NATIVE-BUILD.json'))
        for name,digest in {**snapshot['files'],**native['preparedEngineSources']}.items():
            assert sha(baseline/name)==digest,'Baseline differs: '+name
    baseline_sources=inventory(baseline)
    harness=[ROOT/'tests'/name for name in ('run_save_compatibility118.py','save_contexts118.h','native_save_export117_for118.cpp','native_save_compatibility118.cpp','BuildCompatibility118Test.java','create_ums_fixtures89.py')]
    harness+=[ROOT/'scripts/rebuild_mission_mpq.py']
    harness_hashes={str(p):sha(p)for p in harness}
    export_harness={str(p):sha(p)for p in harness if p.name not in ('native_save_compatibility118.cpp','BuildCompatibility118Test.java')}
    common_inputs={str(p):sha(p)for p in [archive,*[args.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],args.json_jar,args.java_home/'bin/java',args.java_home/'bin/javac']}
    melee=ROOT/'app/src/main/assets/native/weave.scx';ums=out/'fixtures/ums89-settings.scx'
    exported=out/'exported';export_receipt=out/'export-receipt.json';steps=[]
    def run(name,command,timeout=1200):
        command=list(map(str,command));log=out/(name+'.log');start=time.monotonic()
        with log.open('w')as f:r=subprocess.run(command,cwd=ROOT,stdout=f,stderr=subprocess.STDOUT,timeout=timeout)
        text=log.read_text(errors='replace');row=dict(name=name,command=command,exitCode=r.returncode,seconds=round(time.monotonic()-start,3),logSha256=sha(log))
        for line in text.splitlines():
            if line.startswith('RESULT '):row['summary']=json.loads(line[7:])
        steps.append(row);print(name,'PASS'if not r.returncode else'FAIL',flush=True)
        if r.returncode:raise RuntimeError(text[-10000:])
        return row
    def compile_runtime(name,root,source,baseline_build=False):
        with args.compile_lock.open('a')as lock:
            print('Waiting for native compile lock: '+name,flush=True);fcntl.flock(lock,fcntl.LOCK_EX)
            bound=inventory(root);assert stable(export_harness if baseline_build else harness_hashes),'Loaded compatibility harness changed'
            smacker=out/(name+'-smacker.o');exe=out/name
            run(name+'-smacker',['gcc','-O2','-c',root/'vendor/libsmacker/smacker.c','-o',smacker])
            flags=['-DSTARDROID_BASELINE_RUNTIME="'+str(root/'native/runtime.cpp')+'"']if baseline_build else[]
            run(name+'-compile',['g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*flags,*['-I'+str(root/'native-engine'/n)for n in ('','ui','web')],source,root/'native/generated/wasm_backend.cpp',smacker,'-o',exe])
            assert stable(bound),'Runtime changed while compiling '+name
            return exe,bound
    if args.phase in ('export','all'):
        run('fixtures',['python3',ROOT/'tests/create_ums_fixtures89.py','--output-dir',out/'fixtures'])
        exe,compiled=compile_runtime('export117',baseline,ROOT/'tests/native_save_export117_for118.cpp',True)
        row=run('export117-saves',[exe,args.data,melee,ums,exported])
        assert row['summary']['contexts']==6
        generated={str(p):sha(p)for p in exported.iterdir()if p.is_file()}
        receipt=dict(passed=True,sourceAppBuild=117,sourceEngine=117,targetBuild=118,schema=22,
            baselineArchiveSha256=BASE_SHA,baselineSources=compiled,harnessSha256=export_harness,
            inputSha256={**common_inputs,str(melee):sha(melee),str(ums):sha(ums)},generatedInputSha256=generated,
            binary=str(exe),binarySha256=sha(exe),steps=steps.copy())
        assert stable(compiled)and stable(export_harness)and stable(receipt['inputSha256'])
        export_receipt.write_text(json.dumps(receipt,indent=2)+'\n')
        if args.phase=='export':return
    provenance=json.loads(export_receipt.read_text())
    assert provenance['passed']and provenance['baselineArchiveSha256']==BASE_SHA
    assert stable(provenance['baselineSources'])and stable(provenance['harnessSha256'])and stable(provenance['generatedInputSha256'])and stable(provenance['inputSha256'])
    inputs={**common_inputs,**provenance['generatedInputSha256'],str(export_receipt):sha(export_receipt),str(melee):sha(melee),str(ums):sha(ums),provenance['binary']:provenance['binarySha256']}
    exe,current=compile_runtime('compatibility118',ROOT,ROOT/'tests/native_save_compatibility118.cpp')
    run('saved-world-and-replay',[exe,args.data,melee,ums,exported,args.engine,args.replay_policy])
    java_sources=[ROOT/'app/src/main/java/org/openbw/androidtest'/(name+'.java')for name in JAVA]
    java_sources.append(ROOT/'tests/BuildCompatibility118Test.java')
    java_bound={str(p):sha(p)for p in java_sources};classes=out/'java'
    run('java-compile',[args.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',args.json_jar,'-d',classes,*java_sources])
    run('network-build-guards',[args.java_home/'bin/java','-cp',str(classes)+os.pathsep+str(args.json_jar),'org.openbw.androidtest.BuildCompatibility118Test',args.nearby,args.room])
    all_sources={**current,**harness_hashes,**java_bound};before={os.path.relpath(n,ROOT):h for n,h in all_sources.items()}
    unchanged=stable(all_sources)and stable(provenance['baselineSources']);input_stable=stable(inputs)
    report=dict(build=118,passed=unchanged and input_stable,genuineSourceBuild=117,sourceSchema=22,targetSchema=22,
        sourceSha256=before,legacy117SourceSha256=provenance['baselineSources'],inputSha256=inputs,
        sourcesUnchangedDuringRun=unchanged,inputsUnchangedDuringRun=input_stable,
        binary=str(exe),binarySha256=sha(exe),steps=steps,baselineExport=provenance['steps'],
        createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        replayPolicy=args.replay_policy,engineVersion=args.engine,nearbyVersion=args.nearby,roomVersion=args.room,
        scope='Six genuine delivered117/schema22 snapshots: Easy, Normal, Hard, Original, Normal teams with all Match Options, and ordinary UMS. Exact saved-world restoration and deterministic240-frame118 continuation/re-save. Explicit engine policy verifies either real117 replay frame/seek parity and117 save-future parity, or clear old-replay rejection without replacing active world. Actual Room/Nearby host and guest callbacks check current and genuine117 peers accepted, incompatible116 peers rejected.',
        limits=[('Engine version retained: genuine117 replays and future save traces must match under118.' if args.replay_policy=='accept' else 'Engine version changed: genuine117 replays must reject before active game mutation; saved continuation uses118 and does not promise117 future equality.'),'Six supplied-data contexts, not all maps or saves.','Host native/JVM checks; no physical-device or radio compatibility claim.'])
    args.report.write_text(json.dumps(report,indent=2)+'\n');assert report['passed']
if __name__=='__main__':main()
