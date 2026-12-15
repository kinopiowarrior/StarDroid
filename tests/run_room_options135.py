#!/usr/bin/env python3
"""Verify batched Match Options with production room transport and counted engine work."""
from pathlib import Path
import argparse,hashlib,json,os,re,subprocess,time

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
NAMES=['PortText','MatchSetup','RoomProtocol','RoomSnapshot','RoomMatch','NearbyProtocol','NearbyMapCodec','NearbyMatch','MatchSnapshot','EudPause104','PlayerNames96']
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/room-options135.json');a=p.parse_args()
 out=a.output.resolve();assert not out.is_relative_to(ROOT);out.mkdir(parents=True,exist_ok=True)
 sources=[SRC/(n+'.java')for n in NAMES]+[ROOT/'tests'/n for n in ['RoomOptions135Test.java','RoomMatchTest.java','MatchOptions113Test.java']]
 tracked=sources+[Path(__file__)];before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 inputs={str(f.resolve()):sha(f)for f in [a.json_jar,a.java_home/'bin/java',a.java_home/'bin/javac']};steps=[]
 def run(name,args):
  start=time.monotonic();r=subprocess.run(list(map(str,args)),capture_output=True,text=True,timeout=180);(out/(name+'.log')).write_text(r.stdout+r.stderr);print(name,'PASS'if r.returncode==0 else'FAIL',flush=True)
  step={'name':name,'exitCode':r.returncode,'seconds':round(time.monotonic()-start,3),'logSha256':sha(out/(name+'.log'))};steps.append(step)
  if r.returncode:raise RuntimeError(r.stdout+r.stderr)
  for line in r.stdout.splitlines():
   if line.startswith('RESULT '):step['result']=json.loads(line[7:])
  retained=re.search(r'PASS (\d+) multi-device checks',r.stdout)
  if retained:step['retainedRoomChecks']=int(retained[1])
  return r.stdout
 run('compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',a.json_jar,'-d',out/'classes',*sources])
 for name in ['RoomOptions135Test','RoomMatchTest']:
  run(name,[a.java_home/'bin/java','-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.'+name])
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Sources changed during run'
 assert all(sha(Path(f))==h for f,h in inputs.items()),'Inputs changed during run'
 report={'passed':True,'sourceSha256':before,'inputSha256':inputs,'steps':steps,'sourcesUnchangedDuringRun':True,'physicalAndroidTested':False,'scope':'Production RoomMatch, protocol, setup and transfer code with deterministic engine and ordered/delayed host transport. Counts preparations, confirms final settings/rosters, rejects stale readiness, exercises editor lifecycle and existing 2–8-peer lockstep regressions. UI frame ordering is a bounded boundary marker here; production Surface rendering is tested separately. No Android timing, actual native map-loading duration or physical wireless claim.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
