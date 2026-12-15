#!/usr/bin/env python3
"""Host input/render tests for production graphics controls and portrait state."""
from pathlib import Path
import argparse, ast, hashlib, importlib.util, json, subprocess, textwrap
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/graphics-controls131.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert not out.is_relative_to(ROOT),'Keep host captures outside the source package'
 spec=importlib.util.spec_from_file_location('extract',ROOT/'tests/run_lobby_ui94.py');extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
 # Reuse the established AWT graphics adapters, not Android's throwing SDK stubs.
 adapter=(ROOT/'tests/run_ui113.py').read_text();start=adapter.index(' tree=ast.parse(');end=adapter.index(' spec=importlib.util.spec_from_file_location',start)
 env={'ROOT':ROOT,'SRC':SRC,'ast':ast};exec(compile(textwrap.dedent(adapter[start:end]),'<AWT adapters>','exec'),env)
 sources={n:s for n,s in env['sources'].items() if n.startswith('android/graphics/') or n in ['android/view/MotionEvent.java','android/util/Log.java']}
 sources.update(json.loads((ROOT/'tests/graphics_controls131_adapters.json').read_text()))
 sources['org/openbw/androidtest/RendererSettings.java']='package org.openbw.androidtest;final class RendererSettings{static final int CPU=0,GPU=1;}'
 sources['android/graphics/Canvas.java']=sources['android/graphics/Canvas.java'].replace('public void drawRect(float','public void drawLine(float x,float y,float x2,float y2,Paint p){shape(new java.awt.geom.Line2D.Float(x,y,x2,y2),p);}public void drawCircle(float x,float y,float radius,Paint p){shape(new java.awt.geom.Ellipse2D.Float(x-radius,y-radius,radius*2,radius*2),p);}public void drawRect(float',1)
 surface=(SRC/'NativeSurface.java').read_text();activity=(SRC/'MainActivity.java').read_text()
 assert 'private volatile boolean multiplayerGame;' in surface, 'App Options policy must observe multiplayer transitions across threads'
 template=(ROOT/'tests/GraphicsControls131Harness.java.in').read_text()
 methods=['touch','applyHd2Selection','remasteredGraphics','graphicsChangesAllowed133','graphicsSettingsChanged133','switchGraphics','drawGraphicsSwitch','applyInterfaceGraphicsPolicy','loadGraphicsSettings','toggle','radio','option','navigationOption']
 prefix=(ROOT/'tests/Ui113Harness.java.in').read_text().split(' /* PRODUCTION_METHODS */')[0]
 prefix=prefix.replace('public final class Ui113Harness','final class Surface127').replace('import org.json.*;','import android.widget.*;import android.content.res.ColorStateList;import java.nio.file.Path;')
 prefix=prefix.replace('boolean enabled=true,vertical,placementButton,controlGroup;', 'boolean enabled=true,vertical,placementButton,controlGroup,graphicsSwitch;')
 prefix=prefix.replace('Button(RectF r){rect=r;action=()->{};}', 'Button(RectF r){rect=r;action=()->{};}Button(RectF r,Runnable a,boolean e){rect=r;action=a;enabled=e;}')
 prefix=prefix.replace('int controlGroupRows(){return 1;}float controlGroupScale(){return 1.5f;}', 'int groupRows=1;float groupScale=1.5f;int controlGroupRows(){return groupRows;}float controlGroupScale(){return groupScale;}')
 prefix=prefix.replace('void sfx(String s){}', 'void sfx(String s){audioCalls++;}')
 source=template.replace('/* SURFACE_PREFIX */',prefix).replace('/* SURFACE_METHODS */','\n'.join(extract.method(surface,m) for m in methods)).replace('/* RADIO_METHOD */','\n'.join(extract.method(activity,m) for m in ['showBattlefieldSprites','graphicsChangesAllowed133']))
 video=surface.split('    } else if (modal.equals("video")) {',1)[1].split('    } else if (modal.equals("network")) {',1)[0]
 source=source.replace('/* VIDEO_BODY */',video)
 assert 'modal.equals("video") ? 448' in surface and 'modal.equals("video") ? 404' in surface and 'y = modal.equals("video") ? 16 : 32' in surface
 assert '.putBoolean("remastered-effects", enhancedEffects)' in surface and '.putBoolean("show-graphics-switch", showGraphicsSwitch)' in surface
 sources['org/openbw/androidtest/GraphicsControls131Harness.java']=source
 tracked=[SRC/(n+'.java') for n in ['NativeSurface','NativePortrait','NativeHud','MainActivity','Hd2SpritePack','ZoomPolicy113']]
 tracked += [Path(__file__),ROOT/'tests/GraphicsControls131Harness.java.in',ROOT/'tests/graphics_controls131_adapters.json',ROOT/'tests/Ui113Harness.java.in',ROOT/'tests/run_lobby_ui94.py',ROOT/'tests/run_ui113.py',ROOT/'tests/run_results46.py',ROOT/'tests/run_menu_recovery.py']
 before={str(f.relative_to(ROOT)):sha(f) for f in tracked}
 files=[]
 for name,body in sources.items():f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body);files.append(f)
 production=[SRC/(n+'.java') for n in ['NativePortrait','Hd2SpritePack','ZoomPolicy113']]
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-d',str(out/'classes'),*map(str,files+production)],check=True)
 r=subprocess.run([str(a.java_home/'bin/java'),'-Djava.awt.headless=true','-cp',str(out/'classes'),'org.openbw.androidtest.GraphicsControls131Harness',str(out)],capture_output=True,text=True)
 (out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr);r.check_returncode()
 result=json.loads(next(x[7:] for x in r.stdout.splitlines() if x.startswith('RESULT ')))
 assert before=={str(f.relative_to(ROOT)):sha(f) for f in tracked},'Sources changed during verification'
 report={**result,'sourceSha256':before,'physicalAndroidTested':False,'scope':'Full production NativePortrait and Hd2SpritePack; extracted production NativeSurface touch/draw/switch/policy and MainActivity graphics-style radio-group methods execute on host widget/native/Canvas adapters. Includes input routing, persisted graphics selection, selection/time preservation, lazy Classic decoder release/reopen, SD/HD switch geometry, and Video Options geometry at three widths. Multiplayer state fixtures verify hidden controls, stale tap/drag/checkbox/radio rejection, unchanged selected style and visibility preferences, deferred background selection, and restored singleplayer/replay controls. Renderer radios remain available and call a setter adapter; production renderer dispatch and memory policy are tested separately. These fixtures do not emulate a live network transport. Asynchronous real HD playback, native simulation, device widgets and GPU rendering are separate tests.'}
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
