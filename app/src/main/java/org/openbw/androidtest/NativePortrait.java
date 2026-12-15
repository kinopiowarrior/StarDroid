package org.openbw.androidtest;

import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Bitmap;
import java.io.File;

/** Original idle weights, talking variants and communication-monitor shading. */
final class NativePortrait implements AutoCloseable {
  private NativeArt art;
  private final byte[] data;
  private final String[] names;
  // Private monitor PRNG, as in sc4j-scr PortraitGenerator. It never consumes simulation RNG.
  static final class Generator {
    private int a=0x12345678,b=0xe9e9e9e9,c=0x10934134;
    int next() {a+=b; b+=0x71823402; c+=a; a>>>=1; b^=c; return a^b;}
    int draw(int mask,int maximum) {int n; do {n=next()&mask;} while(n>maximum); return n;}
  }
  private final Generator random = new Generator();
  private int lastTalk=-1;
  private boolean talkRequested, restartSelection, awaitingNoiseFrame;
  private int noiseLevel=80;
  private double nextNoiseAt;
  private final Paint paint = new Paint();
  private NativeArt.Movie movie, previousClassic151;
  private Hd2Movie remastered, previousHd;
  private int type = -1, variant = -1;
  private int graphic = -1;
  private boolean talking, classicAttempted;
  private double elapsed, lastTime = -1;
  private int selection = -1;
  private boolean newSelection;
  private final Bitmap staticBitmap = Bitmap.createBitmap(60, 56, Bitmap.Config.ARGB_8888);
  private final int[] staticPixels = new int[60 * 56];

  void selection(int identity) {
    if (identity == selection) return;
    selection = identity;
    newSelection = identity != -1; restartSelection = true; noiseLevel=80;
  }

  NativePortrait(NativeArt art, byte[] data, String[] names) {
    this(art, data, names, -1);
  }

  NativePortrait(NativeArt art, byte[] data, String[] names, int initialGraphic) {
    this.art = art;
    this.data = data;
    this.names = names;
    // Retail copies this identity during dialog initialization without opening
    // a movie. The first ordinary target update then owns the active graphic.
    this.graphic = initialGraphic;
  }

  void target(int type, boolean talking) {
    target(type, talking, type < 0 ? -1 : NativeBridge.value(11, type));
  }

  void target(int type, boolean talking, int graphic) {
    talkRequested=talking;
    if (!restartSelection && type == this.type && graphic == this.graphic) {
      if (talking == this.talking) return;
      // Once the speech clock expires, let an already visible talk clip end.
      if (!talking && ((remastered!=null && remastered.hasFrame()) ||
          (movie!=null && movie.hasPortraitFrame151()))) return;
    }
    restartSelection=false;
    if (graphic != this.graphic) {
      // A transition may retain the same face, never a different unit's face.
      clearPreviousClassic151();
      if (movie != null) movie.close();
      movie = null;
      clearPreviousHd();
      if (remastered != null) remastered.close();
      remastered = null;
    }
    this.type = type;
    this.talking = talking;
    this.graphic = graphic;
    variant = -1;
    elapsed = 0;
    lastTime = -1;
    next();
  }

  static int weightedVariant(byte[] data, int count, int id, double roll) {
    return idlePercent(data,count,id,roll*100);
  }

  private static int idlePercent(byte[] data,int count,int id,double percent) {
    int cumulative=0;
    for(int i=0;i<4;i++){
      cumulative+=data[(8+i)*count+id]&255;
      if(percent<=cumulative)return i;
    }
    return 0;
  }

  private byte[] bytes(int id, int choice, boolean talk) {
    int count = data.length / 12;
    int index = NativeArt.u32(data, (talk ? count * 4 : 0) + id * 4) - 1;
    if (index < 0 || index >= names.length) return null;
    for (int i = choice; i >= 0; i--) {
      byte[] b = art.read("portrait/" + names[index] + i + ".smk");
      if (b != null) return b;
    }
    return talk ? bytes(id, choice, false) : null;
  }

