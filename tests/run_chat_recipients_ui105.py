#!/usr/bin/env python3
"""Run production recipient choice and extracted Android chat lifecycle methods."""
from pathlib import Path
import argparse,hashlib,json,re,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def extract(source,name):
 m=re.search(r'^  private (?:boolean|void) '+name+r'\(',source,re.M);assert m,name
 end=source.index('{',m.start())+1;depth=1
 while depth:depth+=(source[end]=='{')-(source[end]=='}');end+=1
 return source[m.start():end]
def main():
 p=argparse.ArgumentParser();p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 src=ROOT/'app/src/main/java/org/openbw/androidtest';files=[Path(__file__),src/'EudChat105.java',src/'NativeSurface.java'];before={str(f.relative_to(ROOT)):sha(f) for f in files};surface=(src/'NativeSurface.java').read_text()
 methods='\n'.join(extract(surface,n)for n in ['soloEudChat96','eudChatGame101','cycleEudChat105','openChat','closeChat','sendChat'])
 java=r'''package org.openbw.androidtest;
import java.util.*;
public class ChatRecipients105Test {
 static int checks;static ArrayList<String> calls=new ArrayList<>();
 static void check(boolean v,String why){checks++;if(!v)throw new AssertionError(why+" "+calls);}
 static void expect(String... a){check(calls.equals(Arrays.asList(a)),"call ordering");calls.clear();}
 boolean activeGame=true,replayGame,chatEditing;String page="game",chatDraft="";Object eudInput95=new Object();
 EudChat105 eudChat105=new EudChat105();Room nearby;Activity activity=new Activity();Input chatInput=new Input();
 static class Room{boolean closed;void say(String text){calls.add("broadcast:"+text);}}
 static class RoomProtocol{static String chat(String s){return s.trim();}}
 static class Activity{void runOnUiThread(Runnable r){r.run();}<T>T getSystemService(Class<T> c){return null;}}
 static class Input{void clear(){}}Object getWindowToken(){return null;}void showTextKeyboard(Input i){}
 void clearEudInput95(){calls.add("clear");}
 static class NativeBridge{static int roster=7;static int value(int q,int n){return q==57?roster:0;}
 static void command(int op,int a,int b,int c,int d){calls.add(op+":"+a+":"+b);}
 static void eudChat(byte[] b){calls.add("ordered:"+new String(b,java.nio.charset.StandardCharsets.UTF_8));}}
'''+methods+r'''
 public static void main(String[] args){
  for(int mask=1;mask<256;mask++)for(int owner=0;owner<8;owner++)if((mask&(1<<owner))!=0){
   int roster=mask|(owner<<8);EudChat105 c=new EudChat105();check(c.mode()==2&&c.mask(roster)==255,"default all");c.cycle(roster);check(c.mode()==3,"allied choice");
   for(int player=0;player<8;player++)if((mask&(1<<player))!=0){c.cycle(roster);check(c.mode()==4&&c.mask(roster)==((1<<player)|(1<<owner)),"selected recipient and own echo");}
   c.cycle(roster);check(c.mode()==2,"cycle wraps to all");c.cycle(roster);c.cycle(roster);c.validate(0);check(c.mode()==2,"departed recipient reset");
  }
  ChatRecipients105Test h=new ChatRecipients105Test();h.openChat();expect("clear","42:1:0");h.closeChat();expect("42:0:0");
  h.nearby=new Room();h.openChat();expect("clear","45:2:255");h.openChat();expect();
  h.cycleEudChat105();expect("45:3:255");h.cycleEudChat105();expect("45:4:1");h.cycleEudChat105();expect("45:4:3");
  h.chatDraft="private";h.sendChat();expect("ordered:private","42:0:0");check(!h.chatEditing&&h.chatDraft.isEmpty(),"send closes");
  h.openChat();expect("clear","45:4:3");h.closeChat();expect("42:0:0");NativeBridge.roster=1;h.openChat();expect("clear","45:2:255");h.closeChat();expect("42:0:0");
  h.activeGame=false;h.page="lobby";h.openChat();expect("clear");h.chatDraft="lobby";h.sendChat();expect("broadcast:lobby");h.closeChat();expect();
  h.activeGame=true;h.page="game";h.eudInput95=null;h.openChat();expect("clear");h.chatDraft="ordinary";h.sendChat();expect("broadcast:ordinary");
  h.eudInput95=new Object();h.replayGame=true;h.openChat();expect("clear");h.chatDraft="viewer";h.sendChat();expect("broadcast:viewer");
  System.out.println("RESULT {\"checks\":"+checks+",\"actualMethods\":6,\"recipientChoices\":true,\"orderedNoBroadcastLeak\":true}");
 }
}
'''
 harness=out/'ChatRecipients105Test.java';harness.write_text(java);stub=out/'android/view/inputmethod/InputMethodManager.java';stub.parent.mkdir(parents=True,exist_ok=True);stub.write_text('package android.view.inputmethod; public class InputMethodManager {public void hideSoftInputFromWindow(Object o,int f){} public void restartInput(Object o){}}')
 steps=[]
 for name,cmd in [('compile',[a.java_home/'bin/javac','-d',out,harness,stub,src/'EudChat105.java']),('controls',[a.java_home/'bin/java','-cp',out,'org.openbw.androidtest.ChatRecipients105Test'])]:
  z=subprocess.run(list(map(str,cmd)),capture_output=True,text=True);text=z.stdout+z.stderr;log=out/(name+'.log');log.write_text(text);row=dict(name=name,passed=z.returncode==0,log=str(log),logSha256=sha(log));steps.append(row)
  for line in text.splitlines():
   if line.startswith('RESULT '):row['summary']=json.loads(line[7:])
  print(text,end='')
  if z.returncode:break
 report=dict(build=105,passed=all(s['passed'] for s in steps)and before=={str(f.relative_to(ROOT)):sha(f)for f in files},sourceSha256=before,steps=steps,generatedHarnessSha256=sha(harness),limits=['Native JNI and Android keyboard are doubles; physical phone input remains separate.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return not report['passed']
if __name__=='__main__':raise SystemExit(main())
