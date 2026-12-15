#!/usr/bin/env python3
"""Run production locale/RC3/CHK codecs and the retained CJK renderer regressions."""
from pathlib import Path
import argparse,ast,hashlib,json,os,subprocess,shutil
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True)
 p.add_argument('--generation',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/normal-i18n192.json');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 src=ROOT/'app/src/main/java/org/openbw/androidtest'
 names='NativeArt ClassicFontCipher GameLanguage PortText NativeMapInfo NativeScenarioText EudPlayerNames105 NativeCampaign BriefingText NativeData MissionBundle CampaignCatalog MapExpansion116 NativeMapArchive NearbyProtocol GameLocales149 LocaleAvailability150 StockText143 InstalledLanguageKeys149 ClassicLayouts140 ProjectFiles CampaignData MenuLabels StoryScript151 HudCache165 CommandHint'.split()
 files=[src/(n+'.java') for n in names]+[ROOT/'tests/NormalI18n192Test.java',ROOT/'tests/CjkEngine116Test.java',Path(__file__),ROOT/'tests/run_results46.py',ROOT/'tests/run_menu_recovery.py',ROOT/'app/src/main/assets/native/ui-languages.tsv',src/'NativeBridge.java',ROOT/'native/runtime.cpp']
 before={str(x.relative_to(ROOT)):sha(x) for x in files}
 tree=ast.parse((ROOT/'tests/run_results46.py').read_text());sources=next(ast.literal_eval(n.value) for n in tree.body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='sources' for t in n.targets))
 menu=(ROOT/'tests/run_menu_recovery.py').read_text();active=False;env={'sources':sources}
 for node in ast.parse(menu).body:
  code=ast.get_source_segment(menu,node)or''
  if code.startswith("sources.pop('org/openbw/androidtest/Results46Harness.java')"):active=True
  if active:
   if code.startswith("sources['org/openbw/androidtest/NativeBridge.java']"):break
   exec(compile(ast.Module(body=[node],type_ignores=[]),'<retained AWT adapter>','exec'),env)
 sources={n:v for n,v in sources.items() if n.startswith('android/')}
 sources['org/openbw/androidtest/NativeBridge.java']='''package org.openbw.androidtest;import android.graphics.*;
 final class NativeBridge {static byte[] archiveTable;static byte[] archiveText(String p){return archiveTable;}static byte[] asset(int s,String p){return null;}
 static int eud;static java.util.Map<Integer,byte[]> wire=new java.util.HashMap<>();static int value(int a,int b){return a==41?eud:0;}static byte[] rawText(int q){return wire.get(q);}static String text(int query) { return GameLanguage.decode(rawText(query)); }static void sound(byte[] b,int c,boolean l){}static boolean playing(int c){return false;}static int campaignSound(int i){return 0;}static void campaignEffect(int i){}static void seekSound(int c,int p){}
 static int[] movieOpen(byte[] b,boolean a){return null;}static int[] movieOpenAsset(int s,String p,boolean a){return null;}static void movieFrame(int i,double t,boolean l,Bitmap b){}static void movieClose(int i){} }
 '''
 assert 'static String text(int query) { return GameLanguage.decode(rawText(query)); }' in (src/'NativeBridge.java').read_text(), 'Native text boundary changed; update adapter'
 sources['android/graphics/RectF.java']=sources['android/graphics/RectF.java'].replace('public float left,','public RectF(){this(0,0,0,0);}public void set(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}public float left,')
 sources['org/openbw/androidtest/RemasteredFont.java']='package org.openbw.androidtest;import android.graphics.*;class RemasteredFont {void selectLanguage(String language){}static RemasteredFont load(boolean e,int h,int s){return null;}boolean enabled(){return false;}Bitmap glyph(int c,int[] r){throw new AssertionError("Unused HD font boundary");}int advance(int c){return -1;}}'
 sources['org/openbw/androidtest/RemasteredArt.java']='package org.openbw.androidtest;import android.graphics.*;class RemasteredArt {static boolean enabled(){return false;}static long revision165(){return 0;}static java.io.File file(String p){return null;}static Bitmap groupBitmap(byte[] b,int i,Bitmap r){return r;}static void groupSource(String n,byte[] b){}static void pcx(String n,NativeArt.PCX p){}static Bitmap replacement(Bitmap b){return null;}static void draw(Canvas c,Bitmap b,float x,float y,Paint p){c.drawBitmap(b,x,y,p);}}'
 sources['org/openbw/androidtest/Hd2Movie.java']='package org.openbw.androidtest;import android.graphics.*;class Hd2Movie {Hd2Movie(java.io.File f,int w,int h){throw new AssertionError("Unused movie boundary");}Hd2Movie(java.io.File f,int w,int h,boolean c){this(f,w,h);}Hd2Movie(java.io.File f,int w,int h,boolean c,boolean a){this(f,w,h);}void hold(){}boolean prepareHandoffFrame(double t,boolean l){return false;}boolean prepareStartFrame153(boolean l){return false;}boolean drawLastFrame(Canvas c,float x,float y,float w,float h,Paint p){return false;}boolean draw(Canvas c,float x,float y,float w,float h,double t,boolean l,Paint p){return false;}void prepareFrame(double t,boolean l){}boolean failed(){return true;}boolean hasFrame(){return false;}long durationMs(){return -1;}int displayWidth(){return 0;}int displayHeight(){return 0;}void close(){}}'
 sources['org/openbw/androidtest/CinematicAudio144.java']='package org.openbw.androidtest;class CinematicAudio144 {CinematicAudio144(java.io.File f){throw new AssertionError("Unused audio boundary");}void sync(boolean p,float g,boolean r){}long positionMs(){return 0;}boolean completed(){return true;}void close(){}}'
 sources['org/openbw/androidtest/ClassicMovies140.java']='package org.openbw.androidtest;class ClassicMovies140 {static class Info{int width,height,duration;}static Info info(java.io.File f){throw new AssertionError("Unused movie info boundary");}static Info infoCinematic149(java.io.File f){return info(f);}}'
 for name,code in sources.items():target=out/'adapter'/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_text(code)
 generated=[out/'adapter'/n for n in sources];classes=out/'classes';shutil.rmtree(classes,ignore_errors=True)
 steps=[]
 def run(name,cmd):
  r=subprocess.run(list(map(str,cmd)),cwd=ROOT,text=True,capture_output=True,timeout=180);log=out/(name+'.log');log.write_text(r.stdout+r.stderr)
  print(name,r.returncode,r.stdout+r.stderr,flush=True);steps.append({'name':name,'passed':r.returncode==0,'log':str(log),'logSha256':sha(log)});r.check_returncode();return r.stdout
 run('javac',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',a.json_jar,'-d',classes,*generated,*[src/(n+'.java') for n in names],ROOT/'tests/NormalI18n192Test.java',ROOT/'tests/CjkEngine116Test.java'])
 java=[a.java_home/'bin/java','-Xmx128m','-Djava.awt.headless=true','-cp',str(classes)+os.pathsep+str(a.json_jar)]
 result=run('normal-i18n192',[*java,'org.openbw.androidtest.NormalI18n192Test',out/'fixtures',ROOT/'app/src/main/assets/native/ui-languages.tsv',a.generation])
 cjk=run('retained-cjk116',[*java,'org.openbw.androidtest.CjkEngine116Test',out/'cjk'])
 # Negative controls prove each reported regression is observable in the
 # production call paths rather than testing only a helper's implementation.
 negative=[]
 changes=[
  ('missing-russian-detection','GameLanguage','    if (russianEvidence192(samples)) return RUSSIAN;','', 'Selected CP1251 source decoded despite English base fallback'),
  ('old-campaign-fallback','GameLocales149','      if(original.isFile()&&!current.equals(requested)\n          &&(requested.equals(base)||current.equals(base)))break;','', 'English campaign selection independent of Russian UI'),
  ('old-story-fallback','GameLocales149','      if(code(locale).equals(s.campaignBaseLanguage.isEmpty()?"en":s.campaignBaseLanguage))break;','', 'Missing English title card must not select unrelated Russian'),
  ('old-dispatch-cleanup','GameLocales149','(dispatch&&!value.isEmpty())||','', 'Unhighlighted load dispatch stripped using English reference')]
 for name,cls,old,new,message in changes:
  directory=out/'negative'/name;directory.mkdir(parents=True,exist_ok=True);source=directory/(cls+'.java');original=(src/(cls+'.java')).read_text();assert old in original
  source.write_text(original.replace(old,new,1));run(name+'-compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',str(classes)+os.pathsep+str(a.json_jar),'-d',directory/'classes',source])
  q=subprocess.run(list(map(str,[a.java_home/'bin/java','-Xmx128m','-Djava.awt.headless=true','-cp',str(directory/'classes')+os.pathsep+str(classes)+os.pathsep+str(a.json_jar),'org.openbw.androidtest.NormalI18n192Test',directory/'fixtures',ROOT/'app/src/main/assets/native/ui-languages.tsv',a.generation])),cwd=ROOT,text=True,capture_output=True,timeout=180)
  log=directory/'run.log';log.write_text(q.stdout+q.stderr);assert q.returncode!=0 and message in q.stderr,(name,q.stdout,q.stderr)
  negative.append({'name':name,'failedAsExpected':True,'sourceSha256':sha(source),'logSha256':sha(log),'expectedAssertion':message});print(name,'failed as expected',flush=True)
 stable=before=={n:sha(ROOT/n) for n in before};assert stable,'Source changed while validation ran'
 report={'testedBuild':192,'passed':True,'sourceSha256':before,'inputSha256':{str(a.json_jar.resolve()):sha(a.json_jar),**{str(x.resolve()):sha(x) for x in [a.generation/'locales/enus/assets/rez/rc3.json',*[a.generation/('locales/ruru/assets/rez/'+n+'.ui.json') for n in ['gamemenu','glulogin','tips_dlg']]]}},'steps':steps,'negativeControls':negative,'result':json.loads(next(l[7:] for l in result.splitlines() if l.startswith('RESULT '))),'retainedCjkResult':json.loads(next(l[7:] for l in cjk.splitlines() if l.startswith('RESULT '))),'adapterSha256':{str(x.relative_to(out)):sha(x) for x in generated},'executableSha256':{str(x.relative_to(out)):sha(x) for x in sorted(classes.rglob('*.class'))},'images':[str(out/'fixtures/russian-production-text.png'),str(out/'fixtures/russian-menu-labels.png'),str(out/'cjk/cjk-production-render.png')],'physicalAndroidTested':False,'originalLocalizedArchivesTested':False,'limits':['Caller-owned English RC3 and Russian UI layout metadata plus synthetic localized captions, CHK, BIN and TBL fixtures execute the production Java implementation. Native JNI/archive I/O and Android graphics use a host adapter; this is not a physical Android keyboard or phone test.','Russian evidence is conservative and per-scenario; ambiguous legacy strings retain the selected/source encoding. Strict UTF-8 remains authoritative per string; raw gameplay/scenario bytes are never rewritten.','WS_HOTKEY RC3 labels are read in their original raw format, including the leading dispatch byte.','Russian rendering uses the production text renderer with the retained AWT graphics adapter and host fonts.']}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
