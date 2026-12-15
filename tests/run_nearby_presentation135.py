#!/usr/bin/env python3
"""Run the production Nearby prepare/restore/start callbacks with counted HUD ownership."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, re, subprocess
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/nearby-presentation135.json');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 spec=importlib.util.spec_from_file_location('extract',ROOT/'tests/run_lobby_ui94.py');extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
 surface=SRC/'NativeSurface.java';text=surface.read_text();nearby=extract.method(text,'openNearby')
 regions={name:extract.extract_method(nearby,re.search(r'^ +public [^{};\n]+\b'+name+r'\(',nearby,re.M))for name in ['prepare','restore','started','reloading']}
 program=r'''package org.openbw.androidtest;
import java.io.*;
public class NearbyPresentation135Harness {
 static int checks,created,closed,entered,policies;static void check(boolean b,String s){checks++;if(!b)throw new AssertionError(s);}
 File cache=new File("cache"),activeMapSource;String nearbyStage="lobby",commandError="x",modal="";
 byte[][] sessionNames;int sessionHost=0,missionCode,missionRace,lastOutcome,errorSeq,movingSlot;double speed;
 boolean activeGame,multiplayerGame,multiplayerSaves,expansion,instant,nearbyExpansion;Object currentMission;
 MatchSetup nearbySetup;NativeCampaign campaign;NativeHud hud;
 void inspectMap(File f){}void validateCustomSetup(MatchSetup s,boolean multi){}void releaseSavedMap(){}
 void applyInterfaceGraphicsPolicy(){policies++;}
 void showNearbyLobby(){nearbyStage="lobby";}void closeChat(){}
 NativeHud createHud(int race){check(!activeGame,"HUD built after simulation became active");created++;return new NativeHud(race);}
 void startMission(){check(activeGame&&hud!=null,"Mission entered without its final HUD");check(hud.race==missionRace,"Wrong race console");entered++;}
 /* METHODS */
 public static void main(String[] args)throws Exception{
  NearbyPresentation135Harness h=new NearbyPresentation135Harness();NativeHud old=new NativeHud(2);h.hud=old;
  MatchSetup settings=new MatchSetup();
  for(int race=0;race<3;race++)for(int i=0;i<5;i++){
   settings.races[0]=race;settings.useMapSettings=i%2==0;int before=created;
   long[] result=h.prepare(new byte[16],settings,0,true);
   check(result[0]==123&&result[1]==456,"Prepare hash changed");
   check(created==before&&h.hud==null,"Lobby edit built or retained an invisible HUD");
   check(!h.activeGame&&h.missionRace==race&&h.multiplayerGame,"Lobby state changed");
  }
  check(old.closed&&closed==1,"Old HUD was not closed exactly once");check(policies==15,"EUD/HD policy lost during preparation");
  h.restore(new byte[8]);check(NativeBridge.restores==1&&settings.restoreChecks==1,"Saved state compatibility check lost");
  h.started();check(created==1&&entered==1&&h.hud.race==2,"Final match did not construct one HUD");
  NativeHud running=h.hud;h.reloading();check(!h.activeGame&&h.modal.isEmpty()&&h.nearbyStage.equals("lobby"),"Reload did not enter lobby");
  settings.races[0]=0;h.prepare(new byte[16],settings,0,false);check(running.closed&&h.hud==null&&created==1,"Reload rebuilt before start");
  h.restore(new byte[8]);h.started();check(created==2&&entered==2&&h.hud.race==0,"Resumed race/HUD stale");
  System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"lobbyPreparations\":16,\"hudCreations\":"+created+",\"actualStarts\":"+entered+"}");
 }
}
class MatchSetup {int[] races={1},controllers={1},teams={1},colors={0};int difficulty,matchOptions113,restoreChecks;boolean freeForAll,teamGame,heroMode,useMapSettings;int frameMs(){return 42;}int nativeEudTiming(){return 1;}int nativeEudOptions109(){return 1;}void validateRestoredEudOptions109(int value){restoreChecks++;}}
class NativeData {static File nearbyMap(byte[] b,File f){return new File(f,"map.scx");}}
class MapExpansion116 {static int classify(byte[] data){return 0;}static void require(int type,boolean expansion){}}
class NativeCampaign {NativeCampaign(byte[] b,int slot,boolean ums){}}
class NativeHud {final int race;boolean closed;NativeHud(int race){this.race=race;}void close(){if(closed)throw new AssertionError("HUD closed twice");closed=true;NearbyPresentation135Harness.closed++;}}
class NativeBridge {static int restores;static void multiplayerRestore(byte[] state){restores++;}static int value(int query,int index){return 1;}static byte[] mapScenario(String path){return new byte[0];}static void endGame(){}static void open(int slot,String path){}static long[] configuredInit(Object... args){return new long[]{123,456};}static byte[] chk(){return new byte[0];}}
'''.replace('/* METHODS */','\n'.join(regions.values()))
 tracked=[surface,Path(__file__),ROOT/'tests/run_lobby_ui94.py'];before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 source=out/'NearbyPresentation135Harness.java';source.write_text(program)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-d',str(out/'classes'),str(source)],check=True)
 result=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(out/'classes'),'org.openbw.androidtest.NearbyPresentation135Harness'],capture_output=True,text=True)
 print(result.stdout+result.stderr);result.check_returncode();record=json.loads(next(line[7:]for line in result.stdout.splitlines()if line.startswith('RESULT ')))
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Sources changed during test'
 record.update(sourceSha256=before,testedRegionSha256={name:hashlib.sha256(code.encode()).hexdigest()for name,code in regions.items()},sourcesUnchangedDuringRun=True,physicalAndroidTested=False,scope='Verbatim NativeSurface Nearby prepare/restore/started/reloading callback bodies execute against counted HUD/native adapters. Confirms deferred HUD ownership, final race, policy updates, restore validation and activation order. Full native preparation and RoomMatch transport have separate gates; no device latency claim.')
 a.report.write_text(json.dumps(record,indent=2)+'\n')
if __name__=='__main__':main()
