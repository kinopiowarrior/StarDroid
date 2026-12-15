#!/usr/bin/env python3
"""Actual authored-name decoder and Android leaderboard/results name selection."""
from pathlib import Path
import argparse,hashlib,json,re,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def method(source,name):
 m=re.search(r'^  (?:(?:private|static) )?(?:String\[\]|String) '+name+r'\(',source,re.M);assert m,name
 at=source.index('{',m.start())+1;end=at;depth=1
 while depth:depth+=(source[end]=='{')-(source[end]=='}');end+=1
 return source[m.start():end]
def main():
 p=argparse.ArgumentParser();p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 src=ROOT/'app/src/main/java/org/openbw/androidtest';files=[Path(__file__),*[src/n for n in ['EudPlayerNames105.java','NativeScenarioText.java','NativeSurface.java','NativeResults.java']]];before={str(f.relative_to(ROOT)):sha(f)for f in files};surface=(src/'NativeSurface.java').read_text();results=(src/'NativeResults.java').read_text()
 java=r'''package org.openbw.androidtest;
import java.util.*;import java.nio.charset.*;
public class PlayerNames105Test {
 static int checks;static void check(boolean b,String why){checks++;if(!b)throw new AssertionError(why);}
 String liveNamesWire105="";String[] liveNames105=new String[12];boolean replayGame;Map<Integer,String>replayNames=new HashMap<>();Room nearby;Mission currentMission;Setup customSetup=new Setup();String selectedProfile="Profile";
 static class Room{String[]names=new String[8];int[]occupants=new int[8];}static class Mission{int optInt(String k,int fallback){return fallback;}}static class Setup{int firstHumanSlot(){return 0;}}
 static class NativeBridge{static String wire="";static String text(int q){return wire;}}
'''+method(surface,'authoredPlayerNames105')+method(surface,'scenarioPlayerName')+r'''
 static class Results{List<int[]>rows=new ArrayList<>();List<String>factionNames=new ArrayList<>();String playerName="Profile";String[]slotNames=new String[8],authoredNames105=new String[8];
'''+method(results,'rowName')+r'''
 }
 static String wire(int slot,String row){StringBuilder b=new StringBuilder("PLAYERS105");for(int p=0;p<12;p++)b.append('\n').append(p==slot?row:"0");return b.toString();}
 static String hex(byte[] bytes){StringBuilder s=new StringBuilder("1");for(byte b:bytes)s.append(String.format("%02x",b&255));return s.toString();}
 public static void main(String[] args){
  PlayerNames105Test h=new PlayerNames105Test();check(h.scenarioPlayerName(0).equals("Profile"),"unchanged solo identity");
  h.nearby=new Room();h.nearby.names[0]="Room";check(h.scenarioPlayerName(0).equals("Room"),"unchanged network identity");h.replayGame=true;h.replayNames.put(0,"Recorded");check(h.scenarioPlayerName(0).equals("Recorded"),"unchanged replay identity");
  for(int p=0;p<12;p++)for(String name:new String[]{"Authored","", "abcdefghijklmnopqrstuvwx","이름"}){
   NativeBridge.wire=wire(p,hex(name.getBytes(StandardCharsets.UTF_8)));String[] labels=h.authoredPlayerNames105();check(name.equals(labels[p]),"actual UTF8 or empty authored label");check(h.scenarioPlayerName(p).equals(name),"leaderboard uses authored label");
   for(int q=0;q<12;q++)if(q!=p)check(labels[q]==null,"unmodified identity overwritten");
  }
  for(String bad:new String[]{"", "PLAYERS105",wire(0,"1zz"),wire(0,"100"),wire(0,"1a"),wire(0,"2"),wire(0,"1"+"aa".repeat(25))})check(Arrays.stream(EudPlayerNames105.parse(bad)).allMatch(Objects::isNull),"malformed name view accepted");
  GameLanguage.encoding=Charset.forName("MS949");byte[] legacy=new byte[]{(byte)0xb5,(byte)0xbf,(byte)0xb8,(byte)0xcd,32,58,32,(byte)0xb9,(byte)0xe2,(byte)0xb1,(byte)0xe2};NativeBridge.wire=wire(6,hex(legacy));check(h.scenarioPlayerName(6).equals(new String(legacy,GameLanguage.encoding)),"legacy map bytes lost configured decoding");
  Results r=new Results();for(int p=0;p<8;p++){int[]row=new int[19];row[0]=p==0?1:0;row[16]=p;r.rows.add(row);r.factionNames.add("Force");r.slotNames[p]="Room";check(r.rowName(p).equals(p==0?"Profile":"Force"),"ordinary result labels changed");r.authoredNames105[p]="Edited"+p;check(r.rowName(p).equals("Edited"+p),"results ignored authored name");r.authoredNames105[p]="";check(r.rowName(p).isEmpty(),"authored empty name replaced");}
  NativeBridge.wire="";check(h.scenarioPlayerName(0).equals("Recorded"),"leaving map retained authored labels");
  System.out.println("RESULT {\"checks\":"+checks+",\"leaderboardAndResults\":true,\"actualDecoder\":true,\"initialIdentityPreserved\":true}");
 }
}
class GameLanguage{static Charset encoding=Charset.forName("windows-1252");static Charset charset(){return encoding;}}
class NativeMapInfo{static class Section{int length,offset;}static class Scan{Map<String,Section>last=new HashMap<>();}static int u16(byte[]b,int o){return 0;}static long u32(byte[]b,int o){return 0;}}
'''
 harness=out/'PlayerNames105Test.java';harness.write_text(java);steps=[]
 for name,cmd in [('compile',[a.java_home/'bin/javac','-d',out,harness,src/'EudPlayerNames105.java',src/'NativeScenarioText.java']),('controls',[a.java_home/'bin/java','-cp',out,'org.openbw.androidtest.PlayerNames105Test'])]:
  r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True);log=out/(name+'.log');log.write_text(r.stdout+r.stderr);steps.append(dict(name=name,passed=r.returncode==0,log=str(log),logSha256=sha(log)));print(log.read_text(),end='')
  if r.returncode:break
 report=dict(build=105,passed=all(s['passed']for s in steps)and before=={str(f.relative_to(ROOT)):sha(f)for f in files},sourceSha256=before,steps=steps,limits=['JNI/roster setup are doubles; no physical Android or installed Korean font claim.','Legacy character decoding uses the selected archive charset.']);a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return not report['passed']
if __name__=='__main__':raise SystemExit(main())
