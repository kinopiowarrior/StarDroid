#!/usr/bin/env python3
"""Audit natural hallucination lifetime/HUD and automatic rescue color retention.

Caller supplies CORE_DIR and original StarCraft.mpq. The menu76 harness must first
have generated its Android/AWT shims and extractor (run_menu_recovery.py).
Captures and extracted original assets remain in ignored build-native only.
"""
import argparse, hashlib, json, os, shutil, subprocess, sys
from pathlib import Path

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('core',type=Path);p.add_argument('starcraft',type=Path)
p.add_argument('--engine',type=Path,default=root/'native-engine')
p.add_argument('--skip-native-build',action='store_true')
p.add_argument('--native-build-label',type=int,default=93,help='Recorded native build number; use 92 for the immutable pre-integration baseline')
p.add_argument('--javac',default='javac');p.add_argument('--java',default='java')
a=p.parse_args();out=root/'build-native/reported-status93';out.mkdir(parents=True,exist_ok=True)
records=[]
def digest(path):
    h=hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda:stream.read(1024*1024),b''):h.update(block)
    return h.hexdigest()
def source_hashes():
    source=root/'app/src/main/java/org/openbw/androidtest'
    files=[Path(__file__).resolve(),root/'tests/native_reported_status93.cpp',root/'tests/native_controls80.cpp',root/'tests/ReportedStatus93Test.java',
           *sorted((root/'native').rglob('*.h')),*sorted((root/'native').rglob('*.cpp')),
           *sorted(a.engine.rglob('*.h')),
           *[source/(name+'.java')for name in ('NativeHud','NativeArt','ClassicFontCipher','NativeScenarioText','NativeMapInfo','GameLanguage','PortText','CommandSlots','CommandHint')],
           root/'app/src/main/assets/native/commands.json']
    return {os.path.relpath(path,root):digest(path)for path in files}
before_sources=source_hashes()
input_paths=[a.starcraft.resolve(),*[a.core.resolve()/name for name in ('STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq')]]
before_inputs={str(path):digest(path)for path in input_paths}
def run(name,command):
    executable=Path(command[0])
    if executable.is_file() and not os.access(executable,os.X_OK):executable.chmod(executable.stat().st_mode|0o111)
    result=subprocess.run(list(map(str,command)),cwd=root,capture_output=True,text=True)
    (out/(name+'.log')).write_text(result.stdout+result.stderr)
    records.append({'name':name,'passed':result.returncode==0,'results':[v for v in result.stdout.splitlines() if v.startswith(('PASS ','RESULT ','FAIL '))]})
    print(('PASS ' if result.returncode==0 else 'FAIL ')+name,flush=True)
    if result.returncode:raise RuntimeError((result.stdout+result.stderr)[-9000:])

