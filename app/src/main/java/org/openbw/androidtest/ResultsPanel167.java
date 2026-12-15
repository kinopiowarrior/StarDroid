package org.openbw.androidtest;

import android.graphics.Bitmap;
import android.graphics.Rect;
import java.util.Arrays;
import java.util.Collections;
import java.util.Map;
import java.util.WeakHashMap;

/** Results-only glass treatment. Border shadows are artwork, not panel glass. */
final class ResultsPanel167 {
  private static final int GLASS_ALPHA = 80;
  // Imported UI textures are normally 640x480 or 1706x960. Unknown oversized
  // artwork keeps its authored alpha rather than allocating a large work queue.
  private static final int MAX_RECOVERY_PIXELS = 4 * 1024 * 1024;
  private static final Map<Bitmap, Glass> GLASS =
      Collections.synchronizedMap(new WeakHashMap<Bitmap, Glass>());
  private static final class Glass {
    final boolean[] pixels;
    final int color;
    Glass(boolean[] pixels, int color) { this.pixels = pixels; this.color = color; }
  }

  private ResultsPanel167() {}

  static Bitmap classic(NativeArt.PCX panel, int glass, int[] expectedPalette,
      boolean fillPanel) {
    if (!fillPanel) return panel.image;
    if (glass > 0 && glass < 256 && expectedPalette != null
        && Arrays.equals(panel.palette, expectedPalette) && dark(panel.palette[glass])) {
      int width = panel.width, height = panel.height;
      int[] pixels = new int[width * height];
      boolean[] mask = new boolean[pixels.length];
      panel.image.getPixels(pixels, 0, width, 0, 0, width, height);
      boolean changed = false, found = false;
      for (int y = 0; y < height; y++) for (int x = 0; x < width; x++) {
        int at = y * width + x;
        if ((panel.pixels[y * panel.stride + x] & 255) == glass) {
          mask[at] = true;
          found = true;
          if ((pixels[at] >>> 24) > GLASS_ALPHA) {
            pixels[at] = (pixels[at] & 0xffffff) | (GLASS_ALPHA << 24);
            changed = true;
          }
        }
      }
      Bitmap result = changed ? Bitmap.createBitmap(pixels, width, height, Bitmap.Config.ARGB_8888)
          : panel.image;
      if (found) GLASS.put(result, new Glass(mask, (panel.palette[glass] & 0xffffff) | (GLASS_ALPHA << 24)));
      return result;
    }
    // Some old imports used another scene's palette. Numeric palette indices
    // are then unrelated to this scene's semantic glass index. Recover only
    // broad, uniform panel interiors; never reinterpret a metal palette entry.
    return modern(panel.image, true);
  }

