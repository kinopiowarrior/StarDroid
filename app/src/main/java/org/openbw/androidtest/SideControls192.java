package org.openbw.androidtest;

import android.graphics.RectF;

/** Uses the safe Surface dimensions, after the Activity's display-cutout padding. */
final class SideControls192 {
  private SideControls192() {}
  static float margin(int physicalWidth,int physicalHeight,int logicalWidth) {
    if(physicalWidth<=0||physicalHeight<=0||logicalWidth<=0)return 0;
    float scale=Math.min(physicalWidth/(float)logicalWidth,physicalHeight/480f);
    return Math.max(0,(physicalWidth/scale-logicalWidth)/2f);
  }
  static boolean available(int physicalWidth,int physicalHeight,int logicalWidth,boolean wide,float touchSize,float groupScale,
      boolean groups,int touchSide,RectF selection,RectF command) {
    if(wide||logicalWidth!=640||touchSize<=0||groupScale<=0)return false;
    float required=Math.max(touchSize,28*groupScale)+16;
    if(margin(physicalWidth,physicalHeight,logicalWidth)<required)return false;
    // Use the same packing as drawing. Touch controls keep their ordinary Y;
    // only the group column on their edge needs to leave room around them.
    return !groups || (groupTop(4,groupScale,touchSide==1?selection:null,touchSide==1?command:null)+30*groupScale<=472
        && groupTop(4,groupScale,touchSide==2?selection:null,touchSide==2?command:null)+30*groupScale<=472);
  }
  static RectF touch(float margin,int width,int side,RectF original) {
    float center=side==2?width+margin/2f:-margin/2f;
    float halfWidth=original.width()/2f;
    return new RectF(center-halfWidth,original.top,center+halfWidth,original.bottom);
  }
  static RectF group(float margin,int width,int index,float scale,int touchSide,RectF selection,RectF command) {
    float center=index<5?-margin/2f:width+margin/2f;
    boolean sameSide=(index<5?1:2)==touchSide;
    float y=groupTop(index%5,scale,sameSide?selection:null,sameSide?command:null),w=28*scale;
    return new RectF(center-w/2,y,center+w/2,y+30*scale);
  }
  private static float groupTop(int row,float scale,RectF selection,RectF command) {
    float y=8,height=30*scale;
    for(int i=0;i<=row;i++) {
      // Commands precede selection in the ordinary layout, including its lower option.
      if(command!=null && y<command.bottom+8 && y+height>command.top-8)y=command.bottom+8;
      if(selection!=null && y<selection.bottom+8 && y+height>selection.top-8)y=selection.bottom+8;
      if(i==row)return y;
      y+=height+8;
    }
    return y;
  }
}
