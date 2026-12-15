#!/usr/bin/env python3
"""Reproduce public1.9 lost Cancel and test actual HUD/dispatch + native semantics.
Android/JNI drawing is adapted; no device-rendering or FPS claim.
"""
from pathlib import Path
import argparse, hashlib, json, subprocess, zipfile, shutil, re
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
BASE='dee7ef6e8fcc33f78f55000eabd077877a31e4df4aa47d4c3ee25b9bfa970c50'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def methods(s,names):
    s=re.sub(r'^  static ', '  public static ',s,flags=re.M)
    return '\n'.join(method(s,n).replace('private ','') for n in names)
def run(cmd,log,expected=0):
    with log.open('w') as f:r=subprocess.run(list(map(str,cmd)),cwd=ROOT,stdout=f,stderr=subprocess.STDOUT,timeout=600)
    text=log.read_text(errors='replace');print(log.name,r.returncode,flush=True)
    if r.returncode!=expected:print(text[-6000:]);raise RuntimeError('Unexpected exit: '+str(log))
    return text

def java_case(out,hud,surface,hover,a,baseline):
    source=out/'src/org/openbw/androidtest';source.mkdir(parents=True,exist_ok=True);classes=out/'classes';classes.mkdir(exist_ok=True)
    hit='''static final class Hit {android.graphics.RectF rect;String[] fields;int slot=-1,cancel=-1,selectUnit=-1,centerUnit=-1,unload=-1;boolean more,terrainToggle,diplomacy151,localCancel191;String help;}'''
    rows='''static class Rows {String[] lines;String[][] fields;void read(String s){lines=s.split("\\n",-1);fields=new String[lines.length][];for(int n=0;n<lines.length;n++)fields[n]=lines[n].split("\\t",-1);}String tail(String[] l){return String.join("\\n",Arrays.copyOfRange(l,1,l.length));}String[] fields(String[]l,int i){return l[i].split("\\t",-1);}}'''
    head='package org.openbw.androidtest;import java.util.*;import org.json.*;import android.graphics.RectF;'
    bindings=['commandBindings','commandHitForSlot','map','number']
    if 'List<Hit> currentCommands(' in hud:bindings.append('currentCommands')
    (source/'NativeHud.java').write_text(head+'class NativeHud {int page,race;boolean gridHotkeys;String previous="";Rows cardRows165=new Rows();JSONObject maps;NativeHud(JSONObject m){maps=m;}String hint(Hit h){return "hint";}'+hit+rows+methods(hud,bindings)+'}')
    funcs=['activateCardCommand105','activateDesktopHud','desktopGridCommand']
    if not baseline:funcs.append('cancelLocalCommand191')
    fields='''NativeHud hud;boolean replayGame,replayMapControls105,observer,defeated,placement,activeGame=true;String hint="",page="game",modal="";int hintSupplyRace;long hintUntil,clock;Object world,pendingScreen;CommandHover commandHover=new CommandHover();DesktopSettings desktopSettings=new DesktopSettings();boolean localObserver159(){return observer;}boolean spectating159(){return replayGame||observer||defeated;}void renderWorld132(Object a,int b,long c){NativeBridge.flushPending();}void sfx(String s){}void centerPortrait(int x){}void openDiplomacy151(){}'''
    (source/'NativeSurface.java').write_text(head+'class NativeSurface {'+fields+methods(surface,funcs)+'}')
    (source/'CommandHover.java').write_text(hover)
    shutil.copyfile(SRC/'CommandSlots.java',source/'CommandSlots.java')
    (source/'DesktopSettings.java').write_text('package org.openbw.androidtest;class DesktopSettings{boolean gridHotkeys;static int gridSlot(int s){return "qweasdzxc".indexOf(Character.toLowerCase((char)s));}}')
    (source/'NativeBridge.java').write_text('''package org.openbw.androidtest;import java.util.*;class NativeBridge{static String card,root,pendingCard;static void flushPending(){if(pendingCard!=null){card=pendingCard;cursor=0;pendingCard=null;}}static int type,cursor,escapes;static List<int[]> commands=new ArrayList<>();static void reset(String c,String r,int t,int k){card=c;root=r;type=t;cursor=k;escapes=0;pendingCard=null;commands.clear();}static String text(int q){return card;}static int value(int q,int n){return q==0?cursor:q==1?type:0;}static void command(int kind,int a,int b,int c,int d){if(kind==6)return;commands.add(new int[]{kind,a,b,c,d});if(kind==2&&a==27&&b==41){escapes++;card=root;cursor=0;}}}''')
    rect=out/'src/android/graphics/RectF.java';rect.parent.mkdir(parents=True,exist_ok=True);rect.write_text('package android.graphics;public class RectF{public float left,top,right,bottom;public RectF(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}public boolean contains(float x,float y){return x>=left&&x<right&&y>=top&&y<bottom;}}')
    shutil.copyfile(ROOT/'tests/Cancel191Harness.java.in',source/'Cancel191Harness.java')
    run([a.jdk/'bin/javac','--release','8','-cp',a.json_jar,'-d',classes,*sorted((out/'src').rglob('*.java'))],out/'compile.log')
    text=run([a.jdk/'bin/java','-ea','-cp',str(classes)+':'+str(a.json_jar),'org.openbw.androidtest.Cancel191Harness',ROOT/'build-native/cancel191/cards',ROOT/'app/src/main/assets/native/commands.json',str(baseline).lower()],out/'run.log',1 if baseline else 0)
    result=json.loads(next(l[7:] for l in text.splitlines() if l.startswith('RESULT ')))
    if baseline:assert result['failures']>0 and 'Cancel never reached engine' in text
    return result

