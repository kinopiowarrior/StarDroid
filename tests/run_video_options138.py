#!/usr/bin/env python3
"""Exercise current Video options using retail fonts and extracted production handlers."""
from pathlib import Path
import argparse, ast, hashlib, importlib.util, json, os, re, subprocess, textwrap

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def main():
 p=argparse.ArgumentParser(description=__doc__)
 for key in ['classic-data','generation','java-home','json-jar','output','extractor']:p.add_argument('--'+key,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/video-options138.json')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert not out.is_relative_to(ROOT),'Keep caller art and captures outside source'
 names=['NativeArt','NativeGlue','NativeResults','RemasteredArt','RemasteredMenu','RemasteredFont','PortraitLayout134','FrontendViewport131','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','ZoomPolicy113','RendererSettings','NativeMapInfo','NativeScenarioText','MapExpansion116']
 tests=['run_remastered_ui.py','run_ui113.py','run_results46.py','run_menu_recovery.py','run_lobby_ui94.py','VideoOptions138Harness.java.in']
 tracked=[SRC/(name+'.java')for name in names]+[SRC/'NativeSurface.java',Path(__file__),*[ROOT/'tests'/name for name in tests],ROOT/'app/src/main/assets/native/ui-languages.tsv']
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 archives=[a.classic_data/name for name in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']]
 inputs={str(f.resolve()):sha(f)for f in [*archives,a.extractor,a.json_jar]}
 targets={'font/font.gid','rez/glucustm.bin','tileset/badlands.wpe','game/tfontgam.pcx'}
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
 assets_used=[f for f in assets.rglob('*')if f.is_file()]
 assets_used += [f for parent in ['font','sd','hd2/glue/palnl']for f in (a.generation/parent).rglob('*')if f.is_file()]
 asset_before={str(f.resolve()):sha(f)for f in assets_used}
 adapter=(ROOT/'tests/run_remastered_ui.py').read_text()
 start=adapter.index(" adapter=(ROOT/'tests/run_ui113.py').read_text()")
 end=adapter.index(' harness=a.harness.read_text()',start)
 env={'ROOT':ROOT,'SRC':SRC,'ast':ast,'textwrap':textwrap}
 exec(compile(textwrap.dedent(adapter[start:end]),'<retail Canvas/font adapter>','exec'),env)
 sources=env['sources']
 sources['android/content/SharedPreferences.java']='package android.content;public interface SharedPreferences{int getInt(String key,int fallback);Editor edit();interface Editor{Editor putInt(String key,int value);void apply();}}'
 sources['org/openbw/androidtest/Hd2Movie.java']='package org.openbw.androidtest;import android.graphics.*;class Hd2Movie{Hd2Movie(java.io.File f,int w,int h){}boolean draw(Canvas c,float x,float y,float w,float h,double t,boolean l,Paint p){return false;}void prepareFrame(double t,boolean l){}boolean prepareHandoffFrame(double t,boolean l){return false;}boolean failed(){return true;}boolean hasFrame(){return false;}long durationMs(){return -1;}int displayWidth(){return 0;}int displayHeight(){return 0;}void close(){}}'
 sources['org/openbw/androidtest/NativeHud.java']='package org.openbw.androidtest;class NativeHud{NativeGlue glue;NativeArt.Font menuSmall,menuLarge;android.graphics.Bitmap panel(int w,int h,boolean b,boolean enabled){return glue.panel(w,h,b);}static int number(String[]f,int at,int fallback){try{return Integer.parseInt(f[at]);}catch(Exception e){return fallback;}}}'
 sources['org/openbw/androidtest/NativeBridge.java']=sources['org/openbw/androidtest/NativeBridge.java'].replace('static java.util.List<int[]>commands=', 'static void setRemasteredEffects(boolean b){}static java.util.List<int[]>commands=')
 sources['android/graphics/Canvas.java']=sources['android/graphics/Canvas.java'].replace('public void drawRect(float','public void drawCircle(float x,float y,float r,Paint p){shape(new java.awt.geom.Ellipse2D.Float(x-r,y-r,r*2,r*2),p);}public void drawLine(float x,float y,float x2,float y2,Paint p){shape(new java.awt.geom.Line2D.Float(x,y,x2,y2),p);}public void drawRect(float',1)
 sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('public class Paint{','public class Paint{public static final int FILTER_BITMAP_FLAG=2;')
 spec=importlib.util.spec_from_file_location('methods',ROOT/'tests/run_lobby_ui94.py');methods=importlib.util.module_from_spec(spec);spec.loader.exec_module(methods)
 surface=(SRC/'NativeSurface.java').read_text();classic=methods.method(surface,'drawClassicMenu')
 def branch(name,after):
  start=classic.index('    } else if (modal.equals("'+name+'")) {')+len('    } else if (modal.equals("'+name+'")) {')
  return classic[start:classic.index('    } else if (modal.equals("'+after+'")) {',start)]
 selected=['add','uiLine','option','navigationOption','toggle','radio','saveSettings','setWideMode']
 regions={name:methods.method(surface,name)for name in selected}
 template=(ROOT/'tests/VideoOptions138Harness.java.in').read_text()
 sources['org/openbw/androidtest/VideoOptions138Harness.java']=template.replace('/* METHODS */','\n'.join(regions.values())).replace('/* VIDEO */',branch('video','network')).replace('/* SIZES */',branch('ui-sizes','misc'))
 routing={
  'oneVideoCheckbox':branch('video','network').count('"Large unit group icons"')==1,
  'noDuplicateSizesCheckbox':'"Large unit group icons"'not in branch('ui-sizes','misc'),
  'preferenceRestored':'largeGroupIcons = prefs.getBoolean("large-group-icons", false);'in surface,
  'preferenceReachesHud':'hud.largeGroupIcons = largeGroupIcons;'in surface,
  'videoFitsPanel':'modal.equals("video") ? 472' in classic and 'modal.equals("video") ? 438' in classic,
 }
 assert all(routing.values()),routing
 files=[]
 for name,body in sources.items():
  f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body);files.append(f)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,files),*[str(SRC/(name+'.java'))for name in names]],check=True)
 result=subprocess.run([str(a.java_home/'bin/java'),'-Xmx512m','-Djava.awt.headless=true','-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.VideoOptions138Harness',str(assets),str(a.generation),str(out),str(ROOT/'app/src/main/assets/native/ui-languages.tsv')],capture_output=True,text=True)
 (out/'run.log').write_text(result.stdout+result.stderr);print(result.stdout+result.stderr);result.check_returncode()
 data=json.loads(next(line[7:]for line in result.stdout.splitlines()if line.startswith('RESULT ')))
 stable=before=={n:sha(ROOT/n)for n in before};assets_stable=asset_before=={str(f.resolve()):sha(f)for f in assets_used}
 assert all(sha(path)==h for path,h in inputs.items()),'Caller inputs changed during test'
 report={'passed':stable and assets_stable and data['passed'],'result':data,'sourceSha256':before,'inputSha256':inputs,'assetSha256':asset_before,'sourceRoutingChecks':routing,'sourcesUnchangedDuringRun':stable,'assetsUnchangedDuringRun':assets_stable,'physicalAndroidTested':False,'renders':[{'file':f.name,'sha256':sha(f)}for f in sorted(out.glob('*.png'))],'scope':'Production Video/Interface branches, shared controls and saveSettings execute with retail game fonts on host AWT Canvas. Checks nonoverlapping hit rectangles, label widths, visible checkbox update, retained preference, size reset isolation and submenu/diagnostic callbacks in Classic/HD and solo/multiplayer. Panel backdrop is a host stand-in; actual HUD font sizing/palette and production control geometry execute. Android preferences are a counted host adapter; native renderer and full gameplay are not executed.'}
 a.report.write_text(json.dumps(report,indent=2)+'\n')
 if not report['passed']:raise RuntimeError('Sources changed during verification')

if __name__=='__main__':main()
