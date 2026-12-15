#!/usr/bin/env python3
"""Exercise actual Android playback-control methods against a local JNI stub."""
from pathlib import Path
import argparse,hashlib,json,re,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True)
    p.add_argument('--build',type=int,default=160)
    p.add_argument('--android-jar',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    p.add_argument('--report',type=Path,required=True);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    src=ROOT/'app/src/main/java/org/openbw/androidtest';surface=(src/'NativeSurface.java').read_text()
    tracked=[Path(__file__),src/'NativeSurface.java',src/'ReplayPacing100.java',src/'MatchSetup.java']
    before={x.relative_to(ROOT).as_posix():sha(x)for x in tracked}
    def method(name):
        start=re.search(r'^  private (?:static )?(?:void|String|boolean) '+name+r'\(',surface,re.M).start()
        end=surface.index('{',start)+1;depth=1
        while depth:
            depth+=(surface[end]=='{')-(surface[end]=='}');end+=1
        return surface[start:end]
    java=r'''package org.openbw.androidtest;
import java.util.*;
public class ReplayControlsUi160Test {
 static int checks;static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
 static class RectF {float left,top,right,bottom;RectF(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}}
 static class Paint {void setColor(int c){}}static class Color {static int BLACK=0;}
 static class Canvas {void drawRect(float l,float t,float r,float b,Paint p){}}
 interface Slider {void accept(float x);}
 static class Button {RectF rect;Runnable action;boolean enabled;Slider slider;String label;
  Button(RectF r,Runnable a,boolean e){rect=r;action=a;enabled=e;}}
 static class NativeHud {static class Hit{String[] fields;Hit(String key,int index,int token){fields=new String[18];Arrays.fill(fields,"");fields[0]=key;fields[16]=""+index;fields[17]=""+token;}}
  List<Hit>hits=new ArrayList<>();NativeHud(Object art,int race,Object maps){}void close(){}Hit commandHitForSlot(int slot,String wire,int owner){return slot>=0&&slot<hits.size()?hits.get(slot):null;}}
 static class DesktopSettings {boolean gridHotkeys;static int gridSlot(int symbol){return symbol=='q'?0:symbol=='w'?1:-1;}}
 boolean replayMapControls105;DesktopSettings desktopSettings=new DesktopSettings();Object world;long clock;
 static class Campaign {void poll(){}}static class PortText {static String text(String s){return s;}}
 int logicalWidth=640,missionRace=1,cleared,restarts,statistics;boolean replayGame=true,replaySeeking;
 double accumulator;List<Button>buttons=new ArrayList<>();List<Integer>replayPlayers=Arrays.asList(0,1),replayRaces=Arrays.asList(1,2);
 int replayRecordedPlayer;Object art,commandMaps,playingReplay;Paint paint=new Paint();NativeHud hud=new NativeHud(null,1,null);Campaign campaign=new Campaign();
 void replayPanel(Canvas c,float x,float y,int w,int h){}Object replayFont(boolean big){return null;}
 void uiLine(Canvas c,String s,Object font,float x,float y,int w,int h,int align,int color){}
 boolean localObserver159(){return false;} NativeHud createHud(int race){return new NativeHud(null,race,null);}void renderWorld132(Object w,int n,long t){NativeBridge.frame(w,n,t);}void openObserverStatistics159(){statistics++;}
 void music(String s){}void clearReplayPresentation(){cleared++;}void startReplay(Object f){restarts++;}
 void replayButton(Canvas c,String label,float x,float y,int w,int h,Runnable action,boolean enabled){
  Button b=new Button(new RectF(x,y,x+w,y+h),action,enabled);b.label=label;buttons.add(b);}
 void replayActionButton(Canvas c,String label,float x,float y,int w,int h,Runnable action,boolean enabled){replayButton(c,label,x,y,w,h,action,enabled);}
'''+''.join(method(n)for n in ('replayTime','seekReplay','drawReplayControls','activateCardCommand105','replayMapHotkey105'))+r'''
 void draw(){buttons.clear();drawReplayControls(new Canvas());}
 public static void main(String[] args){
  ReplayControlsUi160Test h=new ReplayControlsUi160Test();
  for(int width:new int[]{640,800,1280}){
   h.logicalWidth=width;NativeBridge.frame=100;NativeBridge.paused=false;NativeBridge.speed=6;NativeBridge.multiplier=1;
   h.draw();check(h.buttons.size()==5,"Playback panel lost controls");
   for(Button b:h.buttons)check(b.rect.left>=0&&b.rect.right<=width&&b.rect.top>=0&&b.rect.bottom<=480,"Replay control clipping");
   h.buttons.get(1).action.run();check(NativeBridge.paused,"Pause did not reach native state");
   h.draw();check(h.buttons.get(1).label.equals("Play"),"Pause label read stale Java state");
   h.buttons.get(1).action.run();check(!NativeBridge.paused,"Play did not reach native state");
   for(int rate:new int[]{2,4,8,1}){h.accumulator=100;h.buttons.get(2).action.run();check(NativeBridge.multiplier==rate&&h.accumulator==0,"Existing rate cycle changed");h.draw();check(h.buttons.get(2).label.equals(rate+"x"),"Rate label read stale local state");}
   NativeBridge.paused=true;NativeBridge.multiplier=4;h.buttons.get(0).slider.accept(.5f);
   check(NativeBridge.target==500&&NativeBridge.paused&&NativeBridge.multiplier==4&&h.replaySeeking&&h.accumulator==0,"Seeking lost native pause/rate");
   NativeBridge.frame=1000;NativeBridge.seeking=false;NativeBridge.paused=true;h.draw();h.buttons.get(1).action.run();check(NativeBridge.paused,"End of replay resumed past end");
   NativeBridge.owner=-1;h.buttons.get(3).action.run();check(NativeBridge.owner==0,"Replay viewpoint control broke");
   check(h.buttons.get(4).label.equals("Statistics")&&h.buttons.get(4).rect.top==452,"Statistics must replace Restart in panel");h.buttons.get(4).action.run();check(h.statistics>0&&h.restarts==0,"Statistics restarted replay");
  }
  NativeBridge.speed=0;NativeBridge.multiplier=1;h.draw();check(h.buttons.get(2).label.equals("0.25x"),"Native slow speed did not reach UI");
  NativeBridge.authored=true;NativeBridge.wire="Unit\n\tPause";h.draw();check(h.buttons.size()==6,"Authored replay control toggle absent");
  h.buttons.get(0).action.run();h.draw();check(h.replayMapControls105&&h.buttons.size()==1&&h.buttons.get(0).label.equals("Replay controls"),"Map controls did not expose HUD grid");
  NativeHud.Hit hit=new NativeHud.Hit("",2,12345);h.hud.hits.add(hit);NativeBridge.commands=0;
  check(h.activateCardCommand105(hit)&&NativeBridge.commands==1&&NativeBridge.lastA==2&&NativeBridge.lastB==12345,"Unbound authored button lost exact token");
  hit.fields[16]="invalid";h.activateCardCommand105(hit);check(NativeBridge.commands==1,"Malformed command index dispatched");hit.fields[16]="2";
  h.desktopSettings.gridHotkeys=true;check(h.replayMapHotkey105('q')&&NativeBridge.commands==2,"Replay grid hotkey did not dispatch");check(!h.replayMapHotkey105('x'),"Unknown grid key consumed");
  h.desktopSettings.gridHotkeys=false;hit.fields[0]="p";check(h.replayMapHotkey105('p')&&NativeBridge.commands==3,"Authored letter did not dispatch");h.hud.hits.add(new NativeHud.Hit("p",1,7));check(!h.replayMapHotkey105('p'),"Ambiguous authored shortcut dispatched");
  h.replayMapControls105=false;h.activateCardCommand105(hit);check(NativeBridge.commands==3,"Hidden replay card dispatched");
  h.replayGame=false;check(!h.activateCardCommand105(hit),"Ordinary bound live button lost native key path");hit.fields[0]="";check(h.activateCardCommand105(hit)&&NativeBridge.commands==4&&NativeBridge.frames==1,"Live unbound authored row not dispatched/refreshed");
  h.replayGame=true;h.replayMapControls105=true;NativeBridge.wire="Unit";h.draw();check(!h.replayMapControls105&&h.buttons.size()==5,"Stale authored replay mode stuck open");
  System.out.println("PASS ReplayControlsUi160Test "+checks+" production control interaction checks at3 widths; drawing/JNI stubs, no physical Android claim");
 }
}
class NativeBridge {
 static int frame=100,end=1000,target,owner=-1,speed=6,multiplier=1;static boolean paused,seeking,authored;static String wire="Unit";static int commands,lastA,lastB,frames;
 static String text(int q){return wire;}static void frame(Object w,int n,long t){frames++;}
 static int value(int q,int n){return q==41?(authored?1:0):q==8?frame:q==26?end:q==27?owner:q==28?(seeking?1:0):q==29?target:q==46?(paused?1:0):q==47?speed:q==48?multiplier:0;}
 static void command(int op,int a,int b,int c,int d){if(op==35){commands++;lastA=a;lastB=b;}else if(op==31)owner=a;else if(op==41){if(a==0&&(frame<end||seeking))paused=!paused;else if(a==3){multiplier=speed==6&&multiplier<8?multiplier*2:1;speed=6;}}}
 static void replaySeek(int next){target=next;seeking=target!=frame;}
}
'''
    harness=out/'ReplayControlsUi160Test.java';harness.write_text(java);steps=[]
    for name,cmd in [('compile',[a.java_home/'bin/javac','-cp',a.android_jar,'-d',out,harness,src/'ReplayPacing100.java',src/'MatchSetup.java']),
                     ('controls',[a.java_home/'bin/java','-cp',out,'org.openbw.androidtest.ReplayControlsUi160Test'])]:
        result=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=120);log=out/(name+'.log');log.write_text(result.stdout+result.stderr)
        steps.append(dict(name=name,passed=result.returncode==0,log=str(log),logSha256=sha(log)));print(log.read_text(),end='')
        if result.returncode:raise RuntimeError(name+' failed')
    report=dict(build=a.build,passed=before=={x.relative_to(ROOT).as_posix():sha(x)for x in tracked},sourceSha256=before,
        generatedHarnessSha256=sha(harness),physicalAndroid=False,results=steps,
        scope='Production replay panel/map-card toggle, exact-token touch, unbound rows and authored/grid hotkeys; drawing/native bridge mocked. Native behavior and original font metrics have separate gates.')
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return not report['passed']
if __name__=='__main__':raise SystemExit(main())