def retained_pointer(out,a):
    from run_pointer_dispatch173 import generated
    surface=(SRC/'NativeSurface.java').read_text();body=generated(surface)
    body=body.replace('String[] fields;boolean diplomacy151,terrainToggle,more;', 'String[] fields;boolean diplomacy151,terrainToggle,more,localCancel191;')
    body=body.replace('static int value(int a,int b){return 0;}', 'static int value(int a,int b){return 0;}static String text(int n){return "";}')
    body=body.replace('boolean observer,replayGame,replayMapControls105;', 'boolean observer,replayGame,replayMapControls105,placement;static class Hover{void cancel(){}}Hover commandHover=new Hover();')
    body=body.replace('  private boolean activateCardCommand105',method(surface,'cancelLocalCommand191')+'\n  private boolean activateCardCommand105')
    out.mkdir(parents=True,exist_ok=True);java=out/'PointerDispatch173Harness.java';java.write_text(body);classes=out/'classes';classes.mkdir(exist_ok=True)
    run([a.jdk/'bin/javac','--release','8','-d',classes,java],out/'compile.log')
    text=run([a.jdk/'bin/java','-ea','-cp',classes,'org.openbw.androidtest.PointerDispatch173Harness'],out/'run.log')
    return json.loads(next(l[7:] for l in text.splitlines()if l.startswith('RESULT ')))

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--baseline-source',type=Path,required=True);p.add_argument('--jdk',type=Path,default=ROOT/'.tools/jdk-17.0.21+9');p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/test-deps/json.jar');p.add_argument('--skip-native-build',action='store_true');p.add_argument('--skip-native-run',action='store_true');a=p.parse_args()
    assert sha(a.baseline_source)==BASE,'Wrong public1.9 baseline'
    out=ROOT/'build-native/cancel191';out.mkdir(parents=True,exist_ok=True)
    paths=[SRC/n for n in ['NativeHud.java','NativeSurface.java','CommandHover.java','CommandSlots.java']]+[Path(__file__),ROOT/'tests/Cancel191Harness.java.in',ROOT/'tests/native_cancel191.cpp',ROOT/'tests/native_cancel_selection92.cpp',ROOT/'tests/native_ums_triggers89.cpp',ROOT/'tests/run_lobby_ui94.py',ROOT/'tests/run_pointer_dispatch173.py',ROOT/'tests/PointerDispatch173Harness.java.in',ROOT/'tests/run_map_details92.py',ROOT/'app/src/main/assets/native/commands.json',ROOT/'app/src/main/assets/native/weave.scx',ROOT/'scripts/prepare_native.py']
    paths += [f for d in ['native','native-engine','vendor/libsmacker'] for f in (ROOT/d).rglob('*') if f.is_file() and f.suffix in {'.cpp','.h','.c','.hpp'}]
    paths=sorted(set(paths));before={str(p.relative_to(ROOT)):sha(p) for p in paths}
    retained=(ROOT/'tests/native_cancel_selection92.cpp').read_text();(out/'cancel92-production.inc').write_text(retained[:retained.index('int main(int argc')])
    exe=out/'native-cancel191'
    if not a.skip_native_build:
        run(['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],out/'smacker.log')
        run(['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/d)for d in ['build-native/cancel191','tests','native-engine','native-engine/ui','native-engine/web']],ROOT/'tests/native_cancel191.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],out/'native-build.log')
    native=(out/'native-run.log').read_text() if a.skip_native_run else run([exe,a.data,out/'cards'],out/'native-run.log')
    assert re.search(r'PASS (\d+) native cancellation checks',native),'Native regression did not finish'
    with zipfile.ZipFile(a.baseline_source) as z:
        def old(name):return z.read(next(n for n in z.namelist() if n.endswith('/'+name+'.java'))).decode()
        baseline=java_case(out/'baseline',old('NativeHud'),old('NativeSurface'),old('CommandHover'),a,True)
    candidate=java_case(out/'candidate',(SRC/'NativeHud.java').read_text(),(SRC/'NativeSurface.java').read_text(),(SRC/'CommandHover.java').read_text(),a,False)
    retained=retained_pointer(out/'retained-pointer173',a)
    assert before=={str(p.relative_to(ROOT)):sha(p) for p in paths},'Source changed during tests'
    report={'passed':True,'version':'1.9.1','sourceSha256':before,'baselineSourceSha256':BASE,'sourcesUnchangedDuringRun':True,'baseline':baseline,'candidate':candidate,'retainedPointer173':retained,'nativeChecks':int(re.search(r'PASS (\d+) native cancellation checks',native)[1]),'nativeBinarySha256':sha(exe),'inputSha256':{n:sha(a.data/n) for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']},'logs':{str(f.relative_to(ROOT)):sha(f) for f in out.rglob('*.log')},'physicalAndroidTested':False,'scope':'Exact production HUD command binding, common pointer and desktop/grid dispatch methods and actual CommandHover. Generated cards come from the actual engine with caller supplied original MPQs. Public1.9 reproduces lost local Cancel; candidate covers SCV/Drone/Probe basic/advanced/placement, repetition without movement, malformed rows, token-authored native Cancel, paginated menus, spectator/replay and hover identity. Unchanged native engine separately executes Escape and retained real construction cancellation/refund/selection tests.','limits':['JVM adapter replaces Android Canvas, JNI and unrelated UI; does not exercise physical device rendering.','Classic and Remastered use the same tested command binding/dispatch, not separate renderer behavior.','No gameplay/network/save protocol or native production source changes.']}
    (ROOT/'validation/cancel191.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:report[k] for k in ['passed','baseline','candidate','nativeChecks']}))
if __name__=='__main__':main()
