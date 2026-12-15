#!/usr/bin/env python3
"""Current touch layout/preferences/hold methods; recorded native command boundary."""
from pathlib import Path
import ast,hashlib,json,re,subprocess,shutil
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 out=ROOT/'build-native/normal-controls192';src=out/'src';classes=out/'classes';src.mkdir(parents=True,exist_ok=True);classes.mkdir(exist_ok=True)
 tree=ast.parse((ROOT/'tests/run_results46.py').read_text());files=next(ast.literal_eval(n.value)for n in tree.body if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='sources'for t in n.targets));files={k:v for k,v in files.items()if k.startswith('android/graphics/')}
 files['android/graphics/RectF.java']=files['android/graphics/RectF.java'].replace('public float width()', 'public boolean equals(Object o){if(!(o instanceof RectF))return false;RectF r=(RectF)o;return left==r.left&&top==r.top&&right==r.right&&bottom==r.bottom;}public float centerX(){return (left+right)/2;}public float centerY(){return (top+bottom)/2;}public float width()')
 files['android/graphics/Canvas.java']=files['android/graphics/Canvas.java'].replace('public void translate(', 'public void scale(float x,float y){g.scale(x,y);}public void translate(')
 files['android/os/SystemClock.java']='package android.os;public class SystemClock{public static long now;public static long uptimeMillis(){return now;}}'
 files['android/content/SharedPreferences.java']='package android.content;public interface SharedPreferences{String getString(String k,String d);Editor edit();interface Editor{Editor putString(String k,String v);void apply();}}'
 files['org/openbw/androidtest/NativeBridge.java']='package org.openbw.androidtest;class NativeBridge{static int[] counts=new int[10];static int selection,assignments,recalls;static int value(int code,int index){return counts[index];}static void command(int code,int group,int assign,int a,int b){if(code!=25)return;if(assign!=0){counts[group]=selection;assignments++;}else{selection=counts[group];recalls++;}}}'
 files['org/openbw/androidtest/NativeArt.java']='package org.openbw.androidtest;import android.graphics.*;class NativeArt{static Paint PIXELS=new Paint();}'
 files['org/openbw/androidtest/RemasteredArt.java']='package org.openbw.androidtest;import android.graphics.*;class RemasteredArt{static void draw(Canvas c,Bitmap b,float x,float y,Paint p){c.drawBitmap(b,x,y,p);}}'
 files['org/openbw/androidtest/NativeHud.java']='''package org.openbw.androidtest;import android.graphics.*;import java.util.*;class NativeHud{boolean compactConsole137;static class Font{void draw(Canvas c,String t,float x,float y,int width,int align,int color,int wrap){Paint p=new Paint();p.setColor(0xffb5dd78);p.setTextSize(15);c.drawText(t,x+5,y+15,p);}}final Font large=new Font(),small=new Font();Bitmap panel(int w,int h,boolean a,boolean b){Bitmap image=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);Paint p=new Paint();p.setColor(0xff263f68);new Canvas(image).drawRect(0,0,w,h,p);return image;}void selectionButton(Canvas c,RectF r,boolean active){draw(c,r,0xff9abe31);}void commandModeButton(Canvas c,RectF r,boolean attack){draw(c,r,0xff498ece);}void draw(Canvas c,RectF r,int color){Paint p=new Paint();p.setColor(color);c.drawRect(r.left,r.top,r.right,r.bottom,p);}List<RectF> selectionOcclusion113(int w){return Collections.emptyList();}}'''
 surface=(SRC/'NativeSurface.java').read_text();selected=['campaignTimerTop192','controlGroup','sideControlsAvailable192','sideControlsActive192','sideMargin192','controlGroupRect192','updateControlGroupHold192','controlGroupScale','controlGroupRows','drawControlGroups','selectionButtonRect149','drawSelectionButton','drawCommandModeButton','drawControls','physicalScale','lx','ly']
 regions={n:method(surface,n)for n in selected};body=(ROOT/'tests/NormalControls192Harness.java.in').read_text();body=body.replace('/* METHODS */','private RectF lowerSelectionRect149;private NativeHud lowerSelectionHud149;private long lowerSelectionKey149;\n'+'\n'.join(regions.values()))
 files['org/openbw/androidtest/NormalControls192Harness.java']=body
 for n in ['ControlSettings','SideControls192','SelectionButtonLayout149']:files['org/openbw/androidtest/'+n+'.java']=(SRC/(n+'.java')).read_text()
 tracked=[SRC/n for n in ['ControlSettings.java','SideControls192.java','SelectionButtonLayout149.java','NativeSurface.java']]+[Path(__file__),ROOT/'tests/NormalControls192Harness.java.in',ROOT/'tests/run_results46.py',ROOT/'tests/run_lobby_ui94.py']
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 for name,text in files.items():p=src/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(text)
 jdk=ROOT/'.tools/jdk-17.0.21+9';jar=ROOT/'build-native/json-20240303.jar';cp=str(classes)+':'+str(jar)
 build=subprocess.run([str(jdk/'bin/javac'),'--release','8','-cp',str(jar),'-d',str(classes),*map(str,src.rglob('*.java'))],capture_output=True,text=True);(out/'compile.log').write_text(build.stdout+build.stderr);print(build.stdout+build.stderr);build.check_returncode()
 run=subprocess.run([str(jdk/'bin/java'),'-Djava.awt.headless=true','-cp',cp,'org.openbw.androidtest.NormalControls192Harness',str(out)],capture_output=True,text=True);(out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode()
 result=json.loads(next(s[7:]for s in run.stdout.splitlines()if s.startswith('RESULT ')))
 # These are integration guards in addition to actual handler execution.
 assert 'interruptInputNow136();'in method(surface,'surfaceChanged')
 assert 'sideControlsActive192()?sideMargin192():0' in method(surface,'renderCanvas')
 assert 'sideControlsActive192()?-sideMargin192():0' in method(surface,'desktopMotion')
 assert 'button.rect.right>0&&button.rect.left<logicalWidth' in method(surface,'syncSelectionOcclusion113')
 assert 'c.save();c.clipRect(0,0,logicalWidth,480);\n      hud.draw' in surface
 stable=before=={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 report={'passed':stable,'sourceSha256':before,'sourceUnchangedDuringRun':stable,'testedRegionSha256':{n:hashlib.sha256(s.encode()).hexdigest()for n,s in regions.items()},'results':result,'renders':[{'name':p.name,'sha256':sha(p)}for p in out.glob('*.png')],'physicalDeviceTested':False,'limits':['Actual production Surface drawing geometry/control actions, persisted preferences and hold timing execute on a host Canvas and recorded native command boundary.','Artwork, fonts and native group assignment are boundary adapters here; screenshots show layout only. Retail HD wireframe conversion is a separate test.','Android touch dispatch, cutout hardware and physical mouse/gamepad hardware have not been tested.']}
 (ROOT/'validation/normal-controls192.json').write_text(json.dumps(report,indent=2)+'\n')
 if not stable:raise RuntimeError('Source changed during run; repeat after freeze')
if __name__=='__main__':main()
