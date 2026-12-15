package org.openbw.androidtest;

import android.graphics.*;

/** Logical replay-browser roles stay independent of imported raster resolution. */
final class ReplayMenuLayout160 {
  private ReplayMenuLayout160() {}

  static RectF panel(NativeArt.Widget widget) {
    if (widget.type != 5) return null;
    String path = NativeArt.normal(widget.text);
    if (path.endsWith("/pinfo.pcx")) return detailsPanel();
    if (path.endsWith("/plist.pcx")) return new RectF(0, 0, 364, 356);
    if (path.endsWith("/pcancel.pcx")) return new RectF(472, 356, 640, 447);
    if (path.endsWith("/pok.pcx")) return new RectF(436, 336, 640, 407);
    return null;
  }

  static RectF detailsPanel() { return new RectF(388, 55, 628, 356); }

  /** The fallback panel is part of the same moving assembly as an imported RECT. */
  static float detailsShift164(NativeGlue glue) {
    NativeArt.Widget panel = new NativeArt.Widget();
    panel.x = 388; panel.y = 55; panel.w = 240; panel.h = 301; panel.type = 5;
    return glue.shift(panel);
  }

  /** Keep the complete preview assembly above OK, including taller retail HD art. */
  static void drawDetailsPanel163(Canvas canvas, Bitmap classic, RectF bounds, boolean anchorRight) {
    Bitmap hd = RemasteredArt.enabled() ? RemasteredArt.replacement(classic) : null;
    if (hd != null) {
      float width = hd.getWidth() / 2f, height = hd.getHeight() / 2f;
      // HD load/create variants have different authored heights. The generic
      // panel renderer used only the top anchor, so a 333px panel ended at388
      // over the OK control at383. Preserve its full art and width, but attach
      // its bottom to the original preview's356px boundary instead.
      float top = Math.min(bounds.top, bounds.bottom - height);
      if (top >= 0 && height > 0) {
        float left = anchorRight ? bounds.right - width : bounds.left;
        canvas.drawBitmap(hd, null, new RectF(left, top, left + width, top + height), NativeArt.PIXELS);
        return;
      }
      // An unexpectedly tall replacement cannot fit this screen. Keep the
      // known Classic assembly rather than clip its frame or cover controls.
    }
    canvas.drawBitmap(classic, null, bounds, NativeArt.PIXELS);
  }

  /** The original Delete assembly also frames the added file actions. */
  static boolean drawAction161(Canvas canvas,NativeGlue glue,float x,float y,int width,int height) {
    for(NativeArt.Widget widget:glue.layout.widgets) {
      if(widget.type!=5||!NativeArt.normal(widget.text).endsWith("/plist.pcx"))continue;
      NativeArt.PCX panel=glue.panels.get(widget.id);if(panel==null)return false;
      Bitmap bitmap=RemasteredArt.enabled()?RemasteredArt.replacement(panel.image):null;
      Rect source;
      if(bitmap!=null) {
        // The HD list panel is right anchored. Extra pixels are scenery on
        // its left, not a scale factor for the original button's coordinates.
        int left=bitmap.getWidth()-728;
        source=new Rect(left+86,656,left+424,712);
      } else {
        bitmap=panel.image;
        source=new Rect(Math.round(43*bitmap.getWidth()/364f),Math.round(328*bitmap.getHeight()/356f),
            Math.round(212*bitmap.getWidth()/364f),bitmap.getHeight());
      }
      if(source.left<0||source.top<0||source.right>bitmap.getWidth()||source.bottom>bitmap.getHeight())return false;
      canvas.drawBitmap(bitmap,source,new RectF(x-1,y-4,x+width+4,y+height+2),NativeArt.PIXELS);
      return true;
    }
    return false;
  }

  static boolean hasDetailsPanel(NativeGlue glue) {
    for (NativeArt.Widget w : glue.layout.widgets)
      if (w.type == 5 && NativeArt.normal(w.text).endsWith("/pinfo.pcx")
          && glue.panels.containsKey(w.id)) return true;
    return false;
  }

  static NativeArt.Widget list(NativeArt.Dialog layout) {
    NativeArt.Widget original = layout.get(6);
    if (original != null && original.type == 12) return original;
    for (NativeArt.Widget w : layout.widgets) if (w.type == 12) return w;
    return null;
  }

  static int actionId(NativeArt.Dialog layout, boolean accept) {
    int flag = accept ? 0x80000 : 64;
    for (NativeArt.Widget w : layout.widgets)
      if ((w.type == 14 || w.type == 1 || w.type == 2) && (w.flags & flag) != 0) return w.id;
    return accept ? 4 : 5;
  }

  static void normalize(NativeArt.Dialog layout) {
    NativeArt.Widget list = list(layout);
    int accept = actionId(layout, true), cancel = actionId(layout, false);
    for (NativeArt.Widget w : layout.widgets) {
      RectF r = panel(w);
      if (w == list) r = new RectF(64, 92, 350, 310);
      else if (w.id == accept && (w.type == 14 || w.type == 1 || w.type == 2)) r = new RectF(441, 383, 593, 405);
      else if (w.id == cancel && (w.type == 14 || w.type == 1 || w.type == 2)) r = new RectF(477, 419, 609, 441);
      if (r == null || w.x == r.left && w.y == r.top && w.w == r.width() && w.h == r.height()) continue;
      w.x = (int)r.left; w.y = (int)r.top; w.w = (int)r.width(); w.h = (int)r.height();
      w.rx = w.ry = w.tx = w.ty = 0;
      w.rx2 = w.w - 1; w.ry2 = w.h - 1;
      w.rw = w.w - 1; w.rh = w.h - 1;
    }
  }
}
