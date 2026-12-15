package org.openbw.androidtest;
import android.graphics.Bitmap;
import java.io.File;

public final class GlyphCache198Test {
  public static void main(String[] args) {
    RemasteredArt.root = new File(args[0]);
    RemasteredFont font = RemasteredFont.load(false,16,1);
    if (font == null) throw new AssertionError("Missing fixture typeface");
    String text = "OPTIONS";
    int[] normal = {0xffdaa583}, hover = {0xffa2735a};
    Bitmap[][] logical = new Bitmap[2][text.length()], high = new Bitmap[2][text.length()];
    for (int frame=0;frame<120;frame++) for(int state=0;state<2;state++) for(int i=0;i<text.length();i++) {
      Bitmap glyph = font.glyph(text.charAt(i), state==0?normal:hover);
      Bitmap pixels = RemasteredArt.replacements.get(glyph);
      if (frame==0) { logical[state][i]=glyph; high[state][i]=pixels; }
      if (glyph==null || pixels==null || glyph!=logical[state][i] || pixels!=high[state][i])
        throw new AssertionError("Warm glyph generated a new bitmap");
      if (state==1 && high[0][i]==pixels) throw new AssertionError("Hover tint reused normal pixels");
    }
    RemasteredFont.clearMemory();
    if (font.glyph('O', normal)==logical[0][0]) throw new AssertionError("Glyph survived explicit trim");
    System.out.println("PASS 1,680 menu glyph draws, stable logical and high-resolution bitmap identities, color keys and trim");
  }
}
