#!/usr/bin/env python3
"""Exercise precise multiplayer errors and delivered 1.7.6 wire interoperability."""
from pathlib import Path
import argparse, hashlib, json, os, re, subprocess, time, zipfile

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
NAMES=['PortText','MatchSetup','RoomProtocol','RoomSnapshot','RoomMatch','NearbyProtocol','NearbyMapCodec','NearbyMatch','MatchSnapshot','EudPause104','PlayerNames96','CoreDataDiagnostics139','NativeData','NativeMapArchive']
BASELINE='a2abf09e3f4caca695fa73577c279cff4ddb370719fd000d92b43473dd76b26a'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['java-home','json-jar','baseline','output']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/network-data139.json');a=p.parse_args()
 out=a.output.resolve();assert not out.is_relative_to(ROOT);out.mkdir(parents=True,exist_ok=True)
 assert sha(a.baseline)==BASELINE,'Expected exact delivered 1.7.6 source ZIP'
 sources=[SRC/(name+'.java')for name in NAMES]+[ROOT/'tests'/name for name in ['DataMismatch139Test.java','RoomMatchTest.java','NearbyProtocolTest.java']]
 tracked=sources+[Path(__file__)];before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 inputs={str(f.resolve()):sha(f)for f in [a.json_jar,a.baseline,a.java_home/'bin/java',a.java_home/'bin/javac']};steps=[]
 legacy=[]
 with zipfile.ZipFile(a.baseline)as archive:
  for name in ['RoomMatch','NearbyMatch']:
   path=next(n for n in archive.namelist()if n.endswith('/app/src/main/java/org/openbw/androidtest/'+name+'.java'))
   text=archive.read(path).decode('utf-8');target=out/('Legacy'+name+'139.java')
   target.write_text(re.sub(r'\b'+name+r'\b','Legacy'+name+'139',text));legacy.append(target)
 def run(name,args):
  start=time.monotonic();r=subprocess.run(list(map(str,args)),capture_output=True,text=True,timeout=180);log=out/(name+'.log');log.write_text(r.stdout+r.stderr)
  print(name,'PASS'if r.returncode==0 else'FAIL',flush=True)
  step={'name':name,'exitCode':r.returncode,'seconds':round(time.monotonic()-start,3),'logSha256':sha(log)};steps.append(step)
  if r.returncode:raise RuntimeError(r.stdout+r.stderr)
  for line in r.stdout.splitlines():
   if line.startswith('RESULT '):step['result']=json.loads(line[7:])
  for pattern,key in [(r'PASS (\d+) multi-device checks','retainedRoomChecks'),(r'PASS (\d+) nearby protocol assertions','retainedNearbyChecks')]:
   m=re.search(pattern,r.stdout)
   if m:step[key]=int(m[1])
 run('compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',a.json_jar,'-d',out/'classes',*sources,*legacy])
 for name in ['DataMismatch139Test','RoomMatchTest','NearbyProtocolTest']:run(name,[a.java_home/'bin/java','-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.'+name])
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Sources changed during run'
 assert all(sha(Path(f))==h for f,h in inputs.items()),'Inputs changed during run'
 report={'passed':True,'sourceSha256':before,'inputSha256':inputs,'steps':steps,'sourcesUnchangedDuringRun':True,'physicalAndroidTested':False,'scope':'Actual current RoomMatch/NearbyMatch plus identifier-renamed match classes extracted from the exact delivered 1.7.6 source ZIP. Ordered in-memory transport, deterministic fake engines, real codecs, manifests and fixed-width readiness packets. Covers per-file errors, state errors, optional/malformed/unavailable metadata, unchanged strict checks, transfer failure, bounded multiline errors, both old/new host directions, three-peer rejection isolation and retained 2–8-peer/pacing/save regressions. Does not claim physical wireless, native assets, or Android UI validation.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
