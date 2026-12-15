#!/usr/bin/env python3
"""Exercise production room continuation with local defeat and deterministic peers."""
from pathlib import Path
import argparse,hashlib,json,os,subprocess
R=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True);a=p.parse_args()
 out=R/'build-native/room-defeat169';out.mkdir(parents=True,exist_ok=True)
 names=['PortText','MatchSetup','RoomProtocol','RoomSnapshot','RoomMatch','NearbyProtocol','NearbyMapCodec','NearbyMatch','MatchSnapshot','EudPause104','PlayerNames96','CoreDataDiagnostics139']
 sources=[R/'app/src/main/java/org/openbw/androidtest'/(n+'.java')for n in names]+[R/'tests/RoomMatchTest.java',R/'tests/RoomDefeat169Test.java']
 tracked=sources+[Path(__file__).resolve()];before={str(f.relative_to(R)):sha(f)for f in tracked}
 locale=out/'GameLocales149.java';locale.write_text('package org.openbw.androidtest; final class GameLocales149 { static String installedText(String s){return null;} }')
 subprocess.run([a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',a.json_jar,'-d',out,*sources,locale],check=True)
 r=subprocess.run([a.java_home/'bin/java','-cp',os.pathsep.join(map(str,[out,a.json_jar])),'org.openbw.androidtest.RoomDefeat169Test'],capture_output=True,text=True);(out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr);r.check_returncode()
 assert before=={str(f.relative_to(R)):sha(f)for f in tracked},'Source changed during test'
 result=json.loads(next(l[7:]for l in r.stdout.splitlines()if l.startswith('RESULT ')))
 report={'passed':True,'build':169,'sourceSha256':before,'result':result,'jsonJarSha256':sha(a.json_jar),'physicalAndroidTested':False,'scope':'Current RoomMatch/RoomProtocol with two delayed deterministic JVM fake-engine peers and a configured computer slot. Defeated host and guest resume paused transport, collect no further gameplay orders, keep equal simulation hashes, repeated finish is harmless, both finished humans keep simulation alive, defeated guest disconnect leaves host/computer match, host loss still invokes the guest stop handler. Native battle behavior is covered separately by run_match_end169.py. No physical radio claim.'}
 (R/'validation/room-defeat169.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
