#!/usr/bin/env python3
"""Render production settings layouts and verify help ownership, fit and callbacks.

Retail Classic and Remastered fonts execute on the retained AWT Canvas adapter.
The room engine boundary counts rebuilds; this is not a phone latency test.
"""
from pathlib import Path
import argparse, ast, hashlib, importlib.util, json, os, re, subprocess, textwrap

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def main():
 p=argparse.ArgumentParser(description=__doc__)
 for key in ['classic-data','generation','java-home','json-jar','output','extractor']:p.add_argument('--'+key,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/menu-layout149.json')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert not out.is_relative_to(ROOT),'Keep caller artwork/captures outside source'
 names=['NativeArt','NativeGlue','NativeResults','RemasteredArt','RemasteredMenu','RemasteredFont','PortraitLayout134','FrontendViewport131','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','NativeMapInfo','NativeScenarioText','MapExpansion116','MatchSetup','RoomMatch','RoomProtocol','RoomSnapshot','NearbyMatch','NearbyProtocol','NearbyMapCodec','MatchSnapshot','EudPause104','PlayerNames96','DesktopGuide','GamepadSettings','EudInput95','ClassicMovies140','CinematicCatalog','CoreDataDiagnostics139']
 test_names=['run_remastered_ui.py','run_ui113.py','run_results46.py','run_menu_recovery.py','run_lobby_ui94.py','MenuLayout149Harness.java.in']
 tracked=[SRC/(name+'.java')for name in names]+[SRC/'NativeSurface.java',Path(__file__),*[ROOT/'tests'/name for name in test_names],ROOT/'app/src/main/assets/native/ui-languages.tsv']
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 archives=[a.classic_data/name for name in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']]
 inputs={str(f.resolve()):sha(f)for f in [*archives,a.extractor,a.json_jar]}
 targets={'font/font.gid','rez/glucustm.bin','rez/gluchat.bin','tileset/badlands.wpe','game/tfontgam.pcx'}
 targets|={prefix+'font'+size+'.fnt'for prefix in ['font/','files/font/']for size in ['8','10','12','14','16','16x','32','50']}
 targets|={'glue/palnl/'+name+'.pcx'for name in ['backgnd','tfont','teffect']}
 assets=out/'classic';extra=set()
 def extract(name):
  for slot,archive in enumerate(archives):
   dest=assets/str(slot)/name;dest.parent.mkdir(parents=True,exist_ok=True)
   result=subprocess.run([str(a.extractor),str(archive),name,str(dest)],capture_output=True)
   if result.returncode:dest.unlink(missing_ok=True)
   elif name.endswith('.bin'):extra.update(s.decode('cp1252').replace('\\','/').lower()for s in re.findall(rb'(?i:glue)[^\x00]*?\.(?i:pcx)',dest.read_bytes()))
 for name in sorted(targets):extract(name)
 for name in sorted(extra-targets):extract(name)
 asset_files=[f for f in assets.rglob('*')if f.is_file()]
 asset_files += [f for parent in ['font','sd','locales','hd2/glue/palnl']for f in (a.generation/parent).rglob('*')if f.is_file()]
 asset_before={str(f.resolve()):sha(f)for f in asset_files}
 # Reuse precisely the established AWT/retail font adapter, without executing
 # its unrelated extraction/whole-screen suite or changing its owner file.
 adapter=(ROOT/'tests/run_remastered_ui.py').read_text()
 start=adapter.index(" adapter=(ROOT/'tests/run_ui113.py').read_text()")
 end=adapter.index(' harness=a.harness.read_text()',start)
 env={'ROOT':ROOT,'SRC':SRC,'ast':ast,'textwrap':textwrap}
 exec(compile(textwrap.dedent(adapter[start:end]),'<retail Canvas/font adapter>','exec'),env)
 sources=env['sources']
 sources['org/openbw/androidtest/Hd2Movie.java']='package org.openbw.androidtest;import android.graphics.*;class Hd2Movie{Hd2Movie(java.io.File f,int w,int h){}Hd2Movie(java.io.File f,int w,int h,boolean classic){}Hd2Movie(java.io.File f,int w,int h,boolean classic,boolean cinema){}static void closeClassicResources140(){}void hold(){}boolean prepareHandoffFrame(double t,boolean loop){return false;}boolean drawLastFrame(Canvas c,float x,float y,float w,float h,Paint p){return false;}boolean draw(Canvas c,float x,float y,float w,float h,double t,boolean l,Paint p){return false;}void prepareFrame(double t,boolean loop){}boolean failed(){return true;}boolean hasFrame(){return false;}long durationMs(){return -1;}int displayWidth(){return 0;}int displayHeight(){return 0;}void close(){}}'
 sources['org/openbw/androidtest/CinematicAudio144.java']='package org.openbw.androidtest;class CinematicAudio144{CinematicAudio144(java.io.File f){}void sync(boolean paused,float gain,boolean ready){}long positionMs(){return 0;}boolean completed(){return true;}void close(){}}'
 sources['org/openbw/androidtest/CarbotPack141.java']='package org.openbw.androidtest;class CarbotPack141{static boolean isRenderDirectory(java.io.File f){return false;}}'
 sources['org/openbw/androidtest/GameLocales149.java']='package org.openbw.androidtest;class GameLocales149{static String campaignCode(){return "enUS";}static String installedText(String text){return null;}static java.io.File mediaFile(String path){return null;}static java.util.List<java.io.File> mediaFiles(String path){return java.util.Collections.emptyList();}}'
 sources['org/openbw/androidtest/GamepadControls.java']='package org.openbw.androidtest;class GamepadControls{boolean enabled=true,swapSticks;float pointerSpeed=1,cameraSpeed=1,deadZone=.18f;final int[] bindings=new int[12];static final int[] BUTTONS=new int[12];static final String[] BUTTON_LABELS={"A / Cross","B / Circle","X / Square","Y / Triangle","Left shoulder","Right shoulder","Left trigger","Right trigger","Select / View","Start / Menu","Left stick press","Right stick press"};static final String[] ACTION_LABELS={"None","Select / click","Move / interact","Cancel / back","Attack","Stop","Hold position","Select larvae","Previous group","Next group","Recall group","Assign group","Game menu","Zoom in","Zoom out","Precision pointer"};void reset(){}void save(Object prefs){}}'
 sources['org/openbw/androidtest/NativeHud.java']='package org.openbw.androidtest;class NativeHud{boolean gridHotkeys;NativeGlue glue;NativeArt.Font small,menuSmall,menuLarge,menuTiny;android.graphics.Bitmap panel(int w,int h,boolean b,boolean enabled){return glue.panel(w,h,b);}static int number(String[]f,int at,int fallback){try{return Integer.parseInt(f[at]);}catch(Exception e){return fallback;}}}'
 sources['android/graphics/Canvas.java']=sources['android/graphics/Canvas.java'].replace('public void drawRect(float','public void drawCircle(float x,float y,float radius,Paint p){shape(new java.awt.geom.Ellipse2D.Float(x-radius,y-radius,radius*2,radius*2),p);}public void drawRect(float',1)
 sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('public class Paint{','public class Paint{public static final int FILTER_BITMAP_FLAG=2;')
 sources['android/graphics/Canvas.java']=sources['android/graphics/Canvas.java'].replace('public void drawRect(float','public void drawLine(float x1,float y1,float x2,float y2,Paint p){shape(new java.awt.geom.Line2D.Float(x1,y1,x2,y2),p);}public void drawRect(float',1)
 spec=importlib.util.spec_from_file_location('methods',ROOT/'tests/run_lobby_ui94.py');methods=importlib.util.module_from_spec(spec);spec.loader.exec_module(methods)
 surface=(SRC/'NativeSurface.java').read_text()
 selected=['add','uiLine','menuHot','menuColor','redBorder','redButton','queueMenuButton','queueMenuButtonVisual','flushMenuButtons','body','dimBackground134','frontendBounds131','newCustomSetup113','currentMatchOptionsSetup113','prepareNearbyAfterFrame135','matchOptionsAvailable113','matchOptionsEditable113','openMatchOptions113','closeMatchOptions113','toggleMatchOption113','setExpandedLarvaSelection114','drawMapPopupBackground114','drawMatchOptions113','drawMatchRadio135','drawEudOption107','drawEudOptions107','drawSpeedOptions136','radio','gamepadLine','gamepadOption','gamepadChoice','gamepadSlider','desktopToggle','changeDesktop','desktopGuideHeading','drawDesktopGuide','drawDesktopSettings','drawControlGuides136','controlGuideBack136','drawGamepadSettings','gamepadToggle','drawControls','controlOption','drawEudKeys95','drawEudMouse105','menuButton','menuActionButton','option','navigationOption','toggle']
 raw_regions={name:methods.methods(surface,name) if hasattr(methods,'methods') else methods.method(surface,name) for name in selected}
 raw_regions['uiSizes149']=methods.extract_method(surface,re.search(r'if \(modal.equals\("ui-sizes"\)\) \{',surface))
 regions=dict(raw_regions)
 regions['uiSizes149']='private void drawUiSizes149(Canvas c,float x,float y) '+regions['uiSizes149'][regions['uiSizes149'].index('{'):]
 # Instrument body calls only to record painted regions and verify measured fit.
 # The production method bodies and callbacks otherwise execute unchanged.
 regions['body']=regions['body'].replace('    c.save();', '    recordHelp149(s,x,y,width,height);\n    c.save();',1)
 regions['uiLine']=regions['uiLine'].replace('    c.save();', '    recordLine149(label,font,x,y,width,height);\n    c.save();',1)
 template=(ROOT/'tests/MenuLayout149Harness.java.in').read_text()
 sources['org/openbw/androidtest/MenuLayout149Harness.java']=template.replace('/* METHODS */','\n'.join(regions.values()))
 files=[]
 for name,body in sources.items():
  f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body);files.append(f)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,files),*[str(SRC/(name+'.java'))for name in names]],check=True)
 result=subprocess.run([str(a.java_home/'bin/java'),'-Xmx512m','-Djava.awt.headless=true','-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.MenuLayout149Harness',str(assets),str(a.generation),str(out),str(ROOT/'app/src/main/assets/native/ui-languages.tsv')],capture_output=True,text=True)
 (out/'run.log').write_text(result.stdout+result.stderr);print(result.stdout+result.stderr);result.check_returncode()
 data=json.loads(next(line[7:]for line in result.stdout.splitlines()if line.startswith('RESULT ')))
 current_surface=(SRC/'NativeSurface.java').read_text()
 region_stable=all(value==(methods.extract_method(current_surface,re.search(r'if \(modal.equals\("ui-sizes"\)\) \{',current_surface))if name=='uiSizes149' else methods.method(current_surface,name))for name,value in raw_regions.items())
 stable=region_stable and all(before[str(f.relative_to(ROOT))]==sha(f)for f in tracked if f.name!='NativeSurface.java')
 assets_stable=asset_before=={str(f.resolve()):sha(f)for f in asset_files}
 report={'passed':stable and assets_stable and data['passed'],'testedBuild':149,'result':data,'sourceSha256':before,'testedRegionSha256':{k:hashlib.sha256(v.encode()).hexdigest()for k,v in raw_regions.items()},'inputSha256':inputs,'assetSha256':asset_before,'sourcesUnchangedDuringRun':stable,'surfaceScope':'Only the extracted source regions execute; their hashes are the NativeSurface dependencies.','assetsUnchangedDuringRun':assets_stable,'physicalAndroidTested':False,'renders':[{'file':f.name,'sha256':sha(f)}for f in sorted(out.glob('*.png'))],'limits':['Production option drawing/setters and RoomMatch execute with original fonts/art on host AWT Canvas.','Option clicks execute through a deterministic UI event queue and bound callbacks. Android MotionEvent dispatch and display fences are separate scopes.','Engine initialization is a counted boundary that rejects preparation during popup editing; avoided calls are measured, not device milliseconds.','The menu/HUD adapter supplies retail fonts and a simple backdrop: full in-game HD panel artwork is a separate HUD rendering scope. EUD profile and language setters are recorded boundaries; production radio rendering and choice callbacks execute.','Built-in UI translations are tested in nine languages; installed locale/media lookup, movie decoding and gamepad preference storage are boundary adapters, not exercised here. The full original GamepadControls source is separately validated by gamepad tests.', 'Native body/uiLine entry probes record measured rectangles without replacing production drawing; uiSizes149 extracts the unmodified Interface Sizes branch.', 'Network packet/order tests are covered by room-options135; no physical Android or radio performance claim.']}
 assert all(sha(path)==h for path,h in inputs.items()),'Caller inputs changed during test'
 a.report.write_text(json.dumps(report,indent=2)+'\n')
 if not report['passed']:raise RuntimeError('Sources changed during verification')

if __name__=='__main__':main()
