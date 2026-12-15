#!/usr/bin/env python3
"""Check current map admission through RoomMatch, cache and saves without phone radios."""
from pathlib import Path
import argparse,ast,hashlib,json,os,shutil,subprocess,sys,time

ROOT=Path(__file__).resolve().parents[1]
NAMES='PortText MatchSetup RoomProtocol RoomSnapshot RoomMatch NearbyProtocol NearbyMapCodec NearbyMatch MatchSnapshot EudPause104 PlayerNames96 CoreDataDiagnostics139 NativeData NativeMapArchive NearbyMapCache NativeSaves NativeCache CampaignCatalog'.split()
TESTS=['NetworkMap1911Test.java','RoomMatchTest.java','NearbyProtocolTest.java','CacheSaves80Test.java']
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ['java-home','json-jar','output']:parser.add_argument('--'+name,type=Path,required=True)
    parser.add_argument('--map',type=Path,action='append',required=True)
    parser.add_argument('--report',type=Path,default=ROOT/'validation/network-map1911.json')
    args=parser.parse_args();out=args.output.resolve()
    assert not out.is_relative_to(ROOT),'Keep all generated/mutated fixtures outside the source tree'
    assert not out.exists() or not any(out.iterdir()),'Use an empty output directory'
    out.mkdir(parents=True,exist_ok=True)
    sources=[ROOT/'app/src/main/java/org/openbw/androidtest'/(name+'.java')for name in NAMES]
    sources += [ROOT/'tests'/name for name in TESTS]
    # The production Android adapter call site is inspected and source-bound;
    # the host harness uses exactly its NativeData.nearbyMap entry point.
    surface=ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java'
    text=surface.read_text();assert 'File map=NativeData.nearbyMap(chk,cache);' in text
    assert 'match.hostMap(nearbyMapBytes(source,nearbySetup),customName,nearbyExpansion);' in text
    fixture_source=ROOT/'tests/run_storage80.py'
    tracked=[*sources,surface,fixture_source,Path(__file__)]
    before={str(p.relative_to(ROOT)):sha(p)for p in tracked}
    inputs={str(p.resolve()):sha(p)for p in [*args.map,args.json_jar,args.java_home/'bin/java',args.java_home/'bin/javac']}
    # Execute only the existing authored fixture setup in a private copied tree.
    # This retains the old encrypted/FIX_KEY/sparse save test without mutating
    # its published source, receipts or shared generated files.
    copied=out/'fixture-project/tests/run_storage80.py';copied.parent.mkdir(parents=True);shutil.copy2(fixture_source,copied)
    scope={'__file__':str(copied),'__name__':'retained_fixture_setup'}
    argv=sys.argv
    try:
        sys.argv=[str(copied)]
        for node in ast.parse(copied.read_text()).body:
            if isinstance(node,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='production'for t in node.targets):break
            exec(compile(ast.Module(body=[node],type_ignores=[]),str(copied),'exec'),scope)
    finally:sys.argv=argv
    fixture_dir=scope['b'];stub=scope['stub'];stub_sha=sha(stub)
    # No separately imported presentation language is installed in this host test.
    # Keep production PortText while adapting only that unrelated lookup boundary.
    locale_stub=out/'GameLocales149.java'
    locale_stub.write_text('package org.openbw.androidtest;final class GameLocales149 {static String installedText(String value){return null;}}\n')
    locale_sha=sha(locale_stub)
    classes=out/'classes';classes.mkdir();steps=[]
    def run(name,command):
        started=time.monotonic()
        result=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=180,cwd=ROOT)
        log=out/(name+'.log');log.write_text(result.stdout+result.stderr)
        row={'name':name,'passed':result.returncode==0,'exitCode':result.returncode,'logSha256':sha(log),'seconds':round(time.monotonic()-started,3)}
        for line in result.stdout.splitlines():
            if line.startswith('RESULT '):row['result']=json.loads(line[7:])
        steps.append(row);print(name,'PASS'if row['passed']else'FAIL',flush=True)
        if result.returncode:raise RuntimeError((result.stdout+result.stderr)[-12000:])
    run('compile',[args.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',args.json_jar,'-d',classes,*sources,stub,locale_stub])
    cp=str(classes)+os.pathsep+str(args.json_jar)
    def java(name,*values):return [args.java_home/'bin/java','-Xmx512m','-cp',cp,'org.openbw.androidtest.'+name,*values]
    run('NetworkMap1911Test',java('NetworkMap1911Test',out/'map-routes',*args.map))
    run('RoomMatchTest',java('RoomMatchTest'))
    run('NearbyProtocolTest',java('NearbyProtocolTest'))
    run('CacheSaves80Test',java('CacheSaves80Test',fixture_dir))
    assert before=={str(p.relative_to(ROOT)):sha(p)for p in tracked},'Source changed during test'
    assert all(sha(Path(p))==value for p,value in inputs.items()),'Caller input changed'
    assert sha(stub)==stub_sha and sha(locale_stub)==locale_sha
    report=dict(passed=True,version='1.9.11',build=192,sourceSha256=before,inputSha256=inputs,
        sourcesUnchangedDuringRun=True,callerInputsUnchangedDuringRun=True,steps=steps,
        maps=[{'name':p.name,'bytes':p.stat().st_size,'sha256':sha(p)}for p in args.map],
        compatibility=dict(nativeProtocol=174,wireMapLimit=32*1024*1024,saveContainerVersions=[1,2]),
        physicalAndroidTested=False,physicalWirelessTested=False,
        hostAdapters={'AtomicFile':stub_sha,'GameLocales149.installedText':locale_sha},
        scope='Actual RoomMatch host and guest map admission through NativeData.nearbyMap, full wire compression/digest/cache and full save round-trip with supplied original MPQ maps. Uncached and cached guest paths run. Invalid physical table offsets preserve the previous active map and remove staging. Retained 2–8-peer RoomMatch, legacy NearbyProtocol and encrypted/sparse CacheSaves80 suites execute against current production classes. The engine used by RoomMatch is a deterministic host adapter, not the native game simulation.',
        limits=['The test runs ordered in-memory packets rather than Bluetooth or Wi-Fi radios.',
                'Native rendering, actual map gameplay and phone UI are separate validation concerns.',
                'The sparse legacy save regression uses the retained authored 506,995,955-byte fixture and an AtomicFile host shim.'])
    args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'maps':len(args.map),'steps':len(steps),'receipt':str(args.report),'sha256':sha(args.report)}))
if __name__=='__main__':main()
