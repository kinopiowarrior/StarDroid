package org.openbw.androidtest;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;

/** Draws the IME's editable text literally, including the caret and composing clauses. */
final class EditorField198 {
  private final Paint ink = new Paint();
  void draw(Canvas canvas, NativeArt.Font font, EditorState198 field,
      float left, float top, int width, int height, int color) {
    int cursorPixels = 0;
    for (int p=0; p<field.caret;) {
      int cp = field.value.codePointAt(p);
      cursorPixels += font.advance(cp); p += Character.charCount(cp);
    }
    float x = left - Math.max(0, cursorPixels - width + 2);
    float y = top + Math.max(0, (height - font.height) / 2f);
    canvas.save();
    canvas.clipRect(left, top, left + width, top + height);
    int low = Math.min(field.anchor, field.caret), high = Math.max(field.anchor, field.caret);
    for (int p=0; p<field.value.length();) {
      int cp = field.value.codePointAt(p);
      int advance = font.advance(cp);
      if (x+advance >= left && x < left+width) {
        if (p >= low && p < high) {
          ink.setColor(0xff315678); canvas.drawRect(x,y,x+advance,y+font.height,ink);
        }
        Bitmap glyph = font.glyph(cp,color);
        if (glyph != null) RemasteredArt.draw(canvas,glyph,x,y,NativeArt.PIXELS);
        if (p >= field.compositionStart && p < field.compositionEnd) {
          boolean target = p >= field.clauseStart && p < field.clauseEnd;
          ink.setColor(target ? 0xffffd46b : 0xff9ac8db);
          canvas.drawRect(x,y+font.height-(target?2:1),x+advance,y+font.height,ink);
        }
      }
      x += advance; p += Character.charCount(cp);
    }
    float caretX=left+Math.min(cursorPixels, width-2);
    ink.setColor(0xfff4e4ab);
    canvas.drawRect(caretX,y,caretX+1,y+font.height,ink);
    canvas.restore();
  }
}
