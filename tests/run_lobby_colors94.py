#!/usr/bin/env python3
"""Production Java lobby color setup and delayed 2–8 peer protocol regression."""
from pathlib import Path
import os,subprocess,json,hashlib
root=Path(__file__).resolve().parents[1];src=root/'app/src/main/java/org/openbw/androidtest';out=root/'build-native/lobby-colors94';out.mkdir(parents=True,exist_ok=True)
names=['MatchSetup','RoomProtocol','RoomSnapshot','RoomMatch','NearbyProtocol','NearbyMapCodec','NearbyMatch','MatchSnapshot','LocalTransport']
files=[src/(n+'.java') for n in names]+[root/'tests/RoomMatchTest.java',root/'tests/LobbyColors93Test.java',root/'tests/LobbyColors93SocketTest.java',root/'tests/LocalTransportTest.java',root/'tests/MultiplayerCompatibility94Test.java']
java=Path(os.environ['JAVA_HOME'])/'bin';jar=root/'build-native/json-20240303.jar'
def launch(command,**kwargs):
 executable=Path(command[0])
 if executable.is_file() and not os.access(executable,os.X_OK):executable.chmod(executable.stat().st_mode|0o111)
 return subprocess.run(command,**kwargs)
tracked=files+[Path(__file__)]
before={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in tracked}
launch([str(java/'javac'),'--release','8','-encoding','UTF-8','-cp',str(jar),'-d',str(out/'classes'),*map(str,files)],check=True)
outputs={}
for name in ['MultiplayerCompatibility94Test','LobbyColors93Test','RoomMatchTest','LobbyColors93SocketTest']:
 r=launch([str(java/'java'),'-Xmx256m','-cp',os.pathsep.join(map(str,[out/'classes',jar])),'org.openbw.androidtest.'+name],capture_output=True,text=True,timeout=120);print(r.stdout+r.stderr,end='');(out/(name+'.log')).write_text(r.stdout+r.stderr);r.check_returncode();outputs[name]=r.stdout.strip()
after={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in tracked}
if before!=after:raise RuntimeError('Production/test source changed during execution; rerun after freeze.')
(root/'validation/lobby-colors94.json').write_text(json.dumps({'passed':True,'physicalDevices':False,'realEncryptedDesktopSockets':True,'transport':'Ordered, delayed in-process peer links; production RoomMatch/RoomProtocol/MatchSetup','output':outputs,'sourceSha256':after,'inputsUnchangedDuringExecution':True,'simulationCompatibility':{'roomBuild':69,'roomPreviousBuildRejected':68,'nearbyBuild':94,'nearbyIncompatibleBuildsRejected':[92,93,95],'roles':['host','guest']}},indent=2)+'\n')
