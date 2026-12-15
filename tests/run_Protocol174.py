#!/usr/bin/env python3
from pathlib import Path
import hashlib,json,subprocess,os
R=Path(__file__).resolve().parents[1]
S=R/'app/src/main/java/org/openbw/androidtest'
O=R/'build-native/compatibility174/protocol';O.mkdir(parents=True,exist_ok=True)
J=R/'.tools/jdk-17.0.21+9/bin';jar=R/'build-native/json-20240303.jar'
files=[S/(x+'.java') for x in ('MatchSetup','RoomProtocol','RoomSnapshot','RoomMatch','NearbyProtocol','NearbyMapCodec','NearbyMatch','MatchSnapshot','EudPause104','PlayerNames96','EudMapProfile171','CoreDataDiagnostics139')]
files += [R/'tests'/x for x in ('RoomMatchTest.java','MultiplayerOptions171Test.java','Protocol174Test.java')]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
before={str(p.relative_to(R)):sha(p) for p in [*files,Path(__file__)]}
assert sha(jar)=='3cf6cd6892e32e2b4c1c39e0f52f5248a2f5b37646fdfbb79a66b46b618414ed'
commands=[[J/'javac','--release','8','-encoding','UTF-8','-cp',jar,'-d',O,*files],[J/'java','-cp',str(O)+os.pathsep+str(jar),'org.openbw.androidtest.Protocol174Test']]
output=''
for command in commands:
 r=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=180)
 output+=r.stdout+r.stderr
 (O/'run.log').write_text(output)
 if r.returncode:raise RuntimeError(output)
result=json.loads(next(x[7:] for x in output.splitlines() if x.startswith('RESULT ')))
assert all(sha(R/p)==h for p,h in before.items())
report={'passed':result['passed'],'build':174,'sourceSha256':before,'result':result,'jsonJarSha256':sha(jar),'logSha256':sha(O/'run.log'),'scope':'Production NearbyMatch and RoomMatch handshake and advance under host transport harnesses; fake deterministic engine, no physical radios.'}
(R/'validation/protocol174.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(result))
