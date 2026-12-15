package org.openbw.androidtest;

import android.graphics.*;

/** The installed Cartooned cinema frame, kept fixed across story page transitions. */
final class CarbotTheater148 {
  static final String PATH = "hd2/glue/intbckgrnd/carbot_theatre.dds";
  // The 1706x960 frame has a 1280x720 projection opening. Retail's
  // carbot_interstitials 480x365 control is the older 4:3 content envelope;
  // using it for a 16:9 movie would unnecessarily shrink that movie twice.
  static final float SOURCE_WIDTH=1706, SOURCE_HEIGHT=960;
  static final RectF APERTURE = new RectF(213,64,1493,784);
  private final Bitmap border;
  private static final Paint BLACK = new Paint();
  static { BLACK.setColor(Color.BLACK); }

  private CarbotTheater148(Bitmap border) { this.border=border; }

  static CarbotTheater148 open() {
    if(!RemasteredArt.carbot141())return null;
    Bitmap border=RemasteredArt.group(PATH,-1);
    return border==null?null:new CarbotTheater148(border);
  }

  RectF frame(float viewportWidth) {
    return RemasteredStory.fit(viewportWidth,SOURCE_WIDTH,SOURCE_HEIGHT);
  }

  RectF screen(float viewportWidth) {
    RectF stage=frame(viewportWidth);
    float scale=stage.width()/SOURCE_WIDTH;
    return new RectF(stage.left+APERTURE.left*scale,stage.top+APERTURE.top*scale,
        stage.left+APERTURE.right*scale,stage.top+APERTURE.bottom*scale);
  }

  RectF artwork(float viewportWidth,float imageWidth,float imageHeight) {
    RectF screen=screen(viewportWidth);
    float scale=Math.min(screen.width()/imageWidth,screen.height()/imageHeight);
    float w=imageWidth*scale,h=imageHeight*scale;
    return new RectF((screen.left+screen.right-w)/2,(screen.top+screen.bottom-h)/2,
        (screen.left+screen.right+w)/2,(screen.top+screen.bottom+h)/2);
  }

  RectF caption(float viewportWidth) {
    RectF screen=screen(viewportWidth);
    float scale=screen.height()/360;
    // carbot_interstitials.ui.json control8 spans x149..479 and ends at y387
    // on the original logical canvas (the projection starts at y32). Retain
    // that safe area beside the audience, expanding upward for readable text.
    float bottom=screen.top+(387-32)*scale;
    return new RectF(screen.left+149*scale,bottom-110*scale,screen.left+479*scale,bottom);
  }

  void clearScreen(Canvas canvas,float viewportWidth) {
    canvas.drawRect(screen(viewportWidth),BLACK);
  }

  void draw(Canvas canvas,float viewportWidth) {
    canvas.drawBitmap(border,null,frame(viewportWidth),NativeArt.PIXELS);
  }
}
