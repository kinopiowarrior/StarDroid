#!/usr/bin/env python3
"""Exercise imported presentation typefaces through the production glyph adapter."""
from pathlib import Path
import argparse, hashlib, json, os, subprocess

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'app/src/main/java/org/openbw/androidtest/RemasteredFont.java'

STUBS = {
'android/graphics/Typeface.java': '''package android.graphics;
public class Typeface {public final java.awt.Font font;Typeface(java.awt.Font f){font=f;}
public static Typeface createFromFile(java.io.File f){try{return new Typeface(java.awt.Font.createFont(java.awt.Font.TRUETYPE_FONT,f));}catch(Exception e){throw new IllegalArgumentException(e);}}}''',
'android/graphics/Rect.java': '''package android.graphics;public class Rect {public int left,top,right,bottom;public int height(){return bottom-top;}}''',
'android/graphics/Color.java': '''package android.graphics;public class Color {public static final int WHITE=-1;public static int red(int c){return c>>>16&255;}public static int green(int c){return c>>>8&255;}public static int blue(int c){return c&255;}}''',
'android/graphics/Paint.java': '''package android.graphics;public class Paint {
 public static final int ANTI_ALIAS_FLAG=1;Typeface face;float size;int color;
 static final java.awt.font.FontRenderContext FRC=new java.awt.font.FontRenderContext(null,true,true);
 public Paint(int flags){}public void setTypeface(Typeface f){face=f;}public void setColor(int c){color=c;}
 public void setTextSize(float s){size=s;}public float getTextSize(){return size;}java.awt.Font font(){return face.font.deriveFont(size);}
 public boolean hasGlyph(String s){return face.font.canDisplayUpTo(s)<0;}
 public float measureText(String s){return (float)font().getStringBounds(s,FRC).getWidth();}
 public void getTextBounds(String s,int a,int b,Rect r){java.awt.Rectangle x=font().createGlyphVector(FRC,s.substring(a,b)).getPixelBounds(FRC,0,0);r.left=x.x;r.top=x.y;r.right=x.x+x.width;r.bottom=x.y+x.height;}}
''',
'android/graphics/Bitmap.java': '''package android.graphics;public class Bitmap {
 public enum Config {ARGB_8888}public final java.awt.image.BufferedImage image;
 Bitmap(int w,int h){image=new java.awt.image.BufferedImage(w,h,java.awt.image.BufferedImage.TYPE_INT_ARGB);}
 public static Bitmap createBitmap(int w,int h,Config c){return new Bitmap(w,h);}
 public static Bitmap createBitmap(int[] p,int w,int h,Config c){Bitmap b=new Bitmap(w,h);b.image.setRGB(0,0,w,h,p,0,w);return b;}
 public int getWidth(){return image.getWidth();}public int getHeight(){return image.getHeight();}
 public void getPixels(int[] p,int off,int stride,int x,int y,int w,int h){image.getRGB(x,y,w,h,p,off,stride);}public void recycle(){}}
''',
'android/graphics/Canvas.java': '''package android.graphics;public class Canvas {
 final Bitmap b;public Canvas(Bitmap b){this.b=b;}public void drawText(String s,float x,float y,Paint p){java.awt.Graphics2D g=b.image.createGraphics();g.setRenderingHint(java.awt.RenderingHints.KEY_TEXT_ANTIALIASING,java.awt.RenderingHints.VALUE_TEXT_ANTIALIAS_ON);g.setRenderingHint(java.awt.RenderingHints.KEY_FRACTIONALMETRICS,java.awt.RenderingHints.VALUE_FRACTIONALMETRICS_ON);g.setFont(p.font());g.setColor(new java.awt.Color(p.color,true));g.drawString(s,x,y);g.dispose();}}
''',
'org/openbw/androidtest/RemasteredArt.java': '''package org.openbw.androidtest;import java.io.*;import java.util.*;import android.graphics.*;
class RemasteredArt {static File root;static Map<Bitmap,Bitmap> replacements=new WeakHashMap<>();
static boolean enabled(){return root!=null;}static File directory(){return root;}static File file(String p){if(root==null)return null;File f=new File(root,p);return f.isFile()?f:null;}
static void register(Bitmap l,Bitmap h){replacements.put(l,h);}}
''',
'org/openbw/androidtest/FontHarness.java': '''package org.openbw.androidtest;
import android.graphics.*;import java.io.*;import java.lang.reflect.*;import javax.imageio.ImageIO;
public class FontHarness {
 static int assertions=0,glyphs=0;static void check(boolean v,String reason){assertions++;if(!v)throw new AssertionError(reason);}
 static void line(java.awt.Graphics2D g,RemasteredFont f,String s,int y,int color){int x=30;for(int i=0;i<s.length();){int cp=s.codePointAt(i);i+=Character.charCount(cp);Bitmap l=f.glyph(cp,new int[]{color});if(l!=null){Bitmap p=RemasteredArt.replacements.get(l);g.drawImage(p.image,x,y,null);}x+=Math.max(0,f.advance(cp))*3;}}
 public static void main(String[] args)throws Exception {
  File source=new File(args[0]);RemasteredArt.root=source;
  check(RemasteredFont.load(false,3,1)==null,"bounds");check(RemasteredFont.load(false,65,1)==null,"bounds");
  RemasteredFont regular=RemasteredFont.load(false,16,1),extended=RemasteredFont.load(true,16,1);
  check(regular!=null&&extended!=null,"imported retail typefaces");
  check(extended.advance('W')>regular.advance('W'),"extended face uses its own metrics");
  for(boolean wide:new boolean[]{false,true})for(int size:new int[]{8,10,14,16,24,32,64}){
   RemasteredFont f=RemasteredFont.load(wide,size,1);check(f!=null,"size");
   for(String text:new String[]{"AaWgjQ09!?éñßÖČł","Терранская кампания","프로토스 캠페인","星际争霸","テラン"})for(int i=0;i<text.length();){
    int cp=text.codePointAt(i);i+=Character.charCount(cp);if(cp==32)continue;
    int width=f.advance(cp);Bitmap b=f.glyph(cp,new int[]{0xffa2b1f5});
    check(width>0&&b!=null,"localized glyph "+Integer.toHexString(cp));Bitmap hd=RemasteredArt.replacements.get(b);
    check(hd!=null&&hd.getWidth()==b.getWidth()*3&&hd.getHeight()==size*3,"threefold raster");
    int visible=0,partial=0,black=0;for(int y=0;y<hd.getHeight();y++)for(int x=0;x<hd.getWidth();x++){int p=hd.image.getRGB(x,y);if((p>>>24)>0)visible++;if((p>>>24)>0&&(p>>>24)<255)partial++;if((p>>>24)>0&&(p&0xffffff)==0)black++;}
    check(visible>0&&partial>0&&black>0,"antialias and black shadow");glyphs++;
   }
   check(f.advance(9)==f.advance(32)*4,"tab metric");check(f.advance(1)==0,"color control metric");
  }
  check(regular.glyph(0x10ffff,new int[]{-1})==null&&regular.advance(0x10ffff)==-1,"unsupported uses original fallback");
  check(regular.glyph(0xd800,new int[]{-1})==null,"surrogate rejected");
  Bitmap letter=regular.glyph('W',new int[]{-1});RemasteredArt.replacements.clear();
  check(regular.glyph('W',new int[]{-1})==letter&&RemasteredArt.replacements.containsKey(letter),"cached glyph re-registers after mode switch");
  RemasteredArt.root=null;check(!regular.enabled()&&regular.advance('W')==-1&&regular.glyph('W',new int[]{-1})==null,"classic fallback");check(RemasteredFont.load(false,16,1)==null,"classic cannot load font");
  RemasteredArt.root=source;check(regular.enabled(),"HD restored");
  for(int i=32;i<4000;i++)regular.glyph(i,new int[]{0xffa2b1f5});
  for(String n:new String[]{"maskBytes","glyphBytes"}){Field f=RemasteredFont.class.getDeclaredField(n);f.setAccessible(true);check(f.getLong(regular)<=2L*1024*1024,"bounded "+n);}
  // Purge every live presentation font, including owners retained by a screen.
  RemasteredFont.clearMemory();
  for(RemasteredFont f:new RemasteredFont[]{regular,extended})for(String n:new String[]{"maskBytes","glyphBytes"}){
    Field member=RemasteredFont.class.getDeclaredField(n);member.setAccessible(true);check(member.getLong(f)==0,"purged "+n);
  }
  Field faces=RemasteredFont.class.getDeclaredField("FACES");faces.setAccessible(true);check(((java.util.Map)faces.get(null)).isEmpty(),"Typeface cache purged");
  for(String n:new String[]{"primary","global"}){Field member=RemasteredFont.class.getDeclaredField(n);member.setAccessible(true);check(member.get(regular)==null,"purged Typeface paint "+n);}
  RemasteredArt.root=null;check(regular.glyph('W',new int[]{-1})==null&&regular.advance('W')==-1,"Classic cannot repopulate purged HD font");
  check(((java.util.Map)faces.get(null)).isEmpty(),"Classic repopulated Typeface cache");
  RemasteredArt.root=source;check(regular.glyph('W',new int[]{-1})!=null&&regular.advance('W')>0,"Purged HD font reloaded");
  check(!((java.util.Map)faces.get(null)).isEmpty(),"HD reload did not restore Typeface");
  java.awt.image.BufferedImage result=new java.awt.image.BufferedImage(1500,520,java.awt.image.BufferedImage.TYPE_INT_RGB);
  java.awt.Graphics2D g=result.createGraphics();g.setColor(new java.awt.Color(0x10141b));g.fillRect(0,0,1500,520);
  line(g,extended,"TERRAN CAMPAIGN: REBEL YELL",30,0xffa2b1f5);
  line(g,regular,"Office of the Colonial Magistrate",110,0xffa2b1f5);
  line(g,extended,"Start Mission     Replay     Cancel",190,0xff4cc428);
  line(g,regular,"Терранская кампания · 星际争霸 · 프로토스",270,0xffa2b1f5);
  line(g,regular,"テラン · éñßÖČł · 0123456789",350,0xffb4fc74);g.dispose();
  ImageIO.write(result,"png",new File(args[1]));
  System.out.println("{\\"passed\\":true,\\"assertions\\":"+assertions+",\\"glyphs\\":"+glyphs+"}");
 }
}
'''
}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--assets',type=Path,required=True)
    p.add_argument('--java-home',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--report',type=Path,default=ROOT/'validation/remastered-fonts127.json')
    a=p.parse_args();out=a.output.resolve()
    if out.is_relative_to(ROOT):raise SystemExit('Keep imported fonts and private captures outside source')
    out.mkdir(parents=True,exist_ok=True)
    generation=out/'generation';(generation/'font').mkdir(parents=True,exist_ok=True)
    inputs={}
    for name in ['EUROSTILE-REG.TTF','EUROSTILEEXT-REG.TTF','bl.ttf']:
        src=(a.assets/'font'/name).resolve();dest=generation/'font'/name.lower()
        if not dest.exists():dest.symlink_to(src)
        inputs['font/'+name.lower()]=hashlib.sha256(src.read_bytes()).hexdigest()
    files=[]
    for name,body in STUBS.items():
        f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body);files.append(str(f))
    source_hash=hashlib.sha256(SOURCE.read_bytes()).hexdigest()
    subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-d',str(out/'classes'),*files,str(SOURCE)],check=True)
    r=subprocess.run([str(a.java_home/'bin/java'),'-Xmx384m','-Djava.awt.headless=true','-cp',str(out/'classes'),'org.openbw.androidtest.FontHarness',str(generation),str(out/'remastered-fonts.png')],capture_output=True,text=True,check=True)
    result=json.loads(r.stdout);print(json.dumps(result))
    report={'passed':result['passed'],'result':result,'sourceSha256':{str(SOURCE.relative_to(ROOT)):source_hash,str(Path(__file__).relative_to(ROOT)):hashlib.sha256(Path(__file__).read_bytes()).hexdigest()},'inputSha256':inputs,'physicalAndroidTested':False,'limits':['The production glyph adapter ran on an AWT Canvas and imported font files. Device font rasterization can differ slightly; Android may use system fallback glyphs where the imported face lacks coverage.','Font family roles match the installed retail web UI styles; native executable-side assignments were not available.']}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')

if __name__=='__main__':main()
