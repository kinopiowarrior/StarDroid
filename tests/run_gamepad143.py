#!/usr/bin/env python3
"""Execute the production controller click path with narrow Android/JNI shims.

Checks button/action routing and click lifetimes, not physical controller drivers.
"""
from pathlib import Path
import argparse, hashlib, json, re, subprocess
r = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--java-home', type=Path, required=True)
p.add_argument('--android-jar', type=Path, required=True)
p.add_argument('--json-jar', type=Path, required=True)
p.add_argument('--report', type=Path, required=True)
a = p.parse_args()
b = r/'build-native/gamepad143'; b.mkdir(parents=True, exist_ok=True)
src = r/'app/src/main/java/org/openbw/androidtest'
text = (src/'NativeSurface.java').read_text()
methods = ['handleGamepadKey','activateGamepad','gamepadDirection','gamepadActionHeld','gamepadButton','gamepadWorld','gamepadInMatch','padDirection','navigateGamepadSelection','activateGamepadWheel','finishGamepadBox','gamepadOverlayClick','gamepadClick','gamepadTouch','resetGamepadDrag','resetGamepad','advanceGamepad']
def method(name):
 m=re.search(r'^  (?:private )?(?:static )?(?:void|boolean|int|float) '+name+r'\(',text,re.M)
 assert m, name
 end=text.index('{',m.end())+1; depth=1
 while depth:
  depth += (text[end]=='{')-(text[end]=='}'); end+=1
 return text[m.start():end]
def write(path, content):
 f=b/path; f.parent.mkdir(parents=True,exist_ok=True); f.write_text(content); return str(f)
constants=subprocess.check_output([str(a.java_home/'bin/javap'),'-constants','-cp',str(a.android_jar),'android.view.KeyEvent'],text=True)
keys='\n'.join('public static final int '+m.group(1)+'='+m.group(2)+';' for m in re.finditer(r'public static final int (KEYCODE_\w+|ACTION_DOWN|ACTION_UP) = (\d+);',constants))
files=[]
files.append(write('android/view/KeyEvent.java','''package android.view;public class KeyEvent{'''+keys+'''
 int key,action,repeat,device;public int source=InputDevice.SOURCE_GAMEPAD;
 public KeyEvent(int k,int a,int r,int d){key=k;action=a;repeat=r;device=d;}
 public int getKeyCode(){return key;}public int getAction(){return action;}public int getRepeatCount(){return repeat;}
 public int getDeviceId(){return device;}public InputDevice getDevice(){return InputDevice.getDevice(device);}public int getSource(){return source;}}
'''))
files.append(write('android/view/InputDevice.java','''package android.view;public class InputDevice{
 public static final int SOURCE_GAMEPAD=1025,SOURCE_JOYSTICK=16777232;public static boolean connected=true;
 public int getSources(){return SOURCE_GAMEPAD|SOURCE_JOYSTICK;}public static InputDevice getDevice(int id){return connected?new InputDevice():null;}
 public MotionRange getMotionRange(int axis,int source){return new MotionRange();}public static class MotionRange{public float getFlat(){return .1f;}}}
'''))
files.append(write('android/view/MotionEvent.java','''package android.view;public class MotionEvent{
 public static final int ACTION_DOWN=0,ACTION_UP=1,ACTION_MOVE=2;public int action;
 public static MotionEvent obtain(long s,long e,int a,float x,float y,int f){MotionEvent m=new MotionEvent();m.action=a;return m;}
 public void recycle(){}public InputDevice getDevice(){return InputDevice.getDevice(1);}public int getSource(){return InputDevice.SOURCE_JOYSTICK;}public float getAxisValue(int a){return 0;}}
'''))
files.append(write('android/content/SharedPreferences.java','''package android.content;public interface SharedPreferences{
 String getString(String k,String d);Editor edit();interface Editor{Editor putString(String k,String v);void apply();}}
'''))
files.append(write('android/os/SystemClock.java','package android.os;public class SystemClock{public static long now;public static long uptimeMillis(){return now;}}'))
# Stand-ins capture logical HUD geometry, the highlight color and command dispatch.
files.append(write('android/graphics/Paint.java','''package android.graphics;
public class Paint{public static final int ANTI_ALIAS_FLAG=1;public enum Style{STROKE}
 public int color;public Paint(int flags){}public void setStyle(Style s){}
 public void setStrokeWidth(float w){}public void setColor(int c){color=c;}}'''))
