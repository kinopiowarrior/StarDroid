#!/usr/bin/env python3
"""Check production diplomacy GRP frames, mode replacement routing and hit/render bounds.
Optional original demo files stay private. HD/Carbot fixtures check routing, not retail artwork.
"""
from pathlib import Path
import argparse, hashlib, json, subprocess
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True)
 p.add_argument('--original-assets',type=Path);p.add_argument('--output',type=Path,default=ROOT/'build-native/diplomacy153/check')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);source=out/'src';classes=out/'classes';classes.mkdir(exist_ok=True)
 hud=(SRC/'NativeHud.java').read_text();art=(SRC/'NativeArt.java').read_text();remastered=(SRC/'RemasteredArt.java').read_text()
 assert 'loadDiplomacyButtons153();'in hud and 'drawDiplomacyButton153(c);'in hud
 methods='\n'.join(method(hud,n).replace('private void','void')for n in ['loadDiplomacyButtons153','drawDiplomacyButton153','image'])
 methods+=method(hud.replace('  static Hit diplomacyHit151(', '  public static Hit diplomacyHit151('),'diplomacyHit151')
 art_methods='\n'.join(method(art.replace('  static Bitmap grp(', '  public static Bitmap grp('),n)for n in ['grp'])
 graphics={
 'Bitmap.java':'''package android.graphics;import java.awt.image.*;public class Bitmap{public BufferedImage image;public enum Config{ARGB_8888}public Bitmap(int w,int h){image=new BufferedImage(w,h,BufferedImage.TYPE_INT_ARGB);}public static Bitmap createBitmap(int w,int h,Config c){return new Bitmap(w,h);}public static Bitmap createBitmap(int[] p,int w,int h,Config c){Bitmap b=new Bitmap(w,h);b.image.setRGB(0,0,w,h,p,0,w);return b;}public int getWidth(){return image.getWidth();}public int getHeight(){return image.getHeight();}public int getPixel(int x,int y){return image.getRGB(x,y);}public void getPixels(int[] p,int at,int stride,int x,int y,int w,int h){image.getRGB(x,y,w,h,p,at,stride);}}''',
 'RectF.java':'''package android.graphics;public class RectF{public float left,top,right,bottom;public RectF(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}public float width(){return right-left;}public float height(){return bottom-top;}public boolean contains(float x,float y){return x>=left&&x<right&&y>=top&&y<bottom;}}''',
 'Rect.java':'''package android.graphics;public class Rect{public int left,top,right,bottom;public Rect(int l,int t,int r,int b){left=l;top=t;right=r;bottom=b;}}''',
 'Paint.java':'''package android.graphics;public class Paint{}''',
 'Canvas.java':'''package android.graphics;import java.awt.*;import java.awt.geom.*;public class Canvas{Graphics2D g;public Canvas(Bitmap b){g=b.image.createGraphics();g.setRenderingHint(RenderingHints.KEY_INTERPOLATION,RenderingHints.VALUE_INTERPOLATION_NEAREST_NEIGHBOR);}public void scale(float x,float y){g.scale(x,y);}public void drawBitmap(Bitmap b,float x,float y,Paint p){g.drawImage(b.image,AffineTransform.getTranslateInstance(x,y),null);}public void drawBitmap(Bitmap b,Rect src,RectF dst,Paint p){java.awt.image.BufferedImage image=b.image;if(src!=null)image=image.getSubimage(src.left,src.top,src.right-src.left,src.bottom-src.top);AffineTransform t=AffineTransform.getTranslateInstance(dst.left,dst.top);t.scale(dst.width()/image.getWidth(),dst.height()/image.getHeight());g.drawImage(image,t,null);}}'''}
 files={'android/graphics/'+n:b for n,b in graphics.items()}
 files['org/openbw/androidtest/NativeArt.java']='''package org.openbw.androidtest;import android.graphics.*;class NativeArt{static final Paint PIXELS=new Paint();static int u16(byte[] b,int at){return (b[at]&255)|((b[at+1]&255)<<8);}static int u32(byte[] b,int at){return u16(b,at)|(u16(b,at+2)<<16);}'''+art_methods+'}'
 files['org/openbw/androidtest/NativeHud.java']='''package org.openbw.androidtest;import android.graphics.*;import java.util.*;class NativeHud{int race;byte[] dialogGrp;int[] palette;final Bitmap[] diplomacyButtons153=new Bitmap[3];final Paint consolePaint137=new Paint();boolean diplomacyVisible151;RectF pressedCommand;static class Hit{RectF rect;boolean diplomacy151;String help;}final List<Hit> hits=new ArrayList<>();'''+methods+'}\nclass PortText{static String text(String s){return s;}}'
 files['org/openbw/androidtest/RemasteredArt.java']='''package org.openbw.androidtest;import android.graphics.*;import java.util.*;class RemasteredArt{static Map<Bitmap,Bitmap> replacements=new IdentityHashMap<>();static Map<String,Bitmap> textures=new HashMap<>();static List<String> requested=new ArrayList<>();static Bitmap replacement(Bitmap b){return replacements.get(b);}static Bitmap group(String p,int f){requested.add(p+":"+f);return textures.get(p+":"+f);}static Bitmap groupBitmap(byte[] b,int i,Bitmap bitmap){return bitmap;}static void register(Bitmap b,Bitmap hd){replacements.put(b,hd);}'''+method(remastered.replace('  static Bitmap decorateGroup(', '  public static Bitmap decorateGroup('),'decorateGroup')+method(remastered.replace('  static void draw(', '  public static void draw('),'draw')+'}'
 files['org/openbw/androidtest/DiplomacyIcon153Harness.java']=(ROOT/'tests/DiplomacyIcon153Harness.java.in').read_text()
 for name,body in files.items():f=source/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-d',str(classes),*map(str,source.rglob('*.java'))],check=True)
 command=[str(a.java_home/'bin/java'),'-Djava.awt.headless=true','-cp',str(classes),'org.openbw.androidtest.DiplomacyIcon153Harness',str(out)]
 if a.original_assets:command.append(str(a.original_assets.resolve()))
 run=subprocess.run(command,text=True,capture_output=True);(out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode()
 result=json.loads(next(s[7:]for s in run.stdout.splitlines()if s.startswith('RESULT ')))
 report={'passed':True,'testedBuild':153,'results':result,'physicalAndroidTested':False,'scope':'Production diplomacy loader/draw/hit methods, GRP decoder and RemasteredArt decorate/draw on AWT raster Canvas; all races and graphics modes, normal/pressed/hidden and missing HD fallback. Classic original demo artwork checked when provided. Synthetic replacement textures verify HD/Carbot routing only.',
 'sourceSha256':{str(f.relative_to(ROOT)):sha(f)for f in [SRC/'NativeHud.java',SRC/'NativeArt.java',SRC/'RemasteredArt.java',Path(__file__),ROOT/'tests/DiplomacyIcon153Harness.java.in']}}
 if a.original_assets:report['privateOriginalSha256']={n:sha(a.original_assets/n)for n in ['terran.grp','tconsole.pcx']}
 (ROOT/'validation/diplomacy-icon153.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
