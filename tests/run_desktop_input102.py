#!/usr/bin/env python3
"""Retain every desktop95 assertion against current methods, plus EUD camera consumers."""
from pathlib import Path
import importlib.util,hashlib,json
ROOT=Path(__file__).resolve().parents[1]
def snapshot102():
 paths=[*sorted((ROOT/'app/src/main/java').rglob('*.java')),Path(__file__),ROOT/'tests/run_desktop_input95.py',ROOT/'app/src/main/assets/native/ui-languages.tsv']
 return {str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}
before102=snapshot102()
spec=importlib.util.spec_from_file_location('desktop95',ROOT/'tests/run_desktop_input95.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
m.a.json_jar=m.a.json_jar.resolve();m.a.report=m.a.report.resolve();m.a.report.parent.mkdir(parents=True,exist_ok=True)
m.b=ROOT/'build-native/desktop-input102';m.b.mkdir(parents=True,exist_ok=True)
key='org/openbw/androidtest/DesktopInput95Test.java';h=m.sources[key]
fields='''final EudScroll102 eudDesktopScroll102=new EudScroll102(i->NativeBridge.value(50,i));
 final EudScroll102 eudTouchScroll102=new EudScroll102(i->NativeBridge.value(50,i));
 final EudScroll102 eudPadScroll102=new EudScroll102(i->NativeBridge.value(50,i));'''
h=h.replace('final CameraPan cameraPan=new CameraPan();','final CameraPan cameraPan=new CameraPan();'+fields)
checks=r'''
 static void eudCameraChecks102(){
  NativeBridge.eudEnabled=true;Arrays.fill(NativeBridge.scroll,0);
  DesktopInput95Test h=new DesktopInput95Test();h.resetDesktop(false);h.desktopSettings.edgeScroll=false;
  keyboard(h,KeyEvent.KEYCODE_DPAD_RIGHT,true,0,0,0);NativeBridge.clear();h.advanceDesktop(100);
  check(NativeBridge.count(3)==0,"Zero EUD table did not lock actual keyboard camera");
  keyboard(h,KeyEvent.KEYCODE_DPAD_RIGHT,false,0,0,0);h.desktopSettings.edgeScroll=true;
  mouse(h,MotionEvent.ACTION_HOVER_MOVE,639,200,0,0,400);NativeBridge.clear();h.advanceDesktop(100);
  check(NativeBridge.count(3)==0,"Zero EUD table did not lock actual mouse-edge camera");
  h.gesture="place";h.placement=true;h.controls.placementScroll=true;NativeBridge.target=2;h.lastX=639;h.lastY=200;
  NativeBridge.clear();h.advanceCamera(50);check(NativeBridge.count(3)==0,"Zero EUD table did not lock actual touch-edge camera");
  h.padActive=true;h.padCameraX=1;h.padDevice=-1;NativeBridge.clear();h.advanceGamepad(50);
  check(NativeBridge.count(3)==0,"Zero EUD table did not lock actual controller camera");
  Arrays.fill(NativeBridge.scroll,32);NativeBridge.clear();h.advanceDesktop(50);check(NativeBridge.count(3)>0,"Authored nonzero table did not restore actual desktop movement");
  NativeBridge.clear();h.advanceCamera(50);check(NativeBridge.count(3)>0,"Authored nonzero table did not restore actual touch-edge movement");
  NativeBridge.clear();h.advanceGamepad(50);check(NativeBridge.count(3)>0,"Authored nonzero table did not restore actual controller movement");
  for(int row=0;row<7;row++){
   double speed=.25+row*2.25/6;check(EudScroll102.row(speed)==row,"Android speed setting cannot select classic row");
   for(int value=0;value<256;value++){
    final int level=row,raw=value;EudScroll102 scroll=new EudScroll102(i->{check(i/7==level,"Wrong classic row selected");check(i%7>=1&&i%7<=6,"Wrong acceleration column");return raw;});
    check(scroll.pan(true,42,1,0,1,speed),"Authored camera path not selected");
    check(value==0?scroll.dx==0:scroll.dx>0,"Raw scroll value lost movement meaning");check(scroll.dy==0,"Horizontal scroll changed vertical axis");
   }
  }
  EudScroll102 a=new EudScroll102(i->i%7*8),b=new EudScroll102(i->i%7*8);
  double at=0,bt=0;for(int i=0;i<60;i++){a.pan(true,1000./60,1,0,1,1);at+=a.dx;}
  for(int i=0;i<120;i++){b.pan(true,1000./120,1,0,1,1);bt+=b.dx;}
  near(at,bt,"60/120Hz authored scroll differs");
  a.reset();b.reset();a.pan(true,50,1,0,1,1);b.pan(true,5000,1,0,1,1);near(a.dx,b.dx,"Resume produced an unbounded camera jump");
  a.pan(true,42,0,0,1,1);a.pan(true,42,1,0,1,1);b.reset();b.pan(true,42,1,0,1,1);near(a.dx,b.dx,"Idle failed to reset camera ramp");
  a.pan(true,42,-1,0,1,1);b.reset();b.pan(true,42,-1,0,1,1);near(a.dx,b.dx,"Reversal retained old camera ramp");
  a.pan(true,50,1,1,Double.NaN,1);check(a.dx==0&&a.dy==0,"Nonfinite camera input escaped bounds");
  check(!a.pan(false,42,1,0,1,1),"Unmodified EUD table replaced ordinary camera path");
  NativeBridge.eudEnabled=false;NativeBridge.target=0;
 }
'''
h=h.replace(' public static void main(String[]args){',m.method(m.surface,'advanceCamera')+'\n'+checks+'\n public static void main(String[]args){')
h=h.replace('run("EUD keyboard lifecycle",','run("EUD camera table consumers102",DesktopInput95Test::eudCameraChecks102);run("EUD keyboard lifecycle",')
m.sources[key]=h
bridge='org/openbw/androidtest/NativeBridge.java';s=m.sources[bridge]
s=s.replace(' static final List<int[]>calls=', ' static boolean eudEnabled;static final int[]scroll=new int[49];\n static final List<int[]>calls=')
s=s.replace('return kind==0?target:', 'return kind==51?(eudEnabled?1:0):kind==50&&index>=0&&index<49?scroll[index]:kind==0?target:')
m.sources[bridge]=s
m.sources['org/openbw/androidtest/EudScroll102.java']=(m.src/'EudScroll102.java').read_text()
m.finish()
r=json.loads(m.a.report.read_text());r['build']=102;r['sourceSha256']['tests/run_desktop_input102.py']=hashlib.sha256(Path(__file__).read_bytes()).hexdigest();r['sourceSha256']['app/src/main/java/org/openbw/androidtest/EudScroll102.java']=hashlib.sha256((m.src/'EudScroll102.java').read_bytes()).hexdigest();r['retainedBaseline']='run_desktop_input95.py all original assertions';r['scope']+='; actual desktop, touch-edge and controller EUD scroll consumers and49-byte source mapping';m.a.report.write_text(json.dumps(r,indent=2)+'\n')

r['sourceSha256']=before102;r['sourcesUnchangedDuringRun']=before102==snapshot102();r['passed']=r['passed'] and r['sourcesUnchangedDuringRun'];m.a.report.write_text(json.dumps(r,indent=2)+'\n')
if not r['passed']:raise SystemExit(1)
