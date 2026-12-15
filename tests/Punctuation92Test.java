package org.openbw.androidtest;

import android.graphics.*;
import java.nio.file.*;
import java.util.*;
import javax.imageio.ImageIO;

/** Original bitmap fonts plus the existing Unicode fallback for reserved Western slots. */
final class Punctuation92Test {
  static int checks;
  static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  static boolean equal(Bitmap a,Bitmap b){if(a.getWidth()!=b.getWidth()||a.getHeight()!=b.getHeight())return false;for(int y=0;y<a.getHeight();y++)for(int x=0;x<a.getWidth();x++)if(a.getPixel(x,y)!=b.getPixel(x,y))return false;return true;}
  static int pixels(Bitmap b){int count=0;for(int y=0;y<b.getHeight();y++)for(int x=0;x<b.getWidth();x++)if((b.getPixel(x,y)>>>24)>0)count++;return count;}
  public static void main(String[] args)throws Exception {
    NativeBridge.root=Paths.get(args[0]);Path out=Paths.get(args[1]);GameLanguage.russianData=false;
    String symbols="\u2022\u2026\u2013\u2014\u20ac\u2122";
    for(int i=0;i<symbols.length();i++)check(GameLanguage.glyphCode(symbols.charAt(i))==-1,"Western punctuation selects a reserved stock FONT slot: "+Integer.toHexString(symbols.charAt(i)));
    check(GameLanguage.glyphCode('e')=='e'&&GameLanguage.glyphCode('E')=='E',"ASCII glyph codes changed");
    check(GameLanguage.glyphCode('\u00c9')==201&&GameLanguage.glyphCode('\u00e9')==233&&GameLanguage.glyphCode('\u00df')==223,"Latin-1 accented glyph codes changed");
    GameLanguage.russianData=true;check(GameLanguage.glyphCode('\u042f')==223&&GameLanguage.glyphCode('\u044f')==255&&GameLanguage.glyphCode('\u0416')==198,"Cyrillic glyph mapping changed");
    check(GameLanguage.glyphCode('\u2022')==149&&GameLanguage.glyphCode('\u2026')==133,"Russian punctuation mapping changed");GameLanguage.russianData=false;
    NativeGlue glue=new NativeGlue(new NativeArt(),"glucustm","palnl",false);
    Bitmap sample=Bitmap.createBitmap(640,250,Bitmap.Config.ARGB_8888);Canvas canvas=new Canvas(sample);Paint black=new Paint();black.setColor(0xff05080c);canvas.drawRect(0,0,640,250,black);
    int row=0;
    for(NativeArt.Font font:new NativeArt.Font[]{glue.tiny,glue.small,glue.dialogue,glue.large}) {
      check(!font.fallback,"Original FONT missing in punctuation regression");
      for(int i=0;i<symbols.length();i++) {
        int code=symbols.charAt(i);Bitmap glyph=font.glyph(code,2);
        check(glyph!=null&&pixels(glyph)>0,"Punctuation is blank");
        check(glyph.getHeight()==font.height&&glyph.getWidth()>0&&glyph.getWidth()<font.height*3,"Punctuation exceeds its text line");
        check(!equal(glyph,font.glyph('e',2)),"Punctuation aliases letter e");
        check(font.glyph(code,2)==glyph,"Punctuation glyph cache is unstable");
        check(!equal(glyph,font.glyph(code,4)),"Punctuation color ramp did not change");
        check(font.advance(code)==glyph.getWidth()-1+font.spacing,"Fallback punctuation advance disagrees with bitmap width");
      }
      String text="• … – — € ™  |  Plain e  É é ß";int measured=0;for(int i=0;i<text.length();i++)measured+=font.advance(text.charAt(i));
      check(font.measure(text)==measured,"Mixed native/fallback text width is inconsistent");
      for(String line:font.lines(text+"  "+text+"  "+text,155))check(font.measure(line)<=155,"Mixed punctuation wraps beyond its column");
      font.draw(canvas,"Original font "+font.height+"px: "+text,20,20+row*55,600,0,2,0);row++;
    }
    ImageIO.write(sample.image,"png",out.resolve("punctuation92-original-fonts.png").toFile());glue.close();
    System.out.println("PASS "+checks+" punctuation checks: actual original fonts, nonblank distinct Unicode bullet/ellipsis/dashes/euro/trademark, stable colored glyph cache, measurement/wrapping, ASCII/Latin-1 and Russian mappings preserved. Android system-font rasterization may differ from the desktop adapter.");
  }
}
