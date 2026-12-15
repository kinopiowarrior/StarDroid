#!/usr/bin/env python3
"""Run the production CHK, language, leaderboard and replay UI code on a host JVM."""
from pathlib import Path
import hashlib,json,os,re,shutil,subprocess

root=Path(__file__).resolve().parents[1]
out=root/'build-native/ums-presentation89';out.mkdir(parents=True,exist_ok=True)
src=root/'app/src/main/java/org/openbw/androidtest'
names = """NativeMapInfo NativeScenarioText NativeCampaign MapExpansion116 GameLanguage
GameLocales149 InstalledLanguageKeys149 LocaleAvailability150 LaunchTiming205 ImportGeneration160
CampaignVoiceIndex207 PortText StockText143 ClassicLayouts140 NativeData ProjectFiles CampaignData
CampaignCatalog StoryScript151 UmsLeaderboard MatchOutcome""".split()
files=[src/(name+'.java') for name in names]+[root/'tests/UmsPresentation89Test.java']
surface=(src/'NativeSurface.java').read_text(encoding='utf-8')
def method(name):
    start=re.search(r'^  private void '+name+r'\(',surface,re.M).start();end=surface.index('{',start)+1;depth=1
    while depth:
        if surface[end]=='{':depth+=1
        elif surface[end]=='}':depth-=1
        end+=1
    return surface[start:end].replace('private void','void',1)
harness=out/'UmsReplayUi89Harness.java'
harness.write_text('''package org.openbw.androidtest;import java.io.*;import java.util.*;import org.json.*;
final class UmsReplayUi89Harness {
 Object statisticsSession195,observerStats159;
 int observerStatsAt159;
 boolean replayMapControls105;
 NativeCampaign campaign;NativeHud hud;Object art,commandMaps,world;JSONObject currentMission;
 boolean replayValid=true,replayGame,replayMapSettings,replayReturnExpansion,expansion,replaySeeking,activeGame,replayExpansion,multiplayerGame,multiplayerSaves,startupTips,instant;
 int replayControlRevision100=-1,replayRecordedPlayer,missionCode,missionRace,lastOutcome,errorSeq;double clock,accumulator,lastTime;
 String commandError="",page="",modal="",failure="",leaderboardWire="";UmsLeaderboard leaderboard;File playingReplay,activeMapSource;
 List<Integer>replayPlayers=new ArrayList<>(),replayRaces=new ArrayList<>();Replays replays=new Replays();
 static class Replays {byte[] read(File file){return new byte[]{1};}}
 boolean requireCurrentImports160(){return true;}
 void prepareBattlefield204(){}
 NativeHud createHud(int race){return new NativeHud(art,race,commandMaps);}
 void renderWorld132(Object target,int steps,double time){NativeBridge.frame(target,steps,time);}
 void selectReplay(File file){}void closeGlue(){}void closeNearby(){}void closeBriefMovies(){}void releaseSavedMap(){}void resizeWorld(){}void syncControls(){}void music(String phase){}void cancelGesture(){}void showReplays(){}void replayMessage(String message){failure=message;}
'''+ '\n'.join(method(name) for name in ['startReplay','seekReplay','clearReplayPresentation'])+'''
}
final class NearbyProtocol {static final int MAX_MAP=64*1024*1024;}
final class NativeMapArchive {static void inspect(File file,long max){throw new AssertionError("Unexpected map import");}}
final class NativeHud {final int race;NativeHud(Object art,int race,Object commands){if(race<0||race>2)throw new IllegalArgumentException("Invalid HUD race");this.race=race;}void close(){}}
''',encoding='utf-8',newline='\n')
files += [harness,root/'tests/UmsReplayUi89Test.java']
jar=root/'build-native/json-20240303.jar'
java=Path(os.environ['JAVA_HOME'])/'bin'/('java.exe' if os.name=='nt' else 'java') if os.environ.get('JAVA_HOME') else shutil.which('java')
if not java:raise SystemExit('Set JAVA_HOME to a JDK before running this test.')
compiler=Path(java).with_name('javac.exe' if os.name=='nt' else 'javac')
subprocess.run([str(compiler),'-encoding','UTF-8','--release','8','-proc:none','-nowarn','-classpath',str(jar),'-d',str(out),*map(str,files)],check=True)
output=[]
for test in ['UmsPresentation89Test','UmsReplayUi89Test']:
    run=subprocess.run([str(java),'-cp',str(out)+os.pathsep+str(jar),'org.openbw.androidtest.'+test],text=True,encoding='utf-8',capture_output=True)
    print(run.stdout+run.stderr,end='',flush=True);run.check_returncode();output.append(run.stdout)
report={'passed':True,'physicalDevices':False,'output':''.join(output),'sourceSha256':{str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in files+[src/'NativeSurface.java',Path(__file__)]}}
(root/'validation/ums-presentation89.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
