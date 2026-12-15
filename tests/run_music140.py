#!/usr/bin/env python3
"""Verify automatic legacy/modern theme order using production playback methods."""
import argparse, hashlib, json, re, subprocess
from pathlib import Path
from run_map_details92 import extract_method
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/music140.json');a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True);src=a.output/'src';src.mkdir(exist_ok=True);prod=ROOT/'app/src/main/java/org/openbw/androidtest';surface=(prod/'NativeSurface.java').read_text();methods={}
 for name in ['music','musicTrack140','advanceMusic','canNextMusicTrack','nextMusicTrack']:
  m=re.search(r'^  (?:private|static) (?:void|boolean|int) '+name+r'\(',surface,re.M);assert m,name;methods[name]=extract_method(surface,m)
 stub='''package org.openbw.androidtest;import java.util.*;class NativeBridge{
 static Map<String,byte[]>fixtures=new HashMap<>();static boolean active,loop,missingAll,missingExpansion,failOriginal,modern;static int starts,seeks,position,slot;static byte[] asset(int s,String n){if(missingAll||missingExpansion&&s==6)return null;if(s==5&&failOriginal)throw new IllegalStateException("damaged original");byte[]b=fixtures.get(s+":"+n);if(b!=null){slot=s;return b;}if(n.endsWith("4.wav")&&!modern)return null;slot=s;return new byte[]{1};}
 static void sound(byte[]b,int channel,boolean repeat){active=b!=null;loop=repeat;position=0;++starts;}static boolean playing(int channel){return active;}static int value(int id,int channel){return position;}static double soundPosition(int channel){return position;}static void seekSound(int channel,int pos){position=pos;++seeks;}
}'''
 harness='''package org.openbw.androidtest;import java.util.*;public class Music79Test{
 int musicIndex,missionRace,musicThemeBoundary;boolean expansion,currentMusicExpansion,muted;float music=1;String musicPhase="",currentMusicPath="",failure="";final HashMap<String,Integer>musicThemeStarts=new HashMap<>();final HashMap<String,Boolean>separateMusicThemes140=new HashMap<>();Runnable nextAction=this::nextMusicTrack;
 void play(String p){music(p);}void finish(){NativeBridge.active=false;advanceMusic();}boolean nextButton(){boolean enabled=canNextMusicTrack();if(enabled)nextAction.run();return enabled;}
'''+''.join(methods.values())+'''
 static int checks;static void need(boolean b,String m){++checks;if(!b)throw new AssertionError(m);}
 public static void main(String[]args)throws Exception{MusicBundle140Test.run();
  MusicThemesTest.runSynthetic();NativeBridge.modern=true;NativeBridge.failOriginal=false;NativeBridge.missingExpansion=false;
  for(boolean modern:new boolean[]{false,true})for(boolean expansion:new boolean[]{false,true})for(int race=0;race<3;++race){
   NativeBridge.modern=modern;NativeBridge.active=false;Music79Test h=new Music79Test();h.expansion=expansion;h.missionRace=race;String r=new String[]{"zerg","terran","protoss"}[race];
   h.play("game");for(int i=0;i<12;++i){int track=modern&&expansion?(i+3)%4+1:i%3+1;need(h.currentMusicPath.equals("music/"+r+track+".wav"),"wrong full theme cycle");need(h.musicThemeBoundary==0,"separate Ogg theme gained embedded WAV boundary");int starts=NativeBridge.starts;NativeBridge.position=1234;h.play("game");need(NativeBridge.starts==starts&&NativeBridge.position==1234,"same theme restarted");if(i%2==0)h.finish();else need(h.nextButton(),"manual Next track rejected");}
   for(String phase:new String[]{"title","briefing","victory","defeat"}){h.play(phase);String previous=h.currentMusicPath;need(!h.nextButton()&&previous.equals(h.currentMusicPath),"theme advance escaped game phase");}
  }
  System.out.println("RESULT {\\"passed\\":true,\\"modernRoutingChecks\\":"+checks+",\\"legacyThemeSyntheticChecks\\":true}");
 }
}'''
 files={'Music79Test.java':harness,'NativeBridge.java':stub,'MusicThemes.java':(prod/'MusicThemes.java').read_text(),'MusicThemesTest.java':(ROOT/'tests/MusicThemesTest.java').read_text(),'MusicData.java':(prod/'MusicData.java').read_text(),'MusicBundle140Test.java':(ROOT/'tests/MusicBundle140Test.java').read_text()}
 for n,v in files.items():(src/n).write_text(v)
 classes=a.output/'classes';classes.mkdir(exist_ok=True)
 for i,cmd in enumerate([[str(a.java_home/'bin/javac'),'--release','8','-cp',str(a.json_jar),'-d',str(classes),*map(str,src.glob('*.java'))],[str(a.java_home/'bin/java'),'-cp',str(classes)+':'+str(a.json_jar),'org.openbw.androidtest.Music79Test']]):
  r=subprocess.run(cmd,text=True,capture_output=True,timeout=60);(a.output/f'step-{i}.log').write_text(r.stdout+r.stderr);assert r.returncode==0,r.stdout+r.stderr
 result=json.loads(next(x[7:]for x in r.stdout.splitlines()if x.startswith('RESULT ')));result.update(testedBuild=140,extractedMethodSha256={'app/src/main/java/org/openbw/androidtest/NativeSurface.java#'+n:hashlib.sha256(s.encode()).hexdigest()for n,s in methods.items()},sourceSha256={str(f.relative_to(ROOT)):sha(f)for f in [prod/'MusicData.java',prod/'MusicThemes.java',ROOT/'tests/MusicThemesTest.java',ROOT/'tests/MusicBundle140Test.java',Path(__file__),ROOT/'tests/run_map_details92.py']},physicalAndroidTested=False,scope='Production music/next/automatic advance with controlled archive/playback boundary. All three races, original/BW, legacy combined WAV and separate modern fourth-theme sequences; retained synthetic waveform boundary checks. Audio codec output is outside this routing gate.');a.report.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