  private File classicFile140(int id, int choice, boolean talk) {
    int count = data.length / 12;
    int index = NativeArt.u32(data, (talk ? count * 4 : 0) + id * 4) - 1;
    if (index < 0 || index >= names.length) return null;
    for (int i = choice; i >= 0; --i) {
      File file = ClassicMovies140.file("portrait/" + names[index] + i + ".smk");
      if (file != null) return file;
    }
    return talk ? classicFile140(id, choice, false) : null;
  }

  private File remasteredFile(int id, int choice, boolean talk) {
    int count = data.length / 12;
    int index = NativeArt.u32(data, (talk ? count * 4 : 0) + id * 4) - 1;
    if (index < 0 || index >= names.length) return null;
    for (int i = choice; i >= 0; i--) {
      File file = RemasteredArt.file("HD2/portrait/" + NativeArt.normal(names[index]) + i + ".webm");
      if (file != null) return file;
    }
    return talk ? remasteredFile(id, choice, false) : null;
  }

  private void next() {
    if (movie != null) {
      if (movie.hasAsyncMenuMovie140() && movie.hasPortraitFrame151()) {
        clearPreviousClassic151();
        previousClassic151 = movie;
        previousClassic151.holdPortraitFrame151();
      } else movie.close();
    }
    movie = null; classicAttempted = false;
    if (remastered != null) {
      if (remastered.hasFrame()) {
        clearPreviousHd();
        previousHd = remastered;
        previousHd.hold();
      } else remastered.close();
    }
    remastered = null;
    if (type < 0 || data == null) return;
    int count = data.length / 12, id = graphic;
    if (id < 0 || id >= count) return;
    talking=talkRequested;
    int choice;
    if(talking){
      choice=random.draw(3,2);
      if(choice==lastTalk)choice=(choice+2)%3;
      lastTalk=choice;
    }else {
      choice=idlePercent(data,count,id,random.draw(127,100));
    }
    File hd = remasteredFile(id, choice, talking);
    if (hd != null) try {
      remastered = new Hd2Movie(hd, 480, 480);
    } catch (RuntimeException unavailable) {
      android.util.Log.w("StarDroid", "Remastered portrait", unavailable);
    }
    variant = choice;
    elapsed = 0;
    if (remastered == null) openClassic();
  }

  private void clearPreviousHd() {
    if (previousHd != null) previousHd.close();
    previousHd = null;
  }

  private void clearPreviousClassic151() {
    if (previousClassic151 != null) previousClassic151.close();
    previousClassic151 = null;
  }

  private void openClassic() {
    if (movie != null || classicAttempted || type < 0 || variant < 0 || data == null) return;
    int count = data.length / 12;
    if (graphic < 0 || graphic >= count) return;
    classicAttempted = true;
    byte[] b = bytes(graphic, variant, talking);
    try {
      if (b != null) movie = new NativeArt.Movie(b);
      else {
        File file = classicFile140(graphic, variant, talking);
        if (file != null) movie = new NativeArt.Movie(file, null);
      }
    } catch (RuntimeException e) {
      android.util.Log.w("StarDroid", "Portrait decode", e);
    }
  }

  // Refresh only the visual decoder. The current selection, talking state,
  // variant and elapsed time survive SD/HD changes without a new greeting.
  void refreshGraphics(NativeArt replacement) {
    art = replacement;
    classicAttempted = false;
    clearPreviousClassic151();
    clearPreviousHd();
    if (remastered != null) remastered.close();
    remastered = null;
    if (type < 0 || variant < 0 || data == null) return;
    File hd = remasteredFile(graphic, variant, talking);
    if (hd != null) try {
      remastered = new Hd2Movie(hd, 480, 480);
    } catch (RuntimeException unavailable) {
      android.util.Log.w("StarDroid", "Remastered portrait", unavailable);
    }
    if (remastered == null) openClassic();
  }

