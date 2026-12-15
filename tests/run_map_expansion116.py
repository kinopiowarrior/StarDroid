#!/usr/bin/env python3
"""Content-based expansion filtering/admission against caller-owned original maps.
No original map or game archive is copied into distributable source/assets.
"""
from pathlib import Path
import argparse, datetime, fcntl, hashlib, json, os, subprocess, time
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1]
JAVA=('MapExpansion116','GameLanguage','NativeScenarioText','NativeMapInfo','NativeMapCheck','NativeMaps','NativeMapCatalog113','PortText')
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources(native=False):
    files=[Path(__file__),ROOT/'tests/native_map_expansion116.cpp',ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/native_mission_extract.cpp',ROOT/'tests/MapExpansion116Test.java',ROOT/'tests/MapCount116Harness.java.in',ROOT/'tests/run_lobby_ui94.py']
    files += [ROOT/'app/src/main/java/org/openbw/androidtest'/(n+'.java') for n in (*JAVA,'NativeSurface')]
    suffix={'.h','.hpp','.cpp','.c','.cc','.inc','.inl','.ipp'}
    files += [p for d in ('native','native-engine','vendor') for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in suffix]
    return {str(p.relative_to(ROOT)):sha(p) for p in sorted(files)}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--poker',type=Path,required=True);p.add_argument('--blood-bath',type=Path,required=True);p.add_argument('--java-home',type=Path);p.add_argument('--compile-lock',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/map-filter116');p.add_argument('--report',type=Path,default=ROOT/'validation/map-expansion116.json');p.add_argument('--skip-native-build',action='store_true');p.add_argument('--java-only',action='store_true');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    weave=ROOT/'app/src/main/assets/native/weave.scx';inputs={str(x.resolve()):sha(x) for x in (a.poker,a.blood_bath,weave,*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')])}
    assert sha(a.poker)=='15b3cf630f6aff4706d644dd39e89876d8b353d837c7579cfcf05c090fff9f37','Poker original changed'
    assert sha(a.blood_bath)=='7a0913c9d42b1cdd4eafc052c98bb810ee18775d613f938f2fd813ee76249064','Blood Bath reference changed'
    steps=[]
    def run(name,args,timeout=3600):
        start=time.monotonic();log=out/(name+'.log')
        with log.open('w') as f:
            try:code=subprocess.run(list(map(str,args)),cwd=out,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
            except subprocess.TimeoutExpired:code=-1;f.write('\nTIMEOUT\n')
        content=log.read_text(errors='replace');results=[json.loads(line[7:])for line in content.splitlines()if line.startswith('RESULT ')]
        row=dict(name=name,exitCode=code,seconds=round(time.monotonic()-start,2),log=str(log),logSha256=sha(log),summary=results[-1] if results else {});steps.append(row);print(name,code,flush=True)
        if code:print(content[-6000:],flush=True);raise RuntimeError(name+' failed')
        return row
    before=sources();exe=out/'native-map-expansion116';receipt=out/'binary-sources.json';binary_snapshot=None
    try:
        extractor=out/'extract-map';run('compile-extractor',['g++','-std=c++17','-O0','-I'+str(ROOT/'native-engine'),ROOT/'tests/native_mission_extract.cpp','-o',extractor])
        for name,path in [('poker',a.poker),('blood-bath',a.blood_bath),('weave',weave)]:run('extract-'+name,[extractor,path.resolve(),r'staredit\scenario.chk',out/(name+'.chk')])
        run('extract-unit-data',[extractor,(a.data/'patch_rt.mpq').resolve(),r'arr\units.dat',out/'units.dat'])
        assert sha(out/'blood-bath.chk')=='126b825c0ede8240e8aa31f99f085c32d915a7c146d67dac08972c55a33a9f9a'
        src=ROOT/'app/src/main/java/org/openbw/androidtest';bridge=out/'NativeBridge.java';bridge.write_text('package org.openbw.androidtest;final class NativeBridge {static byte[] archiveText(String p){return null;}}\n')
        harness=out/'MapCount116Harness.java';harness.write_text((ROOT/'tests/MapCount116Harness.java.in').read_text().replace('/*PRODUCTION_METHOD*/',method((src/'NativeSurface.java').read_text(),'drawMapOptions113')))
        tool=lambda n:a.java_home/'bin'/n if a.java_home else n
        run('javac',[tool('javac'),'--release','8','-encoding','UTF-8','-d',out/'classes',bridge,harness,ROOT/'tests/MapExpansion116Test.java',*[src/(n+'.java')for n in JAVA]])
        java=run('java-classifier-catalog',[tool('java'),'-Xmx512m','-cp',out/'classes','org.openbw.androidtest.MapExpansion116Test',out/'fixtures',out/'blood-bath.chk',out/'poker.chk',out/'weave.chk',out/'units.dat'])
        count=run('listed-count',[tool('java'),'-cp',out/'classes','org.openbw.androidtest.MapCount116Harness'])
        native=None
        if not a.java_only:
            if a.skip_native_build:
                old=json.loads(receipt.read_text());assert old['sourceSha256']==sources() and old['binarySha256']==sha(exe),'Stale native binary';binary_snapshot=old['sourceSha256']
            else:
                a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
                with a.compile_lock.open('a+') as lock:
                    print('waiting for native compile lock',flush=True);fcntl.flock(lock,fcntl.LOCK_EX);binary_snapshot=sources()
                    run('compile-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
                    run('compile-native',['g++','-std=c++17','-O1','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d)for d in ('','ui','web')],ROOT/'tests/native_map_expansion116.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
                    assert binary_snapshot==sources(),'Sources changed during native compilation'
                    receipt.write_text(json.dumps(dict(sourceSha256=binary_snapshot,binarySha256=sha(exe)),indent=2)+'\n')
            native=run('native-admission',[exe,a.data.resolve(),out/'fixtures',weave,a.poker.resolve(),a.blood_bath.resolve()])
        stable=before==sources();unchanged=all(sha(path)==value for path,value in inputs.items())
        passed=not a.java_only and stable and unchanged and java['summary'].get('passed') and count['summary'].get('passed') and native['summary'].get('passed') and native['summary'].get('engineVersion')==116
        report=dict(build=116,passed=bool(passed),createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourceSha256=before,inputSha256=inputs,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,binary=str(exe) if exe.exists() else None,binarySha256=sha(exe) if exe.exists() else None,binarySourceSha256=binary_snapshot,steps=steps,physicalAndroid=False,fullPlaythrough=False,limits=['Classifier is conservative for incomplete/protected metadata; unknown maps remain available in Brood War. Static metadata cannot prove arbitrary encrypted/generated EUD code will never create BW units.','Classic browser/new-selection guards hide known BW maps for all modes. Native preflight covers UMS before close_game; older non-UMS Classic-Weave save contexts remain valid.','Host JVM executes production catalog and count rendering method; native runtime verifies original Poker admission and 500 frames, not a full map playthrough or Android device behavior.'])
        a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print('passed',passed,'sourcesStable',stable,flush=True);return 0 if passed or a.java_only and stable and unchanged else 1
    except Exception as e:
        a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(dict(build=116,passed=False,error=str(e),steps=steps,sourceSha256=before,inputSha256=inputs),indent=2)+'\n');raise
if __name__=='__main__':raise SystemExit(main())