files.append(write('android/graphics/RectF.java','''package android.graphics;
public class RectF{public float left,top,right,bottom;
 public void set(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}
 public float width(){return right-left;}public float height(){return bottom-top;}
 public float centerX(){return (right+left)/2;}public float centerY(){return (top+bottom)/2;}}'''))
files.append(write('android/graphics/Canvas.java','''package android.graphics;
public class Canvas{public int edge;public RectF rect=new RectF();
 public void drawRect(RectF r,Paint p){drawRect(r.left,r.top,r.right,r.bottom,p);}
 public void drawRect(float l,float t,float r,float b,Paint p){rect.set(l,t,r,b);edge=p.color;}
 public void drawCircle(float x,float y,float radius,Paint p){}}'''))
harness=r'''
package org.openbw.androidtest;
import android.view.*;import android.graphics.*;import android.os.SystemClock;import java.util.*;
public class Gamepad143Test {
 final GamepadOverlay padOverlay=new GamepadOverlay();
 boolean padOverlayClick,padWheelPlacement,interruptedPlacement136,profileEditing,chatEditing;
 final Controls controls=new Controls();int placeX,placeY,placed;
 void aim(float x,float y,float offset){placeX=Math.round(x/zoom);placeY=Math.round((y-offset)/zoom);placement=true;}
 void placeBuilding(){placed++;}int hintSupplyRace;Object world;
 boolean spectating159(){return false;}
 boolean cancelLocalCommand191(NativeHud.Hit h){return h.localCancel191;}
 void renderWorld132(Object world,int frames,long clock){}
 double cameraX,cameraY;
 final ZoomPolicy196 zoomRange=new ZoomPolicy196(50,300);
 final GamepadControls gamepad=new GamepadControls();final GamepadClick143 padClicks143=new GamepadClick143();
 final HashMap<Integer,Integer> gamepadHeld=new HashMap<>();final List<Button> buttons=new ArrayList<>();
 final EudScroll eudPadScroll102=new EudScroll();final List<Integer> touches=new ArrayList<>();
 float padX=320,padY=200,padPointerX,padPointerY,padCameraX,padCameraY,padHatX,padHatY,zoom=1;
 int padDevice=-1,padGroup=1,logicalWidth=640,physicalWidth=1280,physicalHeight=960;
 boolean padActive,padPrecision,padNativeDrag,padTouchDrag,activeGame=true,placement,allowZoom=true;
 long padClickAt,clock,hintUntil;String padDragPage="",padDragModal="",page="game",modal="",hint="";
 Runnable pendingScreen;NativeHud hud=new NativeHud();Object prefs;int cancelled,menus,orders;
 boolean localObserver159(){return false;}
 void enqueue(Runnable r){r.run();}void resetDesktop(boolean hide){}void syncSelectionOcclusion113(boolean force){}
 void back(){modal="menu";}void openMenu(){modal="menu";menus++;}void gamepadSettingsBack(){modal="";}
 void mini(float x,float y,boolean order){if(order)orders++;}void controlGroup(int n,boolean assign){}
 void resizeWorld(){}void saveSettings(){}void cancelGesture(){cancelled++;}
 void parkWorldPointer137(){NativeBridge.command(0,-1,-1,0,0);}float physicalScale(){return 2;}
 void touch(MotionEvent e){touches.add(e.action);}void updateHover(float x,float y,boolean out){}
 void panCamera(double x,double y){cameraX+=x;cameraY+=y;}void scrollMapDetails(float y){}
'''
harness+='\n'.join(method(n) for n in methods)
harness+=(r/'tests/GamepadOverlayCases.java.in').read_text()
harness+=r'''
 static int checks;static void check(boolean v,String why){checks++;if(!v)throw new AssertionError(why);}
 static void key(Gamepad143Test h,int k,boolean down,long now){SystemClock.now=now;check(h.handleGamepadKey(new KeyEvent(k,down?0:1,0,1)),"Unhandled controller key");}
 static void tap(Gamepad143Test h,int k,long now){key(h,k,true,now);key(h,k,false,now+40);}
 static int[] lastPress(){for(int i=NativeBridge.calls.size()-1;i>=0;i--){int[]c=NativeBridge.calls.get(i);if((c[0]==33||c[0]==1)&&c[1]==1&&c[2]==1)return c;}throw new AssertionError("No native press");}
 static void count(int n,String why){int[]c=lastPress();check(c[0]==33&&c[3]==n,why+" "+Arrays.toString(c));}
 static void clean(Gamepad143Test h){h.resetGamepad();h.buttons.clear();h.modal="";h.page="game";h.placement=false;h.padX=320;h.padY=200;NativeBridge.cursor=0;NativeBridge.calls.clear();}
 public static void main(String[]args){
 Gamepad143Test h=new Gamepad143Test();int A=KeyEvent.KEYCODE_BUTTON_A;
 tap(h,A,1000);count(1,"First click");tap(h,A,1150);count(2,"Double A must use native same-type count");
 check(NativeBridge.matches(33,0,1,2)==1,"Double release count differs");check(NativeBridge.count(4)==0,"Controller used touch/context order");
 tap(h,A,1300);count(1,"Third click must start a new pair");tap(h,A,1700);count(1,"Slow taps paired");
 clean(h);tap(h,A,2000);h.padX+=8;tap(h,A,2150);count(1,"Different location paired");
 clean(h);tap(h,A,2500);h.padPointerX=1;h.advanceGamepad(100);h.padPointerX=-1;h.advanceGamepad(100);h.padPointerX=0;tap(h,A,2750);count(1,"Moved away and back paired");
 clean(h);key(h,A,true,3000);h.padPointerX=1;h.advanceGamepad(100);h.padPointerX=0;key(h,A,false,3120);tap(h,A,3200);count(1,"Drag counted as first tap");
 check(NativeBridge.matches(33,0,1,1)==2,"Drag/button release lost");
 clean(h);key(h,A,true,4000);key(h,A,false,4500);tap(h,A,4600);count(1,"Long hold counted as a tap");
 clean(h);tap(h,A,4700);key(h,A,true,4800);key(h,A,false,5150);check(NativeBridge.matches(33,0,1,2)==0,"Second press held too long still double selected");
 clean(h);tap(h,A,5200);key(h,A,true,5300);h.padPointerX=1;h.advanceGamepad(100);h.padPointerX=-1;h.advanceGamepad(100);h.padPointerX=0;key(h,A,false,5540);check(NativeBridge.matches(33,0,1,2)==0,"Second drag away/back still double selected");
 clean(h);tap(h,A,5000);h.modal="menu";tap(h,A,5100);h.modal="";tap(h,A,5200);count(1,"UI click carried world double count");
 check(h.touches.contains(MotionEvent.ACTION_DOWN)&&h.touches.contains(MotionEvent.ACTION_UP),"UI did not receive press/release");
 clean(h);tap(h,A,5500);h.padY=420;tap(h,A,5600);h.padY=200;tap(h,A,5700);count(1,"HUD click retained world pair");
 clean(h);key(h,A,true,5800);h.page="main";key(h,A,false,5850);check(!h.padNativeDrag&&NativeBridge.count(5)==1,"Page change did not cancel press");h.page="game";tap(h,A,5900);count(1,"Page change retained pair");
 clean(h);tap(h,A,6000);key(h,KeyEvent.KEYCODE_BUTTON_B,true,6090);key(h,KeyEvent.KEYCODE_BUTTON_B,false,6100);tap(h,A,6200);count(1,"Order retained selection double count");
 check(NativeBridge.matches(1,1,3,-1)==1&&NativeBridge.matches(1,0,3,-1)==1,"B order behavior changed");
 clean(h);tap(h,A,7000);NativeBridge.cursor=1;tap(h,A,7100);count(1,"Targeting treated as double selection");NativeBridge.cursor=0;tap(h,A,7200);count(1,"Targeting seeded a double selection");
 clean(h);tap(h,A,8000);h.placement=true;tap(h,A,8100);count(1,"Build treated as double selection");h.placement=false;tap(h,A,8200);count(1,"Build seeded double selection");
 clean(h);tap(h,A,9000);h.padCameraX=1;h.advanceGamepad(16);h.padCameraX=0;tap(h,A,9100);count(1,"Camera pan retained double count");
 clean(h);tap(h,A,10000);h.resetGamepad();tap(h,A,10100);count(1,"Focus reset retained count");
 clean(h);key(h,A,true,11000);h.modal="menu";key(h,A,false,11050);check(!h.padNativeDrag&&NativeBridge.count(5)==1,"Modal interruption did not cancel drag");
 h.modal="";tap(h,A,11100);count(1,"Cancelled drag seeded count");
 clean(h);tap(h,A,12000);InputDevice.connected=false;h.advanceGamepad(16);InputDevice.connected=true;tap(h,A,12100);count(1,"Disconnect retained count");
 clean(h);tap(h,A,13000);h.activateGamepad(2);tap(h,A,13100);count(1,"Device change retained count");
 clean(h);tap(h,A,14000);h.pendingScreen=()->{};tap(h,A,14100);h.pendingScreen=null;tap(h,A,14200);count(1,"Pending screen retained count");
 clean(h);h.gamepad.bindings[0]=GamepadControls.NONE;h.gamepad.bindings[2]=GamepadControls.CLICK;tap(h,KeyEvent.KEYCODE_BUTTON_X,15000);tap(h,KeyEvent.KEYCODE_BUTTON_X,15100);count(2,"Rebound Select did not double click");h.gamepad.reset();
 clean(h);key(h,A,true,16000);check(h.handleGamepadKey(new KeyEvent(A,0,1,1)),"Repeat unhandled");key(h,A,false,16040);check(NativeBridge.matches(33,1,1,-1)==1,"Key repeat synthesized second click");
 clean(h);key(h,A,true,17000);h.gamepadButton(A,true,2);key(h,A,false,17040);check(h.padNativeDrag,"Dual source prematurely released");h.gamepadButton(A,false,2);check(!h.padNativeDrag&&NativeBridge.matches(33,1,1,-1)==1,"Dual reports duplicated press");
 // Same timing works at multiple zoom levels; native coordinates are transformed once.
 for(float zoom:new float[]{.5f,1f,2f}){clean(h);h.zoom=zoom;tap(h,A,18000);tap(h,A,18100);count(2,"Zoom blocked double");check(NativeBridge.hasMove((int)(320/zoom),(int)(200/zoom)),"Incorrect zoom coordinates");}h.zoom=1;
 // Pure policy boundaries: inclusive window, small jitter, nonmonotonic time, reset.
 GamepadClick143 c=new GamepadClick143();check(c.press(100,1,1,true)==1,"Policy first");c.release(120,1,1);
 check(c.press(420,4,5,true)==2,"Boundary/jitter should pair");c.release(440,4,5);check(c.press(500,4,5,true)==1,"Pair rearmed");
 c.release(520,4,5);check(c.press(510,4,5,true)==1,"Time reversal paired");c.release(530,4,5);c.reset();check(c.press(540,4,5,true)==1,"Policy reset retained");
 overlayCases();
 System.out.println("PASS "+checks+" controller checks: native double-click routing, release counts, zoom, remapping, repeats, dual reports, drag/hold, UI/command/target/build isolation, camera/focus/disconnect/device resets, expanding selection, D-pad wireframes, center lock and live command wheel");
 }
}
class NativeBridge {
 static String card="",nextCard="",wires="";static int afterCursor,unit=1;
 static String text(int id){return id==3?wires:card;}
 static int cursor;static final List<int[]>calls=new ArrayList<>();
 static void command(int op,int a,int b,int c,int d){calls.add(new int[]{op,a,b,c,d});if(op==35){card=nextCard;cursor=afterCursor;}}
 static int value(int id,int n){return id==0?cursor:id==40?unit:0;}
 static int count(int op){int n=0;for(int[]c:calls)if(c[0]==op)n++;return n;}
 static int matches(int op,int a,int b,int clicks){int n=0;for(int[]c:calls)if(c[0]==op&&c[1]==a&&c[2]==b&&(clicks<0||c[3]==clicks))n++;return n;}
 static boolean hasMove(int x,int y){for(int[]c:calls)if(c[0]==0&&c[1]==x&&c[2]==y)return true;return false;}
}
class DesktopControls{static boolean targetingCursor(int c){return c==1||c==2||c==4;}}
class EudScroll{double dx,dy;void reset(){}boolean pan(boolean e,double m,float x,float y,float z,float s){return false;}}
class Controls{boolean confirmBuild=true;}
class Rect{boolean contains(float x,float y){return false;}}
class Button{Rect rect=new Rect();}
class NativeHud{
 static final int WORLD_BOTTOM=376;int page,race;float minLeft=9999,maxBottom;
 Rect minimap=new Rect();boolean blocksWorld113(float x,float y,int w){return y>=376;}Object hit(float x,float y){return null;}
 static class Hit{int selectUnit=-1,slot=-1;RectF rect=new RectF();boolean more,localCancel191;String[] fields;}
 List<Hit>hits=new ArrayList<>();Hit fresh;
 List<Hit> currentCommands(String card,int type){return hits;}
 Hit commandHitForSlot(int slot,String card,int type){return fresh;}
 String hint(Hit hit){return hit.fields[1];}
 static int number(String[] f,int i,int fallback){try{return Integer.parseInt(f[i]);}catch(Exception e){return fallback;}}
 void drawCommandFace(Canvas c,Hit h,float x,float y){minLeft=Math.min(minLeft,x);maxBottom=Math.max(maxBottom,y+34);}
}
'''
files.append(write('org/openbw/androidtest/Gamepad143Test.java',harness))
production = [src/name for name in ('GamepadControls.java','GamepadClick143.java','ZoomPolicy196.java','GamepadOverlay.java')]
files += [str(path) for path in production]
subprocess.run([str(a.java_home/'bin/javac'),'-cp',str(a.json_jar),'-d',str(b/'classes'),*files],check=True)
run=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(b/'classes')+':'+str(a.json_jar),'org.openbw.androidtest.Gamepad143Test'],text=True,capture_output=True)
print(run.stdout+run.stderr,end='')
paths=[src/'NativeSurface.java',*production,r/'tests/GamepadOverlayCases.java.in',Path(__file__)]
report={'passed':run.returncode==0,'physicalAndroid':False,'scope':'Production controller methods and click policy with Android/JNI boundary shims; no physical controller execution','methods':methods,'result':run.stdout.strip(),'errors':run.stderr.strip(),'sourceSha256':{str(f.relative_to(r)):hashlib.sha256(f.read_bytes()).hexdigest()for f in paths}}
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');run.check_returncode()