completed=False
try:
    binary=out/'native-reported-status93'
    if not a.skip_native_build:
        smacker=out/'smacker.o';run('smacker',['gcc','-O2','-c',root/'vendor/libsmacker/smacker.c','-o',smacker])
        run('native-build',[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
            *['-I'+str(a.engine.resolve()/n)for n in ('','ui','web')],root/'tests/native_reported_status93.cpp',root/'native/generated/wasm_backend.cpp',smacker,'-o',binary])
    binary.chmod(binary.stat().st_mode|0o111)
    run('native',[binary,a.core.resolve(),a.starcraft.resolve(),out])
    from PIL import Image
    for capture in out.glob('*.ppm'):
        with Image.open(capture) as image:image.save(capture.with_suffix('.png'))
    menu=root/'build-native/menu76';shutil.copytree(menu/'android',out/'android',dirs_exist_ok=True)
    bitmap=out/'android/graphics/Bitmap.java';text=bitmap.read_text();text=text.replace('public void recycle()',
        'public Bitmap copy(Config c,boolean mutable){Bitmap b=new Bitmap(getWidth(),getHeight());b.image.setRGB(0,0,getWidth(),getHeight(),image.getRGB(0,0,getWidth(),getHeight(),null,0,getWidth()),0,getWidth());return b;}public void setPixels(int[]p,int o,int s,int x,int y,int w,int h){image.setRGB(x,y,w,h,p,o,s);}public void recycle()');bitmap.write_text(text)
    # The menu shim ignores source rectangles; the full HUD needs true crops.
    canvas=out/'android/graphics/Canvas.java';text=canvas.read_text();text=text.replace('AffineTransform t=AffineTransform.getTranslateInstance(dst.left,dst.top);',
        'if(src instanceof Rect){Rect r=(Rect)src;g.drawImage(b.image,(int)dst.left,(int)dst.top,(int)dst.right,(int)dst.bottom,r.left,r.top,r.right,r.bottom,null);return;}AffineTransform t=AffineTransform.getTranslateInstance(dst.left,dst.top);');canvas.write_text(text)
    rect=out/'android/graphics/Rect.java';text=rect.read_text().replace('public int left,', 'public Rect(){}public Rect(int l,int t,int r,int b){set(l,t,r,b);}public void set(int l,int t,int r,int b){left=l;top=t;right=r;bottom=b;}public int left,');rect.write_text(text)
    rect=out/'android/graphics/RectF.java';text=rect.read_text().replace('public float left,', 'public RectF(){this(0,0,0,0);}public void set(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}public float left,');rect.write_text(text)
    paint=out/'android/graphics/Paint.java';text=paint.read_text().replace('public boolean filtered;', 'public enum Style {FILL,STROKE}public Style style=Style.FILL;public float strokeWidth=1;public void setStyle(Style s){style=s;}public void setStrokeWidth(float w){strokeWidth=w;}public boolean filtered;');paint.write_text(text)
    canvas=out/'android/graphics/Canvas.java';text=canvas.read_text().replace('public void drawText(', 'public void drawRoundRect(RectF r,float x,float y,Paint p){g.setColor(new java.awt.Color(p.color,true));java.awt.Shape shape=new RoundRectangle2D.Float(r.left,r.top,r.width(),r.height(),x*2,y*2);if(p.style==Paint.Style.STROKE){g.setStroke(new BasicStroke(p.strokeWidth));g.draw(shape);}else g.fill(shape);}public void drawText(');canvas.write_text(text)
    (out/'android/graphics/Path.java').write_text('package android.graphics;public class Path {public java.awt.geom.Path2D.Float shape=new java.awt.geom.Path2D.Float();public void moveTo(float x,float y){shape.moveTo(x,y);}public void lineTo(float x,float y){shape.lineTo(x,y);}public void close(){shape.closePath();}}')
    text=canvas.read_text().replace('public void drawText(', 'public void drawRect(RectF r,Paint p){drawRect(r.left,r.top,r.right,r.bottom,p);}public void drawPath(Path p,Paint ink){g.setColor(new java.awt.Color(ink.color,true));g.fill(p.shape);}public void drawText(');canvas.write_text(text)
    package=out/'org/openbw/androidtest';package.mkdir(parents=True,exist_ok=True)
    bridge=(menu/'org/openbw/androidtest/NativeBridge.java').read_text().replace('import android.graphics.*;', 'import android.graphics.*;import java.nio.file.Path;')
    bridge=bridge.replace('static Path root;',r'''static Map<Integer,String> texts=new HashMap<>();static Map<Integer,Integer> values=new HashMap<>();static byte[] wirePixels;static Bitmap world;
 static String text(int query){return texts.containsKey(query)?texts.get(query):"";}
 static int value(int query,int index){return values.containsKey(query)?values.get(query):0;}
 static void load(Path directory,String name)throws Exception {
  texts.clear();values.clear();for(int query:new int[]{0,1,2,3,4,14})texts.put(query,new String(Files.readAllBytes(directory.resolve(name+"-text-"+query+".txt")),"UTF-8"));
  for(String row:Files.readAllLines(directory.resolve(name+"-values.tsv"))){String[] f=row.split("\t");values.put(Integer.parseInt(f[0]),Integer.parseInt(f[1]));}
  wirePixels=Files.readAllBytes(directory.resolve(name+"-wire.rgba"));world=new Bitmap(640,480);world.image=javax.imageio.ImageIO.read(directory.resolve(name+".png").toFile());
 }
 static void wire(Bitmap bitmap,int index){int[] pixels=new int[bitmap.getWidth()*bitmap.getHeight()];for(int i=0;i<pixels.length;++i)pixels[i]=(wirePixels[4*i+3]&255)<<24|(wirePixels[4*i]&255)<<16|(wirePixels[4*i+1]&255)<<8|(wirePixels[4*i+2]&255);bitmap.setPixels(pixels,0,bitmap.getWidth(),0,0,bitmap.getWidth(),bitmap.getHeight());}
 static void minimap(Bitmap bitmap){} // Supplied independently in the minimap94 renderer regression.
 static void cargoWire(Bitmap bitmap,int index){}
 static Path root;''')
    (package/'NativeBridge.java').write_text(bridge)
    (package/'NativePortrait.java').write_text('package org.openbw.androidtest;import android.graphics.*;final class NativePortrait implements AutoCloseable {NativePortrait(NativeArt a,byte[] b,String[] c){}NativePortrait(NativeArt a,byte[] b,String[] c,int graphic){}void selection(int n){}void target(int a,boolean b){}void draw(Canvas c,float a,float b,float d,float e,double f,boolean g,boolean h){}public void close(){}}\n')
    assets=out/'assets';extract=menu/'extract-interface';extract.chmod(extract.stat().st_mode|0o111)
    names=['unit/cmdbtns/cmdicons.grp','unit/cmdbtns/ticon.pcx','game/tfontgam.pcx','rez/statdata.bin','rez/stat_txt.tbl','arr/portdata.dat','arr/portdata.tbl','game/icons.grp']
    for race in 'ztp':names += ['game/'+race+n+'.pcx'for n in ('console','conover','pbrempt','pbrfull')]+['rez/statbtn'+race+'.bin','unit/cmdbtns/'+race+'cmdbtns.grp']
    names+=['dlgs/'+race+'.grp'for race in ('zerg','terran','protoss')]+['font/font'+str(n)+'.fnt'for n in (8,10,16)]+['tileset/'+era+'.wpe'for era in ('badlands','platform','install','ashworld','jungle','desert','ice','twilight')]
    for name in names:
        success=False
        for slot,archive in ((2,'patch_rt.mpq'),(1,'BROODAT.MPQ'),(0,'STARDAT.MPQ')):
            target=assets/str(slot)/name;target.parent.mkdir(parents=True,exist_ok=True)
            extract.chmod(extract.stat().st_mode|0o111)
            result=subprocess.run([str(extract),str(a.core.resolve()/archive),name,str(target)],capture_output=True)
            if result.returncode==0:success=True;break
            target.unlink(missing_ok=True)
        if not success:raise RuntimeError('Missing original asset '+name)
    source=root/'app/src/main/java/org/openbw/androidtest';jar=root/'build-native/json-20240303.jar'
    classes=out/'classes';classes.mkdir(exist_ok=True)
    real=[source/(name+'.java')for name in ('NativeHud','NativeArt','ClassicFontCipher','NativeScenarioText','NativeMapInfo','GameLanguage','PortText','CommandSlots','CommandHint')]
    run('hud-build',[a.javac,'--release','8','-classpath',jar,'-d',classes,*sorted((out/'android').rglob('*.java')),*sorted(package.glob('*.java')),*real,root/'tests/ReportedStatus93Test.java'])
    run('hud',[a.java,'-Djava.awt.headless=true','-cp',str(classes)+os.pathsep+str(jar),'org.openbw.androidtest.ReportedStatus93Test',assets,out,out,root/'app/src/main/assets/native/commands.json'])
    completed=True
finally:
    stable_sources=before_sources==source_hashes()
    stable_inputs=all(digest(path)==value for path,value in before_inputs.items())
    report={'build':93,'nativeBuildTested':a.native_build_label,'passed':completed and stable_sources and stable_inputs,'physicalAndroidTested':False,'productionChangesRequired':False,'portraitRenderingTested':False,'cases':records,'sourceSha256':before_sources,'callerInputSha256':before_inputs,'sourcesUnchangedDuringRun':stable_sources,'callerInputsUnchangedDuringRun':stable_inputs,'nativeBinarySha256':digest(binary)if binary.is_file()else None}
    (root/'validation/reported-status93.json').write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit(1)