  static Bitmap modern(Bitmap source, boolean fillPanel) {
    if (!fillPanel) return source;
    int width = source.getWidth(), height = source.getHeight();
    long area = (long) width * height;
    if (area == 0 || area > MAX_RECOVERY_PIXELS) return source;
    int[] pixels = new int[(int) area];
    source.getPixels(pixels, 0, width, 0, 0, width, height);
    boolean[] seen = new boolean[pixels.length];
    boolean[] mask = new boolean[pixels.length];
    int[] queue = new int[pixels.length];
    int minimumArea = Math.max(64, pixels.length / 512);
    int minimumWidth = Math.max(8, (width + 39) / 40);
    int minimumHeight = Math.max(8, (height + 59) / 60);
    boolean changed = false;
    int largestGlassArea = 0, glassColor = 0;
    for (int start = 0; start < pixels.length; start++) {
      if (seen[start]) continue;
      seen[start] = true;
      int color = pixels[start];
      if ((color >>> 24) == 0 || !dark(color)) continue;
      int read = 0, count = 1, left = start % width, right = left,
          top = start / width, bottom = top;
      queue[0] = start;
      while (read < count) {
        int at = queue[read++], x = at % width, y = at / width;
        left = Math.min(left, x); right = Math.max(right, x);
        top = Math.min(top, y); bottom = Math.max(bottom, y);
        if (x > 0 && !seen[at - 1] && pixels[at - 1] == color) {
          seen[at - 1] = true; queue[count++] = at - 1;
        }
        if (x + 1 < width && !seen[at + 1] && pixels[at + 1] == color) {
          seen[at + 1] = true; queue[count++] = at + 1;
        }
        if (y > 0 && !seen[at - width] && pixels[at - width] == color) {
          seen[at - width] = true; queue[count++] = at - width;
        }
        if (y + 1 < height && !seen[at + width] && pixels[at + width] == color) {
          seen[at + width] = true; queue[count++] = at + width;
        }
      }
      int spanX = right - left + 1, spanY = bottom - top + 1;
      // Thin bevels/shadows may connect around the entire frame. Area alone
      // would erase them too; require a substantial two-dimensional interior.
      if (count < minimumArea || spanX < minimumWidth || spanY < minimumHeight
          || (long) count * 4 < (long) spanX * spanY) continue;
      for (int i = 0; i < count; i++) mask[queue[i]] = true;
      if (count > largestGlassArea) { largestGlassArea = count; glassColor = color; }
    }
    // The broadest flat interior identifies this panel's glass. A separate
    // dark metal plate may also be broad and flat; its different color must
    // remain authored, even when it satisfies the shape checks above.
    int read=0,count=0;
    for(int i=0;i<pixels.length;i++) {
      mask[i]=mask[i]&&pixels[i]==glassColor;
      if(mask[i])queue[count++]=i;
    }
    // BC3 color blocks can tint otherwise identical glass by one 5-bit red
    // step. Recover only connected coverage with the EXACT glass alpha;
    // different-alpha border shadows and metal are never included.
    while((glassColor>>>24)>0&&(glassColor>>>24)<255&&read<count) {
      int at=queue[read++],x=at%width,y=at/width;
      if(x>0&&extendGlass168(pixels,mask,at-1,glassColor))queue[count++]=at-1;
      if(x+1<width&&extendGlass168(pixels,mask,at+1,glassColor))queue[count++]=at+1;
      if(y>0&&extendGlass168(pixels,mask,at-width,glassColor))queue[count++]=at-width;
      if(y+1<height&&extendGlass168(pixels,mask,at+width,glassColor))queue[count++]=at+width;
    }
    int softened = (glassColor & 0xffffff) | (Math.min(glassColor >>> 24, GLASS_ALPHA) << 24);
    for (int i = 0; i < pixels.length; i++) {
      if (mask[i]) {
        int color=(pixels[i]&0xffffff)|(softened&0xff000000);
        if (pixels[i] != color) changed = true;
        pixels[i] = color;
      }
    }
    Bitmap result = changed ? Bitmap.createBitmap(pixels, width, height, Bitmap.Config.ARGB_8888) : source;
    if (largestGlassArea != 0) GLASS.put(result, new Glass(mask, softened));
    return result;
  }

  private static boolean extendGlass168(int[] pixels,boolean[] mask,int at,int glass) {
    if(mask[at]||(pixels[at]>>>24)!=(glass>>>24))return false;
    int color=pixels[at];
    for(int shift=0;shift<=16;shift+=8)
      if(((glass>>>shift)&255)>8||Math.abs(((color>>>shift)&255)-((glass>>>shift)&255))>8)
        return false;
    mask[at]=true;return true;
  }

  /** Retail pinset is only rounded glass, including its compressed alpha edge.
   * Scale the whole coverage ramp together; exact-color flood filling leaves
   * its 171/172-alpha fringe darker than the 170-alpha interior. Custom insets
   * containing opaque or colored artwork keep the conservative panel path.
   */
  static Bitmap inset168(Bitmap source) {
    int width=source.getWidth(),height=source.getHeight();long area=(long)width*height;
    if(area==0||area>MAX_RECOVERY_PIXELS||width<4*height)return modern(source,true);
    int[] pixels=new int[(int)area],counts=new int[256];
    source.getPixels(pixels,0,width,0,0,width,height);
    for(int color:pixels) {
      int alpha=color>>>24;if(alpha==0)continue;
      if(alpha>192||((color>>>16)&255)>8||((color>>>8)&255)>8||(color&255)>8)
        return modern(source,true);
      counts[alpha]++;
    }
    int base=0;for(int i=1;i<256;i++)if(counts[i]>counts[base])base=i;
    if(base<=GLASS_ALPHA||counts[base]<area*9/10)return modern(source,true);
    for(int i=0;i<pixels.length;i++) {
      int alpha=pixels[i]>>>24;
      pixels[i]=(pixels[i]&0xffffff)|(((alpha*GLASS_ALPHA+base/2)/base)<<24);
    }
    return Bitmap.createBitmap(pixels,width,height,Bitmap.Config.ARGB_8888);
  }

