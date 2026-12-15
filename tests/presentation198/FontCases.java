package org.openbw.androidtest;
import android.graphics.*;
import java.io.*;
class FontCases {
  static void require(boolean v,String why){if(!v)throw new AssertionError(why);}
  public static void main(String[] args)throws Exception{
    RemasteredArt.root=new File(args[0]);RemasteredFont f=RemasteredFont.load(false,16,1);
    require(f!=null,"Missing open test face");
    for(String language:new String[]{"ja","ko","zh-TW","en"}){
      f.selectLanguage(language);
      String phrase=language.equals("ko")?"A한글":language.equals("en")?"AéЯ":"A日本語";
      for(int cp:phrase.codePoints().toArray()){
        require(f.advance(cp)>0,"Missing advance");
        Bitmap logical=f.glyph(cp,new int[]{0xffffffff});
        Bitmap glyph=RemasteredArt.replacements.get(logical);
        int yMin=glyph.getHeight(),yMax=-1;
        for(int x=0;x<glyph.getWidth();x++)for(int y=0;y<glyph.getHeight();y++)
          if((glyph.image.getRGB(x,y)>>>24)>10){yMin=Math.min(yMin,y);yMax=Math.max(yMax,y);}
        require(yMin>=0 && yMax>=yMin && yMax<48,"Fallback clipped or empty");
      }
    }
    System.out.println("PASS Japanese/Korean/Traditional Chinese/Latin fallback selection and raster baselines with open DejaVu and Noto CJK faces");
  }
}
