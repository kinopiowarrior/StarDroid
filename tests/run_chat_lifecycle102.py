#!/usr/bin/env python3
"""Run actual extracted Android chat lifecycle methods with bounded UI/JNI doubles."""
from pathlib import Path
import argparse,hashlib,json,re,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def method(source,name):
 m=re.search(r'^  (?:private )?(?:boolean|void) '+name+r'\([^\n]*\)\s*\{',source,re.M);assert m,name
 end=m.end();depth=1
 while depth:
  if source[end]=='{':depth+=1
  elif source[end]=='}':depth-=1
  end+=1
 return source[m.start():end]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,required=True);p.add_argument('--jdk',type=Path);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 sourcefile=ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java';source=sourcefile.read_text();digest=sha(sourcefile)
 methods='\n'.join(method(source,n)for n in ['refreshEudInput95','clearEudInput95','soloEudChat96','eudChatGame101','openChat','closeChat','sendChat','resetDesktopInput','startMission'])
 # The real lifecycle entry points remain wired to these tested methods.
 assert 'clearEudInput95();'in method(source,'suspend')
 assert 'clearEudInput95();'in method(source,'openMenu')
 assert 'if(eudChatGame101())NativeBridge.command(42,0,0,0,0);'in method(source,'startMission')
 assert 'enqueue(this::closeChat)'in source and 'public boolean onKeyPreIme('in source
 activity=(ROOT/'app/src/main/java/org/openbw/androidtest/MainActivity.java').read_text()
 assert 'else resetPhysicalInput();'in activity and 'game.resetDesktopInput();'in activity
 java='''import java.util.*;
public final class ChatLifecycle101 {
 static int checks;static final ArrayList<String> calls=new ArrayList<>();
 static void need(boolean okay,String why){++checks;if(!okay)throw new AssertionError(why+" calls="+calls);}
 static void expect(String... expected){need(calls.equals(Arrays.asList(expected)),"ordered calls");calls.clear();}
 boolean activeGame,replayGame,chatEditing,eudAllKeys95;String page="game",chatDraft="";int eudKeyPage95;EudInput95 eudInput95=new EudInput95();
 final boolean[] eudTouchHeld95=new boolean[256];Room nearby;final Activity activity=new Activity();final Input chatInput=new Input();
 Campaign campaign;Hud hud;String hint="",modal="";boolean startupTips,orderLines;Prefs prefs=new Prefs();double accumulator;long lastTime;
 static class Campaign{void enterMission(){}}static class Hud{int transmissionType;boolean transmissionTalk;}static class Prefs{boolean getBoolean(String key,boolean value){return value;}}
 void closeBriefMovies(){}void closeGlue(){}void resizeWorld(){}void music(String track){}
 final ArrayList<Runnable> queue=new ArrayList<>();void enqueue(Runnable r){queue.add(r);}void drain(){for(Runnable r:new ArrayList<>(queue))r.run();queue.clear();}
 void resetDesktop(boolean b){}Object getWindowToken(){return null;}void showTextKeyboard(Input text){}
 static class Input{void clear(){}}
 static class Activity{void runOnUiThread(Runnable r){r.run();}<T>T getSystemService(Class<T> c){return null;}}
 static class EudInput95{static EudInput95 parse(byte[] b){return new EudInput95();}}
 static class Room{boolean closed;void say(String text){calls.add("say:"+text);}}
 static class RoomProtocol{static String chat(String text){return text.trim();}}
 static class NativeBridge{static void command(int op,int a,int b,int c,int d){calls.add(op+":"+a);}static int value(int id,int key){return id==41?1:0;}static byte[] chk(){return new byte[0];}static void sound(Object resource,int channel,boolean loop){}static void eudChat(byte[] text){calls.add("chat:"+new String(text,java.nio.charset.StandardCharsets.UTF_8));}}
'''+methods+'''
 public static void main(String[] args){
  ChatLifecycle101 c=new ChatLifecycle101();c.activeGame=true;
  c.openChat();need(c.chatEditing,"open state");expect("40:0","42:1");c.openChat();expect();
  c.closeChat();need(!c.chatEditing,"cancel state");expect("42:0");c.closeChat();expect();
  c.openChat();calls.clear();c.chatDraft="sent";c.sendChat();need(!c.chatEditing&&c.chatDraft.isEmpty(),"submit closes editor");expect("chat:sent","42:0");
  c.openChat();calls.clear();c.chatDraft=" ";c.sendChat();need(!c.chatEditing,"empty Return closes editor");expect("42:0");
  c.clearEudInput95();need(!c.chatEditing,"menu/reset closes local editor");expect("40:0");
  c.openChat();calls.clear();c.resetDesktopInput();need(c.chatEditing,"focus reset must run on render queue");expect();c.drain();need(!c.chatEditing,"focus/surface reset closes editor");expect("42:0","40:0");
  c.refreshEudInput95();expect("42:0"); // restored world gets ordered close; no direct state write
  c.nearby=new Room();c.openChat();expect("40:0","42:1");c.chatDraft="network";c.sendChat();expect("say:network","42:0");
  c.activeGame=false;c.page="lobby";c.openChat();need(c.chatEditing,"lobby still has chat");expect();c.closeChat();expect();
  c.activeGame=true;c.page="game";c.replayGame=true;c.openChat();expect();c.closeChat();expect();
  c.replayGame=false;c.eudInput95=null;c.openChat();expect();c.closeChat();expect();
  c.nearby=null;c.openChat();need(!c.chatEditing,"unsupported offline chat cannot open");expect();
  c.nearby=new Room();c.page="lobby";c.startMission();need(c.page.equals("game"),"resume entered game");expect("42:0","19:0");
  c.page="lobby";c.replayGame=true;c.startMission();expect("19:0");
  System.out.println("RESULT {\\"checks\\":"+checks+",\\"actualExtractedMethods\\":9,\\"orderedLifecycle\\":true}");
 }
}
'''
 stub=out/'android/view/inputmethod/InputMethodManager.java';stub.parent.mkdir(parents=True,exist_ok=True);stub.write_text('package android.view.inputmethod; public class InputMethodManager { public void hideSoftInputFromWindow(Object o,int f){} public void restartInput(Object o){} }\n')
 src=out/'ChatLifecycle101.java';src.write_text(java);results=[]
 for command in [[str(a.jdk/'bin/javac')if a.jdk else'javac','-d',str(out),str(stub),str(src)],[str(a.jdk/'bin/java')if a.jdk else'java','-cp',str(out),'ChatLifecycle101']]:
  r=subprocess.run(command,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT);results.append(dict(command=command,exitCode=r.returncode,output=r.stdout));print(r.stdout,end='')
  if r.returncode:break
 report=dict(build=102,passed=all(r['exitCode']==0 for r in results)and sha(sourcefile)==digest,sourcePath=str(sourcefile.relative_to(ROOT)),sourceSha256=digest,actualMethods=9,results=results,limits=['UI and JNI are bounded doubles; does not emulate Android IME/window delivery or physical input.','Native state/modes/network/replay are verified by the separate native chat suite.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed']else 1

# Candidate102 retains prior assertions and records all transitive native inputs.
from retained_sources102 import augment_sources102

if __name__=='__main__':raise SystemExit(main())
