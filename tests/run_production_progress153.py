#!/usr/bin/env python3
"""Raster-check production progress for all races, modes, kinds and scale factors."""
from pathlib import Path
import argparse, hashlib, json, re, subprocess, zipfile
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/progress153')
 p.add_argument('--original-pcx',type=Path);p.add_argument('--baseline-source',type=Path)
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 production=(SRC/'NativeHud.java').read_text();art=(SRC/'NativeArt.java').read_text();pcx=art[art.index('  static final class PCX {'):art.index('\n  static Bitmap grp(')]
 pcx=pcx.replace('  static final class PCX {','  static final class PCX {\n    PCX(byte[] b, boolean alpha, int glass, boolean fixture) {}')
 remastered=(SRC/'RemasteredArt.java').read_text()
 graphics={
 'Bitmap.java':'''package android.graphics;import java.awt.image.*;public class Bitmap{public BufferedImage image;public enum Config{ARGB_8888}public Bitmap(int w,int h){image=new BufferedImage(w,h,BufferedImage.TYPE_INT_ARGB);}public static Bitmap createBitmap(int w,int h,Config c){return new Bitmap(w,h);}public static Bitmap createBitmap(int[] p,int w,int h,Config c){Bitmap b=new Bitmap(w,h);b.image.setRGB(0,0,w,h,p,0,w);return b;}public int getWidth(){return image.getWidth();}public int getHeight(){return image.getHeight();}public int readCount;public int getPixel(int x,int y){readCount++;return image.getRGB(x,y);}}''',
 'RectF.java':'''package android.graphics;public class RectF{public float left,top,right,bottom;public RectF(){}public RectF(float l,float t,float r,float b){set(l,t,r,b);}public void set(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}public float width(){return right-left;}public float height(){return bottom-top;}}''',
 'Rect.java':'''package android.graphics;public class Rect{public int left,top,right,bottom;public Rect(int l,int t,int r,int b){left=l;top=t;right=r;bottom=b;}}''',
 'Paint.java':'''package android.graphics;public class Paint{}''',
 'Color.java':'''package android.graphics;public class Color{public static int rgb(int r,int g,int b){return 0xff000000|r<<16|g<<8|b;}}''',
 'Canvas.java':'''package android.graphics;import java.awt.*;import java.awt.geom.*;import java.util.*;public class Canvas{Graphics2D g;ArrayList<Graphics2D> stack=new ArrayList<>();public Canvas(Bitmap b){g=b.image.createGraphics();g.setRenderingHint(RenderingHints.KEY_INTERPOLATION,RenderingHints.VALUE_INTERPOLATION_NEAREST_NEIGHBOR);}public int save(){stack.add(g);g=(Graphics2D)g.create();return stack.size();}public void restore(){g.dispose();g=stack.remove(stack.size()-1);}public void restoreToCount(int n){while(stack.size()>=n)restore();}public void scale(float x,float y){g.scale(x,y);}public void clipRect(float l,float t,float r,float b){g.clip(new Rectangle2D.Float(l,t,r-l,b-t));}public void drawBitmap(Bitmap b,float x,float y,Paint p){g.drawImage(b.image,AffineTransform.getTranslateInstance(x,y),null);}public void drawBitmap(Bitmap b,Rect src,RectF dst,Paint p){java.awt.image.BufferedImage image=b.image;if(src!=null)image=image.getSubimage(src.left,src.top,src.right-src.left,src.bottom-src.top);AffineTransform t=AffineTransform.getTranslateInstance(dst.left,dst.top);t.scale(dst.width()/image.getWidth(),dst.height()/image.getHeight());g.drawImage(image,t,null);}}'''}
 stub_art='''package org.openbw.androidtest;import android.graphics.*;import java.util.*;class NativeArt{static final Paint PIXELS=new Paint();static int u16(byte[] b,int at){return (b[at]&255)|((b[at+1]&255)<<8);}static class Font{void draw(Canvas c,String t,float x,float y,float w,int a,int b,int d){}}static class Widget{int x,y,w=108,h=9;Widget(int id){x=id==7?30:id==13?45:id==14?50:60;y=id==13?55:35;}}static class Dialog{int last;Widget get(int id){if(id==7||id==13||id==14||id==16){last=id;return new Widget(id);}return null;}}'''+pcx+'}'
 stub_hud='''package org.openbw.androidtest;import android.graphics.*;import java.util.*;class NativeHud{boolean readOnly159;int race;NativeArt.PCX progressEmpty,progressFull;final NativeArt.Dialog production=new NativeArt.Dialog();final NativeArt.Font small=new NativeArt.Font(),tiny=new NativeArt.Font();final Paint consolePaint137=new Paint();final ProductionProgress152 productionProgress152=new ProductionProgress152();static class Hit{RectF rect;int cancel;}final List<Hit> hits=new ArrayList<>();String string(int n,String fallback){return fallback;}void singleLine137(Canvas c,NativeArt.Font f,String s,float x,float y,float w,int align){}Bitmap icon(int i,int r){return null;}Bitmap frame(int n){return null;}void image(Canvas c,Bitmap b,float x,float y){if(b!=null)RemasteredArt.draw(c,b,x,y,NativeArt.PIXELS);}'''+method(production.replace('  static int number(', '  public static int number('),'number')+'\n/* DRAW */\n}'
 stub_remastered='''package org.openbw.androidtest;import android.graphics.*;import java.util.*;class RemasteredArt{static Map<Bitmap,Bitmap> replacements=new IdentityHashMap<>();static Bitmap replacement(Bitmap b){return replacements.get(b);}'''+method(remastered.replace('  static void draw(', '  public static void draw('),'draw')+'}'
 results={};tracked=[SRC/'NativeHud.java',SRC/'ProductionProgress152.java',SRC/'NativeArt.java',SRC/'RemasteredArt.java',Path(__file__),ROOT/'tests/ProductionProgress153Harness.java.in'];binding={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 versions={'fixed':(production,(SRC/'ProductionProgress152.java').read_text())}
 if a.baseline_source:
  with zipfile.ZipFile(a.baseline_source)as z:
   name=next(n for n in z.namelist()if n.endswith('/app/src/main/java/org/openbw/androidtest/NativeHud.java'));versions['before']=(z.read(name).decode(),z.read(name.replace('NativeHud.java','ProductionProgress152.java')).decode())
 for label,(hud_source,helper_source) in versions.items():
  directory=out/label;src=directory/'src';classes=directory/'classes';classes.mkdir(parents=True,exist_ok=True)
  sources={'android/graphics/'+name:body for name,body in graphics.items()}
  sources.update({'org/openbw/androidtest/NativeArt.java':stub_art,'org/openbw/androidtest/NativeHud.java':stub_hud.replace('/* DRAW */',method(hud_source,'drawProduction')),'org/openbw/androidtest/RemasteredArt.java':stub_remastered,
   'org/openbw/androidtest/NativeBridge.java':'package org.openbw.androidtest;class NativeBridge{static int kind,target,race;static int value(int key,int n){return key==3?kind:key==4?target:key==5?race:key==1?106:-1;}}',
   'org/openbw/androidtest/ProductionProgress152.java':helper_source,'org/openbw/androidtest/ProductionProgress153Harness.java':(ROOT/'tests/ProductionProgress153Harness.java.in').read_text()})
  for name,body in sources.items():f=src/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body)
  subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-d',str(classes),*map(str,src.rglob('*.java'))],check=True)
  cmd=[str(a.java_home/'bin/java'),'-Djava.awt.headless=true','-cp',str(classes),'org.openbw.androidtest.ProductionProgress153Harness',str(label=='before').lower(),str(directory)]
  if a.original_pcx:cmd.append(str(a.original_pcx.resolve()))
  r=subprocess.run(cmd,capture_output=True,text=True);(directory/'run.log').write_text(r.stdout+r.stderr);print(label,r.stdout+r.stderr);r.check_returncode()
  results[label]=json.loads(next(line[7:]for line in r.stdout.splitlines()if line.startswith('RESULT ')))
 assert results['fixed']['passed'],results
 if 'before'in results:assert results['before']['violations']>0,'Baseline did not reproduce the damaged frame'
 assert binding=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Source changed during run'
 report={'passed':True,'testedBuild':153,'results':results,'sourceSha256':binding,'physicalAndroidTested':False,
  'scope':'Production drawProduction, progress helper, RemasteredArt draw methods and PCX decoder with AWT raster Canvas. Synthetic borderless opaque/padded fill and unequal Classic/HD/Cartooned texture dimensions across all 3 races, training/research/upgrade/build/morph/merge, 0/1/50/99/100% clamps and 1x/1.5x/2x scale. Original Blizzard demo Terran PCXs test unchanged rim, full 5-row green well, stripe widths, fill endpoint and percentage. Padded and green-frame synthetic fixtures exercise detection; HD replacement rows remain authored. No device/GPU or full imported HD artwork claim.',
  'renders':[{'name':str(f.relative_to(out)),'sha256':sha(f)}for f in out.rglob('*.png')]}
 if a.original_pcx:report['originalPcxSha256']={n:sha(a.original_pcx/n)for n in ['tpbrempt.pcx','tpbrfull.pcx']}
 (ROOT/'validation/production-progress153.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
