#!/usr/bin/env python3
"""Run host-identity and retained network/socket/cache suites on frozen build102 Java."""
from pathlib import Path
import argparse, ast, datetime, hashlib, json, os, shutil, subprocess, sys, time

ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--java-home',type=Path)
    p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/json-20240303.jar')
    p.add_argument('--output',type=Path,default=ROOT/'build-native/ums-network102')
    p.add_argument('--report',type=Path,default=ROOT/'validation/ums-network102.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    src=ROOT/'app/src/main/java/org/openbw/androidtest'
    names=['GamePacing97','PlayerNames96','RoomProtocol','RoomSnapshot','RoomMatch','MatchSetup','MatchSnapshot','NearbyProtocol','NearbyMatch','NearbyMapCodec','NearbyMapCache','LocalTransport','NativeData','NativeMapArchive','NativeSaves','NativeCache','CampaignCatalog']
    test_names=['EudTiming99Test','EudHost98Test','EudPacing97Test','EudRoomChat96Test','PlayerNames96Test','RoomMatchTest','LocalTransportTest','RoomSocketTest','NearbyProtocolTest','NearbyEfficiencyTest','NearbyPacingTest','CacheSaves80Test','UmsArchive89Test']
    files=[src/(name+'.java') for name in names]+[ROOT/'tests'/(name+'.java') for name in test_names]
    files+=sorted((ROOT/'tests/fixtures/nearby50').glob('*.java'))+sorted((ROOT/'tests/fixtures/nearby51').glob('*.java'))
    # Reuse established encrypted/sparse MPQ fixtures and AtomicFile shim, stopping
    # before the historical runner's Java/native commands.
    fixture_script=ROOT/'tests/run_storage80.py';scope={'__file__':str(fixture_script),'__name__':'fixtures'}
    saved_argv=sys.argv
    try:
        sys.argv=[str(fixture_script)]
        for node in ast.parse(fixture_script.read_text(encoding='utf-8')).body:
            if isinstance(node,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='production' for t in node.targets):break
            exec(compile(ast.Module(body=[node],type_ignores=[]),str(fixture_script),'exec'),scope)
    finally:sys.argv=saved_argv
    files.append(scope['stub'])
    jar=a.json_jar.resolve()
    home=a.java_home or (Path(os.environ['JAVA_HOME']) if os.environ.get('JAVA_HOME') else None)
    if home:home=home.resolve()
    java=home/'bin'/('java.exe' if os.name=='nt' else 'java') if home else shutil.which('java')
    if not java:raise RuntimeError('Set --java-home or JAVA_HOME to a JDK')
    compiler=Path(java).with_name('javac.exe'if os.name=='nt'else'javac')
    tracked=[*files,Path(__file__),fixture_script]
    before={os.path.relpath(f,ROOT):sha(f) for f in tracked}
    # Storage tests deliberately mutate their fixtures. Retain the exact input
    # bytes in this run's immutable directory so final auditing can verify them.
    fixture_input=out/'fixture-inputs'
    if fixture_input.exists():shutil.rmtree(fixture_input)
    shutil.copytree(Path(scope['b']),fixture_input)
    fixtures=[jar,*[f for f in fixture_input.rglob('*') if f.is_file()],
              *[f for f in (ROOT/'app/src/main/assets/ums').rglob('*') if f.is_file()]]
    inputs={str(f.resolve()):sha(f)for f in fixtures}
    results=[];complete=False
    def run(name,cmd,timeout=120):
        started=time.monotonic();cmd=list(map(str,cmd))
        try:
            result=subprocess.run(cmd,cwd=ROOT,text=True,encoding='utf-8',capture_output=True,timeout=timeout)
            code,output=result.returncode,result.stdout+result.stderr
        except subprocess.TimeoutExpired as exc:
            decode=lambda v:v.decode('utf-8','replace')if isinstance(v,bytes)else(v or'')
            code,output=-1,decode(exc.stdout)+decode(exc.stderr)+'\nTIMEOUT\n'
        log=out/(name+'.log');log.write_text(output,encoding='utf-8',newline='\n')
        row=dict(name=name,passed=code==0,exitCode=code,seconds=round(time.monotonic()-started,3),
                 command=cmd,log=str(log),logSha256=sha(log),output=output.strip())
        results.append(row);print(('PASS 'if code==0 else'FAIL ')+name,flush=True)
        if code:raise RuntimeError(output[-8000:])
    try:
        classes=out/'classes'
        if classes.exists():shutil.rmtree(classes)
        classes.mkdir()
        run('compile',[compiler,'-encoding','UTF-8','--release','8','-proc:none','-nowarn','-classpath',jar,'-d',classes,*files])
        classpath=os.pathsep.join(map(str,[classes,jar]))
        cases=[('EudTiming99Test',[]),('EudHost98Test',[]),('EudPacing97Test',[]),('EudRoomChat96Test',[]),('PlayerNames96Test',[]),('RoomMatchTest',[]),('LocalTransportTest',[]),('RoomSocketTest',[]),('NearbyProtocolTest',[]),
               ('NearbyEfficiencyTest',[out/'efficiency']),('NearbyPacingTest',[out/'pacing']),
               ('CacheSaves80Test',[scope['b']]),('UmsArchive89Test',[ROOT/'app/src/main/assets/ums',out/'archives'])]
        for name,args in cases:run(name,[java,'-Xmx256m','-cp',classpath,'org.openbw.androidtest.'+name,*args])
        complete=True
    finally:
        stable=before=={os.path.relpath(f,ROOT):sha(f) for f in tracked}
        # Cache/storage tests intentionally mutate their generated input folders;
        # immutable JAR and bundled original maps are checked separately.
        immutable={str(f.resolve()):sha(f)for f in [jar,*[p for p in(ROOT/'app/src/main/assets/ums').rglob('*')if p.is_file()]]}
        immutable_stable=all(inputs.get(path)==digest for path,digest in immutable.items())
        report=dict(build=102,passed=complete and stable and immutable_stable and all(row['passed']for row in results),
                    complete=complete,physicalDevices=False,realDesktopSockets=True,sourcesUnchangedDuringRun=stable,
                    immutableInputsUnchangedDuringRun=immutable_stable,sourceSha256=before,inputSha256=immutable,
                    generatedFixtureInputsSha256={path:digest for path,digest in inputs.items()if path not in immutable},
                    classSha256={p.relative_to(out).as_posix():sha(p)for p in(out/'classes').rglob('*.class')},
                    results=results,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat())
        a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed']else 1


# Candidate102 retains prior assertions and records all transitive native inputs.
from retained_sources102 import augment_sources102

if __name__=='__main__':raise SystemExit(main())
