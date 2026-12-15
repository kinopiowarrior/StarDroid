package org.openbw.androidtest;

/** Logical menu coordinates shared by drawing, hit testing and host layout checks. */
final class MapDetailsLayout {
  static final class Bounds {
    final float left, top, right, bottom;
    Bounds(float left, float top, float width, float height) {
      this.left=left;this.top=top;right=left+width;bottom=top+height;
    }
    float width(){return right-left;}
    float height(){return bottom-top;}
    boolean contains(float x,float y){return x>=left&&x<right&&y>=top&&y<bottom;}
  }

  final Bounds panel, heading, title, metadata, previewLabel, descriptionLabel;
  final Bounds preview, description, scrollbar, close;

  MapDetailsLayout(int logicalWidth) {
    // Menus use a minimum 640 x 480 logical canvas, including portrait displays.
    float x=(logicalWidth-600)/2f;
    panel=new Bounds(x,28,600,424);
    heading=new Bounds(x+22,42,556,24);
    title=new Bounds(x+22,73,556,36);
    metadata=new Bounds(x+22,111,556,16);
    previewLabel=new Bounds(x+22,128,236,16);
    descriptionLabel=new Bounds(x+272,128,284,16);
    preview=new Bounds(x+22,148,236,236);
    description=new Bounds(x+272,148,284,236);
    scrollbar=new Bounds(x+564,148,16,236);
    close=new Bounds(x+220,408,160,28);
  }

  static Bounds contain(Bounds box,int imageWidth,int imageHeight) {
    if(imageWidth<=0||imageHeight<=0)return new Bounds(box.left,box.top,0,0);
    float scale=Math.min(box.width()/imageWidth,box.height()/imageHeight);
    float width=imageWidth*scale,height=imageHeight*scale;
    return new Bounds(box.left+(box.width()-width)/2,box.top+(box.height()-height)/2,width,height);
  }

  static float maxOffset(int lineCount,int lineHeight,float viewportHeight) {
    return Math.max(0,lineCount*(float)lineHeight-viewportHeight);
  }

  static float clampOffset(float offset,float maximum) {
    if(Float.isNaN(offset)||Float.isNaN(maximum))return 0;
    return Math.max(0,Math.min(Math.max(0,maximum),offset));
  }
}
