#!/usr/bin/env python3
"""Run retained network/socket/cache/save suites against build97 production Java."""
from pathlib import Path
import ast,hashlib,json,os,shutil,subprocess

root=Path(__file__).resolve().parents[1]
out=root/'build-native/ums-network97';out.mkdir(parents=True,exist_ok=True)
src=root/'app/src/main/java/org/openbw/androidtest'
names=['GamePacing97','PlayerNames96','RoomProtocol','RoomSnapshot','RoomMatch','MatchSetup','MatchSnapshot','NearbyProtocol','NearbyMatch','NearbyMapCodec','NearbyMapCache','LocalTransport','NativeData','NativeMapArchive','NativeSaves','NativeCache','CampaignCatalog']
test_names=['EudPacing97Test','EudRoomChat96Test','PlayerNames96Test','RoomMatchTest','LocalTransportTest','RoomSocketTest','NearbyProtocolTest','NearbyEfficiencyTest','NearbyPacingTest','CacheSaves80Test','UmsArchive89Test']
files=[src/(name+'.java') for name in names]+[root/'tests'/(name+'.java') for name in test_names]
files+=sorted((root/'tests/fixtures/nearby50').glob('*.java'))+sorted((root/'tests/fixtures/nearby51').glob('*.java'))
# Reuse the established encrypted/sparse synthetic MPQ fixtures and AtomicFile shim.
# Stop before its Java/native commands; this runner owns current report/tool paths.
fixture_script=root/'tests/run_storage80.py';scope={'__file__':str(fixture_script),'__name__':'fixtures'}
for node in ast.parse(fixture_script.read_text(encoding='utf-8')).body:
    if isinstance(node,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='production' for t in node.targets):break
    exec(compile(ast.Module(body=[node],type_ignores=[]),str(fixture_script),'exec'),scope)
files.append(scope['stub'])
jar=root/'build-native/json-20240303.jar'
java=Path(os.environ['JAVA_HOME'])/'bin'/('java.exe' if os.name=='nt' else 'java') if os.environ.get('JAVA_HOME') else shutil.which('java')
if not java:raise SystemExit('Set JAVA_HOME to a JDK before running this test.')
compiler=Path(java).with_name('javac.exe' if os.name=='nt' else 'javac')
subprocess.run([str(compiler),'-encoding','UTF-8','--release','8','-proc:none','-nowarn','-classpath',str(jar),'-d',str(out/'classes'),*map(str,files)],check=True)
classpath=os.pathsep.join(map(str,[out/'classes',jar]));results={}
cases=[('EudPacing97Test',[]),('EudRoomChat96Test',[]),('PlayerNames96Test',[]),('RoomMatchTest',[]),('LocalTransportTest',[]),('RoomSocketTest',[]),('NearbyProtocolTest',[]),
       ('NearbyEfficiencyTest',[out/'efficiency']),('NearbyPacingTest',[out/'pacing']),
       ('CacheSaves80Test',[scope['b']]),('UmsArchive89Test',[root/'app/src/main/assets/ums',out/'archives'])]
for name,args in cases:
    run=subprocess.run([str(java),'-Xmx256m','-cp',classpath,'org.openbw.androidtest.'+name,*map(str,args)],text=True,encoding='utf-8',capture_output=True,timeout=60)
    (out/(name+'.log')).write_text(run.stdout+run.stderr,encoding='utf-8',newline='\n')
    print('\n'.join(line for line in run.stdout.splitlines() if line.startswith('PASS ')),flush=True)
    if run.returncode:print(run.stdout+run.stderr,flush=True)
    run.check_returncode();results[name]=run.stdout.strip()
report={'build':97,'passed':True,'physicalDevices':False,'realDesktopSockets':True,'output':results,
        'sourceSha256':{str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in files+[Path(__file__),fixture_script]}}
(root/'validation/ums-network97.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