  /** Turn an authored convex corner into a concave one without redrawing its
   * metal. Only glass ownership changes; every frame pixel remains untouched.
   * An unclassified/custom source declines this operation rather than guessing.
   */
  static Bitmap concaveCorner(Bitmap source, Rect crop) {
    Glass glass = GLASS.get(source);
    if (glass == null || crop == null || crop.left < 0 || crop.top < 0
        || crop.right > source.getWidth() || crop.bottom > source.getHeight()
        || crop.right <= crop.left || crop.bottom <= crop.top) return null;
    int width = crop.right - crop.left, height = crop.bottom - crop.top;
    int[] pixels = new int[width * height];
    source.getPixels(pixels, 0, width, crop.left, crop.top, width, height);
    // A transparent hole inside the metal is still a hole. Fill only the
    // original exterior connected to the top/left edges of this convex cap.
    boolean[] outside = new boolean[pixels.length];
    int[] queue = new int[pixels.length];
    int read = 0, count = 0;
    for (int x = 0; x < width; x++) if ((pixels[x] >>> 24) == 0) {
      outside[x] = true; queue[count++] = x;
    }
    for (int y = 1; y < height; y++) if ((pixels[y * width] >>> 24) == 0) {
      outside[y * width] = true; queue[count++] = y * width;
    }
    while (read < count) {
      int at = queue[read++], x = at % width, y = at / width;
      if (x > 0 && !outside[at - 1] && (pixels[at - 1] >>> 24) == 0) {
        outside[at - 1] = true; queue[count++] = at - 1;
      }
      if (x + 1 < width && !outside[at + 1] && (pixels[at + 1] >>> 24) == 0) {
        outside[at + 1] = true; queue[count++] = at + 1;
      }
      if (y > 0 && !outside[at - width] && (pixels[at - width] >>> 24) == 0) {
        outside[at - width] = true; queue[count++] = at - width;
      }
      if (y + 1 < height && !outside[at + width] && (pixels[at + width] >>> 24) == 0) {
        outside[at + width] = true; queue[count++] = at + width;
      }
    }
    for (int y = 0; y < height; y++) for (int x = 0; x < width; x++) {
      int at = y * width + x;
      if (glass.pixels[(crop.top + y) * source.getWidth() + crop.left + x]) pixels[at] = 0;
      else if (outside[at]) pixels[at] = glass.color;
    }
    return Bitmap.createBitmap(pixels, width, height, Bitmap.Config.ARGB_8888);
  }

  /** Reuse a genuine inner corner, including its original translucent fringe. */
  static Bitmap rotateClockwise168(Bitmap source,Rect crop) {
    int width=crop.right-crop.left,height=crop.bottom-crop.top;
    if(width<=0||height<=0||crop.left<0||crop.top<0
        ||crop.right>source.getWidth()||crop.bottom>source.getHeight())return null;
    int[] input=new int[width*height],output=new int[input.length];
    source.getPixels(input,0,width,crop.left,crop.top,width,height);
    for(int y=0;y<height;y++)for(int x=0;x<width;x++)
      output[x*height+(height-1-y)]=input[y*width+x];
    return Bitmap.createBitmap(output,height,width,Bitmap.Config.ARGB_8888);
  }

  private static boolean dark(int color) {
    return ((color >>> 16) & 255) <= 24 && ((color >>> 8) & 255) <= 24
        && (color & 255) <= 24;
  }
}
