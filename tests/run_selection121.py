#!/usr/bin/env python3
"""Asset-free input routing tests using actual NativeSurface methods and recorded JNI calls.

Android event/HUD adapters are synthetic. Native predicates run on synthetic unit state.
This is not a device, artwork, or complete native input/render test.
"""
from pathlib import Path
import argparse, hashlib, json, re, shutil, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def method(text,name):
 m=re.search(r'^  +(?:(?:private|public|protected|static|final) )*(?:void|boolean|int|float|double) '+name+r'\(',text,re.M)
 if not m:raise ValueError(name)
 end=text.index('{',m.end())+1;depth=1
 while depth:
  if text[end]=='{':depth+=1
  elif text[end]=='}':depth-=1
  end+=1
 return text[m.start():end]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path);p.add_argument('--output',type=Path,default=ROOT/'build-native/selection121');p.add_argument('--report',type=Path,default=ROOT/'validation/selection121.json');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 java=str(a.java_home/'bin/java')if a.java_home else shutil.which('java');javac=str(a.java_home/'bin/javac')if a.java_home else shutil.which('javac')
 tracked=[Path(__file__),ROOT/'tests/Selection121Harness.java.in',ROOT/'tests/native_selection121.cpp',ROOT/'native/generated/wasm_backend.cpp',SRC/'NativeSurface.java',SRC/'EudPointer105.java',SRC/'ZoomPolicy113.java',ROOT/'patches/native-selection121.patch',ROOT/'scripts/prepare_native.py']
 tracked += sorted((ROOT/'native-engine').rglob('*.h'))
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 surface=(SRC/'NativeSurface.java').read_text()
 names=['touch','blockPlacementTouch','placementButtonAt','blockWorldTouch113','gamepadWorld','desktopCursor','desktopPrimary','gamepadClick','advanceGamepad','cameraBottom','syncSelectionOcclusion113','eudMouseTouch105']
 harness=(ROOT/'tests/Selection121Harness.java.in').read_text().replace('/* PRODUCTION_METHODS */','\n'.join(method(surface,n)for n in names))
 sources={
 'org/openbw/androidtest/Selection121Harness.java':harness,
 'android/graphics/RectF.java':'''package android.graphics;public class RectF{public float left,top,right,bottom;public RectF(){this(0,0,0,0);}public RectF(float a,float b,float c,float d){left=a;top=b;right=c;bottom=d;}public boolean contains(float x,float y){return x>=left&&x<right&&y>=top&&y<bottom;}public float width(){return right-left;}public float height(){return bottom-top;}}''',
 'android/graphics/Bitmap.java':'''package android.graphics;public class Bitmap{}''',
 'android/os/SystemClock.java':'''package android.os;public class SystemClock{public static long uptimeMillis(){return 1000;}}''',
 'android/view/MotionEvent.java':'''package android.view;public class MotionEvent{public static final int ACTION_DOWN=0,ACTION_UP=1,ACTION_MOVE=2,ACTION_CANCEL=3,ACTION_POINTER_DOWN=5,BUTTON_PRIMARY=1;int action;public int pointers=1;float x,y;long time;public MotionEvent(int a,float x,float y,long t){action=a;this.x=x;this.y=y;time=t;}public int getActionMasked(){return action;}public float getX(){return x;}public float getY(){return y;}public float getX(int i){return x;}public float getY(int i){return y;}public int getPointerCount(){return pointers;}public long getEventTime(){return time;}}''',
 'android/view/KeyEvent.java':'''package android.view;public class KeyEvent{public static final int KEYCODE_DPAD_RIGHT=1,KEYCODE_DPAD_LEFT=2,KEYCODE_DPAD_DOWN=3,KEYCODE_DPAD_UP=4;}''',
 'android/view/InputDevice.java':'''package android.view;public class InputDevice{public static InputDevice getDevice(int n){return new InputDevice();}}''',
 }
 for n in ['EudPointer105','ZoomPolicy113']:sources['org/openbw/androidtest/'+n+'.java']=(SRC/(n+'.java')).read_text()
 for n,s in sources.items():f=out/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(s)
 steps=[]
 native=out/'native-selection121'
 for name,cmd in [('compile-java',[javac,'--release','8','-Xlint:all,-auxiliaryclass','-Werror','-d',str(out/'classes'),*[str(out/n)for n in sources]]),('input-routing',[java,'-cp',str(out/'classes'),'org.openbw.androidtest.Selection121Harness']),('compile-native',['g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d)for d in ('','ui','web')],str(ROOT/'tests/native_selection121.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),'-o',str(native)]),('native-selection-predicates',[str(native)])]:
  start=time.monotonic();r=subprocess.run(cmd,capture_output=True,text=True);steps.append(dict(name=name,command=cmd,seconds=round(time.monotonic()-start,3),exitCode=r.returncode,output=r.stdout+r.stderr));print(r.stdout+r.stderr,end='')
  if r.returncode:break
 checks={step['name']:json.loads(line[7:])for step in steps for line in step['output'].splitlines()if line.startswith('RESULT ')}
 stable=before=={n:sha(ROOT/n)for n in before}
 report=dict(version='1.5.1',build=121,passed=all(x['exitCode']==0 for x in steps)and len(checks)==2 and all(row.get('passed',False)for row in checks.values())and stable,sourceSha256=before,sourcesUnchangedDuringRun=stable,steps=steps,result=checks,limits=['Production NativeSurface methods execute against synthetic Android/HUD adapters and recorded NativeBridge commands.','Actual native selection predicates are compiled from prepared engine headers and exercised using synthetic unit/sprite/visibility state.','No physical Android device, real artwork, or full native game input/simulation claim.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':report['passed'],'report':str(a.report)}));return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
