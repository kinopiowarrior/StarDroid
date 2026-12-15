#!/usr/bin/env python3
"""Exercise real UMS setup/lobby code with deterministic in-memory transports."""
from pathlib import Path
import hashlib,json,os,shutil,subprocess

root=Path(__file__).resolve().parents[1]
out=root/'build-native/ums-setup89';out.mkdir(parents=True,exist_ok=True)
src=root/'app/src/main/java/org/openbw/androidtest'
names=['RoomProtocol','RoomSnapshot','RoomMatch','MatchSetup','MatchSnapshot','NearbyProtocol','NearbyMatch','NearbyMapCodec']
files=[src/(name+'.java') for name in names]+[root/'tests/RoomMatchTest.java',root/'tests/UmsSetup89Test.java']
jar=root/'build-native/json-20240303.jar'
java=Path(os.environ['JAVA_HOME'])/'bin'/('java.exe' if os.name=='nt' else 'java') if os.environ.get('JAVA_HOME') else shutil.which('java')
if not java:raise SystemExit('Set JAVA_HOME to a JDK before running this test.')
compiler=Path(java).with_name('javac.exe' if os.name=='nt' else 'javac')
command=[str(compiler),'-encoding','UTF-8','--release','8','-proc:none','-nowarn','-classpath',str(jar),'-d',str(out),*map(str,files)]
subprocess.run(command,check=True)
run=subprocess.run([str(java),'-cp',str(out)+os.pathsep+str(jar),'org.openbw.androidtest.UmsSetup89Test'],text=True,encoding='utf-8',capture_output=True)
print(run.stdout+run.stderr,end='',flush=True);run.check_returncode()
report={'passed':True,'physicalDevices':False,'output':run.stdout,'sourceSha256':{str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in files+[Path(__file__)]}}
(root/'validation/ums-setup89.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