  void draw(Canvas c, float x, float y, float width, float height, double now,
      boolean paused, boolean communicationMonitor) {
    if (lastTime >= 0 && !paused) elapsed += Math.max(0, Math.min(100, now - lastTime));
    lastTime = now;
    if (remastered == null || (remastered.failed() && !remastered.hasFrame())) openClassic();
    double duration = remastered != null && remastered.durationMs() > 0
        ? remastered.durationMs() : movie == null ? Double.POSITIVE_INFINITY : movie.frames * (double)movie.interval;
    if (elapsed >= duration) next();
    // Black in a portrait is opaque; index-zero transparency belongs to menu overlays.
    paint.setColor(Color.BLACK);
    paint.setAlpha(255);
    c.drawRect(x, y, x + width, y + height, paint);
    boolean hdDrawn = remastered != null && remastered.draw(c, x, y, width, height, elapsed, false, NativeArt.PIXELS);
    boolean currentFrame = hdDrawn;
    if (hdDrawn) {
      clearPreviousHd();
      clearPreviousClassic151();
      if (movie != null) movie.close();
      movie = null; classicAttempted = false;
    }
    else if (previousHd != null)
      hdDrawn = previousHd.drawLastFrame(c, x, y, width, height, NativeArt.PIXELS);
    if (!hdDrawn) {
      // A valid imported HD portrait is loading. Keep the monitor black (and
      // its ordinary selection static) instead of flashing a classic frame.
      if (remastered == null || remastered.failed()) {
        openClassic();
        if (movie != null) movie.draw(c, x, y, width, height, elapsed, false, NativeArt.PIXELS);
        if (movie != null && movie.hasPortraitFrame151()) {clearPreviousClassic151();currentFrame=true;}
        else if (previousClassic151 != null)
          previousClassic151.drawLastPortraitFrame151(c, x, y, width, height, NativeArt.PIXELS);
      }
    }
    boolean freshNoise=false;
    if (newSelection) {
      freshNoise=true;
      awaitingNoiseFrame=true; noiseLevel=0; nextNoiseAt=now; newSelection=false;
    }
    if (!communicationMonitor && noiseLevel<80) {
      if (currentFrame && awaitingNoiseFrame) {
        awaitingNoiseFrame=false; noiseLevel=50; nextNoiseAt=now; freshNoise=true;
      }
      if (now>=nextNoiseAt) {
        if (!awaitingNoiseFrame && !freshNoise)
          noiseLevel=Math.min(80,noiseLevel+10*(1+(int)Math.min(3,(now-nextNoiseAt)/30)));
        nextNoiseAt=now+30;
        if(noiseLevel<80){
          for(int i=0;i<staticPixels.length;i++){
            if(random.draw(127,100)<noiseLevel){staticPixels[i]=0;continue;}
            int nibble=random.draw(15,15);
            int gray=nibble==0?255:(15-nibble)*16;
            staticPixels[i]=gray==0?0:0xff000000|gray*0x010101;
          }
          staticBitmap.setPixels(staticPixels,0,60,0,0,60,56);
        }
      }
      if(noiseLevel<80)c.drawBitmap(staticBitmap,null,new android.graphics.RectF(x,y,x+width,y+height),NativeArt.PIXELS);
    }
    if (communicationMonitor) {
      if (!talking) {
        paint.setAlpha(97);
        c.drawRect(x, y, x + width, y + height, paint);
      }
      paint.setAlpha(143);
      for (float line = 1; line < height; line += 2)
        c.drawRect(x, y + line, x + width, y + line + 1, paint);
    }
  }

  public void close() {
    if (movie != null) movie.close();
    if (remastered != null) remastered.close();
    clearPreviousHd();
    clearPreviousClassic151();
    movie = null;
    remastered = null;
  }
}
