#!/usr/bin/env python3
"""Run real HUD/text and Surface input methods on the retained AWT Android adapter.

Caller MPQ artwork remains in build-native. This is host Canvas/input coverage,
not a physical Android claim. NativeBridge is a recorded command boundary.
"""
from pathlib import Path
import argparse, ast, hashlib, importlib.util, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--data',type=Path,required=True);p.add_argument('--extractor',type=Path,required=True)
 p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/ui113');p.add_argument('--report',type=Path,default=ROOT/'validation/ui113.json')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assets=out/'assets';a.report.unlink(missing_ok=True)
 names=['NativeArt','NativeHud','GameMessageLayout113','ZoomPolicy113','PortText','GameLanguage','ClassicFontCipher','CommandHint','CommandSlots','EudPointer105','NativeGlue','NativeResults','MenuLabels','MenuHotkeys','BriefingText']
 tracked=[SRC/(n+'.java')for n in names]+[SRC/'NativeSurface.java',Path(__file__),ROOT/'tests/Ui113Harness.java.in',ROOT/'tests/BriefingUi113Harness.java.in',ROOT/'tests/run_lobby_ui94.py',ROOT/'tests/run_results46.py',ROOT/'tests/run_menu_recovery.py',ROOT/'app/src/main/assets/native/ui-languages.tsv']
 before={str(x.relative_to(ROOT)):sha(x)for x in tracked};inputs={str(x.resolve()):sha(x)for x in [a.extractor,a.json_jar,a.java_home/'bin/java',a.java_home/'bin/javac']+[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]};steps=[]
 def run(name,cmd):
  start=time.monotonic();q=subprocess.run(list(map(str,cmd)),capture_output=True,text=True);steps.append({'name':name,'seconds':round(time.monotonic()-start,3),'exitCode':q.returncode,'output':(q.stdout+q.stderr)[-10000:]})
  if q.returncode:raise RuntimeError(name+' failed:\n'+q.stdout+q.stderr)
  return q.stdout
 targets={'game/'+r+n+'.pcx'for r in ['z','t','p']for n in ['console','conover','pbrempt','pbrfull']}|{'unit/cmdbtns/ticon.pcx','game/tfontgam.pcx','unit/cmdbtns/cmdicons.grp','arr/portdata.dat','arr/portdata.tbl','game/icons.grp','font/font.gid','rez/stat_txt.tbl','rez/statdata.bin','tileset/badlands.wpe'}
 targets|={'rez/glurdy'+r+'.bin'for r in 'ztp'}|{'glue/palr'+r+'/'+n+'.pcx'for r in 'ztp'for n in ['backgnd','tfont','teffect']}
 targets|={'unit/cmdbtns/'+r+'cmdbtns.grp'for r in 'ztp'}|{'dlgs/'+r+'.grp'for r in ['zerg','terran','protoss']}|{'rez/statbtn'+r+'.bin'for r in 'ztp'}
 targets|={prefix+'font'+size+'.fnt'for prefix in ['font/','files/font/']for size in ['8','10','12','14','16','16x','32','50']}
 for name in sorted(targets):
  for slot,archive in enumerate(['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']):
   dest=assets/str(slot)/name;dest.parent.mkdir(parents=True,exist_ok=True)
   q=subprocess.run([str(a.extractor),str(a.data/archive),name,str(dest)],capture_output=True)
   if q.returncode:dest.unlink(missing_ok=True)
 tree=ast.parse((ROOT/'tests/run_results46.py').read_text());sources=next(ast.literal_eval(n.value)for n in tree.body if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='sources'for t in n.targets))
 menu=(ROOT/'tests/run_menu_recovery.py').read_text();active=False;env={'sources':sources}
 for node in ast.parse(menu).body:
  code=ast.get_source_segment(menu,node)or''
  if code.startswith("sources.pop('org/openbw/androidtest/Results46Harness.java')"):active=True
  if active:
   if code.startswith("sources['org/openbw/androidtest/MenuRecoveryTest.java']"):break
   exec(compile(ast.Module(body=[node],type_ignores=[]),'<retained AWT shim>','exec'),env)
 sources.pop('org/openbw/androidtest/NativeHud.java',None)
 sources['android/graphics/Bitmap.java']=sources['android/graphics/Bitmap.java'].replace('public void recycle(){}','public Bitmap copy(Config c,boolean mutable){Bitmap b=new Bitmap(getWidth(),getHeight());b.image.setData(image.getData());return b;}public void setPixels(int[]p,int o,int stride,int x,int y,int w,int h){image.setRGB(x,y,w,h,p,o,stride);}public void recycle(){}')
 sources['android/graphics/Rect.java']=sources['android/graphics/Rect.java'].replace('public int left,top,right,bottom;','public int left,top,right,bottom;public Rect(){}public Rect(int l,int t,int r,int b){left=l;top=t;right=r;bottom=b;}')
 sources['android/graphics/RectF.java']=sources['android/graphics/RectF.java'].replace('public RectF(float','public RectF(){}public void set(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}public RectF(float')
 sources['android/graphics/Color.java']=sources['android/graphics/Color.java'].replace('public class Color{','public class Color{public static final int BLACK=0xff000000;')
 sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('public class Paint{','public class Paint{public enum Style{FILL,STROKE}public Style style=Style.FILL;public float stroke=1;public void setStyle(Style s){style=s;}public void setStrokeWidth(float v){stroke=v;}')
 sources['android/graphics/Path.java']='package android.graphics;public class Path{public java.awt.geom.Path2D.Float p=new java.awt.geom.Path2D.Float();public void moveTo(float x,float y){p.moveTo(x,y);}public void lineTo(float x,float y){p.lineTo(x,y);}public void close(){p.closePath();}}'
 canvas=sources['android/graphics/Canvas.java'].replace('public void drawRect(float l,float t,float r,float b,Paint p){g.setColor(new java.awt.Color(p.color,true));g.fill(new Rectangle2D.Float(l,t,r-l,b-t));}', 'public void shape(java.awt.Shape shape,Paint p){g.setColor(new java.awt.Color(p.color,true));if(p.style==Paint.Style.STROKE){g.setStroke(new BasicStroke(p.stroke));g.draw(shape);}else g.fill(shape);}public void drawRect(float l,float t,float r,float b,Paint p){shape(new Rectangle2D.Float(l,t,r-l,b-t),p);}public void drawRect(RectF r,Paint p){drawRect(r.left,r.top,r.right,r.bottom,p);}public void drawPath(android.graphics.Path path,Paint p){shape(path.p,p);}public void drawRoundRect(RectF r,float rx,float ry,Paint p){shape(new RoundRectangle2D.Float(r.left,r.top,r.width(),r.height(),rx*2,ry*2),p);}')
 canvas=canvas.replace('public void clipRect(float','public void clipRect(RectF r){clipRect(r.left,r.top,r.right,r.bottom);}public void clipRect(float')
 canvas=canvas.replace('AffineTransform t=AffineTransform.getTranslateInstance(dst.left,dst.top);t.scale(dst.width()/b.getWidth(),dst.height()/b.getHeight());g.drawImage(b.image,t,null);','java.awt.image.BufferedImage img=b.image;if(src instanceof Rect){Rect r=(Rect)src;img=img.getSubimage(r.left,r.top,r.width(),r.height());}AffineTransform t=AffineTransform.getTranslateInstance(dst.left,dst.top);t.scale(dst.width()/img.getWidth(),dst.height()/img.getHeight());g.drawImage(img,t,null);')
 sources['android/graphics/Canvas.java']=canvas
 sources['android/os/SystemClock.java']='package android.os;public class SystemClock{public static long now;public static long uptimeMillis(){return now;}}'
 sources['android/view/MotionEvent.java']='''package android.view;public class MotionEvent {
 public static final int ACTION_DOWN=0,ACTION_UP=1,ACTION_MOVE=2,ACTION_CANCEL=3,ACTION_POINTER_DOWN=5,BUTTON_PRIMARY=1;
 int action;float[]x,y;long time;public MotionEvent(int a,float x,float y,long t){this(a,new float[]{x},new float[]{y},t);}public MotionEvent(int a,float[]x,float[]y,long t){action=a;this.x=x;this.y=y;time=t;}
 public int getActionMasked(){return action;}public float getX(){return x[0];}public float getY(){return y[0];}public float getX(int i){return x[i];}public float getY(int i){return y[i];}public long getEventTime(){return time;}public int getPointerCount(){return x.length;}}'''
 sources['org/openbw/androidtest/NativePortrait.java']='package org.openbw.androidtest;import android.graphics.*;class NativePortrait{NativePortrait(NativeArt a,byte[]b,String[]n,int r){}void selection(int n){}void target(int n,boolean b){}void draw(Canvas c,float x,float y,float w,float h,double t,boolean p,boolean b){}void close(){}}'
 sources['org/openbw/androidtest/NativeScenarioText.java']='package org.openbw.androidtest;class NativeScenarioText{String text(int id){return "";}}'
 sources['org/openbw/androidtest/NativeBridge.java']=sources['org/openbw/androidtest/NativeBridge.java'].replace('static Path root;','''static java.util.List<int[]>commands=new java.util.ArrayList<>();static java.util.Map<Integer,Integer>values=new java.util.HashMap<>();static java.util.Map<Integer,String>texts=new java.util.HashMap<>();
 static int resizeWidth,resizeHeight;static void resize(int w,int h,double scale){resizeWidth=w;resizeHeight=h;}static void command(int a,int b,int c,int d,int e){commands.add(new int[]{a,b,c,d,e});}static int value(int a,int b){return values.containsKey(a)?values.get(a):a==1||a==30||a==40?-1:0;}static String text(int q){return texts.containsKey(q)?texts.get(q):"";}static void frame(Bitmap b,int n,double t){}static void minimap(Bitmap b){}static void wire(Bitmap b,int n){}static void cargoWire(Bitmap b,int n){}static java.nio.file.Path root;''')
 spec=importlib.util.spec_from_file_location('methods',ROOT/'tests/run_lobby_ui94.py');helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
 methods=['resizeWorld','syncSelectionOcclusion113','eudMouseTouch105','drawGameMessage113','drawMessage203','touch','blockWorldTouch113','gamepadWorld','desktopCursor','desktopWheel','gamepadButton','gamepadClick','blockPlacementTouch','placementButtonAt','cameraBottom']
 surface=(SRC/'NativeSurface.java').read_text();template=(ROOT/'tests/Ui113Harness.java.in').read_text()
 start=surface.index('    NativeArt.Widget textBox = glue.layout.get(65526)');end=surface.index('    glue.label(c, 65535',start)
 briefing='void drawBriefingText(Canvas c){\n'+surface[start:end]+'\n}'
 sources['org/openbw/androidtest/BriefingUi113Harness.java']=(ROOT/'tests/BriefingUi113Harness.java.in').read_text().replace('/* PRODUCTION_BRIEFING_DRAW */',briefing).replace('/* PRODUCTION_SCROLL_LIMIT */',helper.method(surface,'briefScrollLimit'))
 sources['org/openbw/androidtest/Ui113Harness.java']=template.replace('/* PRODUCTION_METHODS */','\n\n'.join(helper.method(surface,n)for n in methods))
 for name,code in sources.items():dest=out/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(code)
 run('compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',a.json_jar,'-d',out/'classes',*[out/n for n in sources],*[SRC/(n+'.java')for n in names]])
 text=run('render-and-input',[a.java_home/'bin/java','-Djava.awt.headless=true','-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.Ui113Harness',assets,out,ROOT/'app/src/main/assets/native/ui-languages.tsv'])
 result=json.loads(next(line[7:]for line in text.splitlines()if line.startswith('RESULT ')))
 routing={'tapChecksWorldBeforeNativeTarget':'if (!gamepadWorld(x, y))'in helper.method(surface,'touch'),'dragCrossingUiCancels':'blockWorldTouch113(action, x, y)'in helper.method(surface,'touch'),'zoomMigratesLegacyPreference':'prefs.getBoolean("allow-zoom", prefs.getBoolean("zoom-out", true))'in surface,'zoomRestoreObeysLock':'zoom=ZoomPolicy113.limit(allowZoom,'in helper.method(surface,'loadSlot'),'zoomSettingObeysLock':'if (!allowZoom) return;'in helper.method(surface,'drawClassicMenu'),'oldZoomSettingRemoved':'Allow zoom out'not in surface,'controllerMotionCancelsUiDrag':'if(padNativeDrag&&!gamepadWorld(padX,padY))'in helper.method(surface,'advanceGamepad'),'messageUsesMeasuredLayout':'drawGameMessage113(c, campaign.message)'in helper.method(surface,'draw'),'hintUsesMeasuredLayout':'GameMessageLayout113 hintLayout=GameMessageLayout113.fit'in helper.method(surface,'draw')}
 stable=before=={n:sha(ROOT/n)for n in before};inputs_stable=all(sha(n)==v for n,v in inputs.items())
 report={'testedBuild':113,'passed':result['passed']and all(routing.values())and stable and inputs_stable,'physicalAndroid':False,'sourcesUnchangedDuringRun':stable,'inputsUnchangedDuringRun':inputs_stable,'sourceSha256':before,'inputSha256':inputs,'sourceRoutingChecks':routing,'result':result,'steps':steps,'renders':[{'name':f.name,'sha256':sha(f)}for f in sorted(out.glob('*.png'))],'limits':['Production NativeHud/NativeArt and extracted actual NativeSurface methods run with AWT Canvas and recorded NativeBridge command boundary.','No Android GPU, touchscreen hardware, controller hardware or native engine execution claim.']}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':report['passed'],'result':result,'report':str(a.report)}))
 if not report['passed']:raise RuntimeError('UI gate failed or shared sources changed; rerun after freeze.')
if __name__=='__main__':main()
