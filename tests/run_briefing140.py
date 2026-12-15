#!/usr/bin/env python3
"""Run original Enslavers playback and synchronized multiplayer briefing barriers."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, os, subprocess

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['java-home','json-jar','extractor','map1','map2','output']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--baseline-root',type=Path);p.add_argument('--report',type=Path,default=ROOT/'validation/briefing140.json');a=p.parse_args()
 out=a.output.resolve();assert not out.is_relative_to(ROOT);out.mkdir(parents=True,exist_ok=True)
 names=['PortText','MapExpansion116','NativeMapInfo','NativeScenarioText','GameLanguage','NativeCampaign','UmsLeaderboard','MatchOutcome','MatchSetup','RoomProtocol','RoomSnapshot','RoomMatch','NearbyProtocol','NearbyMapCodec','NearbyMatch','MatchSnapshot','EudPause104','PlayerNames96','CoreDataDiagnostics139']
 tests=['Briefing140Test.java','RoomBriefing140Test.java','RoomMatchTest.java','UmsPresentation89Test.java']
 sources=[SRC/(name+'.java')for name in names]+[ROOT/'tests'/name for name in tests]
 tracked=sources+[Path(__file__),ROOT/'tests/run_lobby_ui94.py'];before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 spec=importlib.util.spec_from_file_location('methods',ROOT/'tests/run_lobby_ui94.py');methods=importlib.util.module_from_spec(spec);spec.loader.exec_module(methods)
 selected=['showBriefing','leaveBriefing','startBriefingMission140','cancelBriefingMission140','drawBriefing','startMission','openNearby','tick','back']
 surface=(SRC/'NativeSurface.java').read_text();regions={n:methods.method(surface,n)for n in selected}
 method_hash={str((SRC/'NativeSurface.java').relative_to(ROOT))+'#'+n:hashlib.sha256(s.encode()).hexdigest()for n,s in regions.items()}
 routing={'localBriefingShowsRoom':'music("briefing");showBriefing();return true;'in regions['openNearby'],
  'localStartOnlySignalsReady':'nearby.finishBriefing140();'in regions['startBriefingMission140'],
  'cancelReturnsEntireRoom':'nearby.cancelBriefing140();return;'in regions['leaveBriefing'],
  'readyDisablesStartAndReplay':'waiting?null:this::startBriefingMission140'in regions['drawBriefing']and'waiting?null:() ->'in regions['drawBriefing'],
  'usesIndependentPortraitClock':'campaign.briefingSpeaking140(i)'in regions['drawBriefing'],
  'readyStopsBriefScript':'&& !(nearby != null && nearby.briefing140 && nearby.briefingReady140)'in surface,
  'cancelRestoresTitleMusic':'showNearbyLobby();music("title");'in regions['openNearby'],
  'briefFailureStopsSpeech':'if(page.equals("briefing")){NativeBridge.sound(null,62,false);closeBriefMovies();pendingScreen=null;}'in regions['openNearby']}
 assert all(routing.values()),routing
 inputs={str(f.resolve()):sha(f)for f in [a.map1,a.map2,a.extractor,a.json_jar,a.java_home/'bin/java',a.java_home/'bin/javac']};steps=[]
 def run(name,args,expected=0):
  r=subprocess.run(list(map(str,args)),capture_output=True,text=True,timeout=180);log=out/(name+'.log');log.write_text(r.stdout+r.stderr)
  step={'name':name,'exitCode':r.returncode,'logSha256':sha(log)};steps.append(step)
  for line in r.stdout.splitlines():
   if line.startswith('RESULT '):step['result']=json.loads(line[7:])
  print(name,'PASS'if r.returncode==expected else'FAIL',flush=True)
  if r.returncode!=expected:raise RuntimeError(log.read_text())
  return r.stdout+r.stderr
 chks=[]
 for i,archive in enumerate([a.map1,a.map2],1):
  chk=out/('enslavers-'+str(i)+'.chk');run('extract-'+str(i),[a.extractor,archive,'staredit/scenario.chk',chk]);chks.append(chk)
 run('compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',a.json_jar,'-d',out/'classes',*sources])
 cp=str(out/'classes')+os.pathsep+str(a.json_jar)
 run('enslavers-playback',[a.java_home/'bin/java','-cp',cp,'org.openbw.androidtest.Briefing140Test',*chks])
 run('room-briefing',[a.java_home/'bin/java','-cp',cp,'org.openbw.androidtest.RoomBriefing140Test'])
 run('retained-room',[a.java_home/'bin/java','-cp',cp,'org.openbw.androidtest.RoomMatchTest'])
 run('retained-presentation',[a.java_home/'bin/java','-cp',cp,'org.openbw.androidtest.UmsPresentation89Test'])
 if a.baseline_root:
  old=a.baseline_root/'app/src/main/java/org/openbw/androidtest/NativeCampaign.java';inputs[str(old.resolve())]=sha(old)
  # The small original-map oracle uses only the previously existing API.
  oracle=out/'BaselineBriefing140.java';oracle.write_text('package org.openbw.androidtest;import java.nio.file.*;class BaselineBriefing140{public static void main(String[]x)throws Exception{NativeCampaign c=new NativeCampaign(Files.readAllBytes(Paths.get(x[0])),0,true);c.replay();c.tick(0);if(!c.message.startsWith("EMPEROR MENGSK:"))throw new AssertionError("First authored text blocked by speaking-portrait action");}}')
  run('baseline-compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',cp,'-d',out/'baseline',old,oracle])
  text=run('baseline-reproduction',[a.java_home/'bin/java','-cp',str(out/'baseline')+os.pathsep+cp,'org.openbw.androidtest.BaselineBriefing140',chks[0]],expected=1)
  assert 'First authored text blocked by speaking-portrait action'in text
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Sources changed during run'
 assert all(sha(Path(f))==h for f,h in inputs.items()),'Inputs changed during run'
 current=(SRC/'NativeSurface.java').read_text();assert all(methods.method(current,n)==body for n,body in regions.items()),'Owned UI methods changed during run'
 report={'passed':True,'build':140,'sourceSha256':before,'extractedMethodSha256':method_hash,'inputSha256':inputs,'extractedChkSha256':{str(f):sha(f)for f in chks},'routingChecks':routing,'steps':steps,'sourcesUnchangedDuringRun':True,'physicalAndroidTested':False,'scope':'Unchanged uploaded Enslavers map CHKs decoded with native MPQ extractor; actual Java parser and playback clocks. Actual RoomMatch with delayed ordered transport, deterministic engines, 2–8 peers, UMS/EUD settings, all-reader barrier, cancel/restart/stale ready and late cancel, pause/background, disconnect, melee bypass and saved-game bypass. Specific file/state errors, optional metadata rejection and multi-peer mismatch isolation. Retained RoomMatch and UMS presentation suites. Audio backend stubbed; no physical-device or wireless claim.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
