#!/usr/bin/env python3
"""Feed actual native Poker card wires to production NativeHud slot binding."""
from pathlib import Path
import argparse,datetime,hashlib,json,re,subprocess
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def extract(text,name):
 m=re.search(r'^  (?:private )?(?:static )?[\w<>\[\]]+ '+name+r'\(',text,re.M);assert m,name
 end=text.index('{',m.end())+1;depth=1
 while depth:
  if text[end]=='{':depth+=1
  elif text[end]=='}':depth-=1
  end+=1
 return text[m.start():end]
def main():
 p=argparse.ArgumentParser();p.add_argument('--java-home',type=Path,required=True);p.add_argument('--native-report',type=Path,default=ROOT/'validation/eud-poker111.json');p.add_argument('--output',type=Path,default=ROOT/'build-native/poker-card-ui111');p.add_argument('--report',type=Path,default=ROOT/'validation/poker-card-ui111.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 report=json.loads(a.native_report.read_text());assert report['passed'] and report['build']==111
 paths=[Path(r['bannerCard'])for r in report['runs']];assert len(paths)==4
 for row,path in zip(report['runs'],paths):assert sha(path)==row['bannerCardSha256']
 tracked=[SRC/'NativeHud.java',SRC/'CommandSlots.java',SRC/'GameLanguage.java',SRC/'NativeBridge.java',Path(__file__)];before={str(x.relative_to(ROOT)):sha(x)for x in tracked}
 text=(SRC/'NativeHud.java').read_text();methods='\n'.join(extract(text,n)for n in ('number','commandBindings','commandHitForSlot','map'))
 files={'org/openbw/androidtest/NativeHud.java':'package org.openbw.androidtest;import java.util.*;import org.json.JSONObject; final class NativeHud {String previous="";int page;JSONObject maps=new JSONObject();static class Hit{int slot=-1;String[]fields;boolean more;}\n'+methods+'\n}',
 'org/openbw/androidtest/NativeBridge.java':'package org.openbw.androidtest;final class NativeBridge{static int value(int a,int b){return 0;}static byte[] archiveText(String path){return null;}}',
 'org/json/JSONObject.java':'package org.json;public final class JSONObject {public JSONObject optJSONObject(String key){throw new AssertionError("Authored slot unexpectedly needs a fallback map");}public int optInt(String key,int fallback){return fallback;}}',
 'org/openbw/androidtest/PokerCard111.java':r'''package org.openbw.androidtest;import java.nio.file.*;public final class PokerCard111 {
 static int checks;static void need(boolean v,String m){checks++;if(!v)throw new AssertionError(m);}
 public static void main(String[]args)throws Exception {for(String file:args){String wire=GameLanguage.decode(Files.readAllBytes(Paths.get(file)));NativeHud hud=new NativeHud();
  int count=0;for(int slot=0;slot<9;slot++){NativeHud.Hit h=hud.commandHitForSlot(slot,wire,63);if(h!=null){count++;need(!h.more,"Poker card incorrectly paginated");need(h.slot==slot,"Wrong slot hit");}}
  need(count==5,"Expected five genuine Poker commands");NativeHud.Hit mind=hud.commandHitForSlot(7,wire,63);need(mind!=null,"Bottom middle Mind Control absent");
  need(mind.fields[2].equals("1"),"Mind Control not enabled");need(Integer.parseInt(mind.fields[10])==371,"Mind Control icon changed");need(Integer.parseInt(mind.fields[18])==7,"Native slot lost");
  need(Integer.parseInt(mind.fields[16])>=0&&Integer.parseInt(mind.fields[17])>0,"Native ordinal/token lost");
  need(hud.commandHitForSlot(6,wire,63)==null&&hud.commandHitForSlot(8,wire,63)==null,"Disabled Feedback/Maelstrom leaked onto card");
 }System.out.println("PASS "+checks+" checks; actual native wires, production NativeHud binding, slot8 Mind Control");}}
'''}
 files['org/openbw/androidtest/CommandSlots.java']=(SRC/'CommandSlots.java').read_text()
 files['org/openbw/androidtest/GameLanguage.java']=(SRC/'GameLanguage.java').read_text()
 for name,data in files.items():target=out/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_text(data)
 compile=subprocess.run([str(a.java_home.resolve()/'bin/javac'),'-d',str(out/'classes'),*[str(out/n)for n in files]],capture_output=True,text=True);assert compile.returncode==0,compile.stderr
 run=subprocess.run([str(a.java_home.resolve()/'bin/java'),'-cp',str(out/'classes'),'org.openbw.androidtest.PokerCard111',*map(str,paths)],capture_output=True,text=True);print(run.stdout,run.stderr)
 stable=before=={str(x.relative_to(ROOT)):sha(x)for x in tracked};result=dict(build=111,javaHome=str(a.java_home.resolve()),passed=run.returncode==0 and stable,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourceSha256=before,nativeReportSha256=sha(a.native_report),nativeCardSha256={str(x):sha(x)for x in paths},sourcesUnchangedDuringRun=stable,output=run.stdout,error=run.stderr,scope='Actual native Poker card bytes through production GameLanguage decoding and unchanged NativeHud layout and slot hit lookup. No Android rendering or physical input claim.')
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(result,indent=2)+'\n');return not result['passed']
if __name__=='__main__':raise SystemExit(main())
