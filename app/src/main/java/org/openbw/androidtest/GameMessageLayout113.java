package org.openbw.androidtest;

/** Fit complete transmissions and map messages within the available world area. */
final class GameMessageLayout113 {
  final float left, top, scale, height;
  final int width, lineHeight, lines;

  private GameMessageLayout113(float left, float top, float scale, float height,
      int width, int lineHeight, int lines) {
    this.left=left;this.top=top;this.scale=scale;this.height=height;
    this.width=width;this.lineHeight=lineHeight;this.lines=lines;
  }

  static GameMessageLayout113 fit(NativeArt.Font font, String message, float left,
      float top, float right, float bottom, float requestedScale) {
    return fit203(font,message,left,top,right,bottom,requestedScale,false);
  }

  static GameMessageLayout113 fit203(NativeArt.Font font,String message,float left,float top,
      float right,float bottom,float requestedScale,boolean literal){
    float availableWidth=Math.max(1,right-left),availableHeight=Math.max(1,bottom-top);
    float scale=Math.max(.01f,requestedScale),height;
    int width,lines,lineHeight=Math.max(16,font.height+1);
    // Use more of the screen before reducing text size. Rewrap after every change:
    // shrinking only a measured height would retain the narrow, clipped old lines.
    for (;;) {
      width=Math.max(1,(int)Math.floor(availableWidth/scale));
      lines=(literal?font.wrap203(message,width,true):font.lines(message,width)).size();
      height=((lines-1)*lineHeight+font.height+1)*scale;
      if(height<=availableHeight+.001f)break;
      scale*=Math.min(.95f,availableHeight/height);
    }
    return new GameMessageLayout113(left+(availableWidth-width*scale)/2,
        Math.max(top,bottom-height),scale,height,width,lineHeight,lines);
  }
}
