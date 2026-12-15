package org.openbw.androidtest;

import android.graphics.RectF;
import java.util.ArrayList;
import java.util.List;

/** Independent fit invariants, deliberately sampled beyond the supported slider range. */
final class ReviewGeometry192 {
  static long layouts, controls;
  static void require(boolean value,String context){if(!value)throw new AssertionError(context);}
  static boolean intersects(RectF a,RectF b){return a.left<b.right&&a.right>b.left&&a.top<b.bottom&&a.bottom>b.top;}
  public static void main(String[] args) {
    for(int width=320;width<=4096;width+=43)for(int height=240;height<=2048;height+=47)
      for(int touch=75;touch<=200;touch+=25)for(int group=50;group<=200;group+=25) {
        float size=44*touch/100f,scale=1.2f*group/100f;
        require(!SideControls192.available(width,height,640,true,size,scale),"wide games have no side margin option");
        require(!SideControls192.available(width,height,800,false,size,scale),"non-classic viewport has no margin option");
        if(!SideControls192.available(width,height,640,false,size,scale))continue;
        float margin=SideControls192.margin(width,height,640);
        for(int side=1;side<=2;side++) {
          layouts++;List<RectF> bounds=new ArrayList<>();
          for(int index=0;index<10;index++)bounds.add(SideControls192.group(margin,640,index,scale));
          bounds.add(SideControls192.touch(margin,640,side,size,false));
          bounds.add(SideControls192.touch(margin,640,side,size,true));
          for(int i=0;i<bounds.size();i++) {
            RectF r=bounds.get(i);controls++;
            require(r.right>r.left&&r.bottom>r.top,"positive control dimensions");
            require(r.left>=-margin-0.001f&&r.right<=640+margin+0.001f&&r.top>=0&&r.bottom<=480,"inside actual Surface gutters");
            require(r.right<=-7.99f||r.left>=647.99f,"never occupies game viewport; inner padding retained");
            for(int j=i+1;j<bounds.size();j++)require(!intersects(r,bounds.get(j)),"groups and touch buttons never overlap");
            float physicalScale=Math.min(width/640f,height/480f),offset=(width-640*physicalScale)/2f;
            float x=(r.left+r.right)/2f,screen=x*physicalScale+offset;
            require(screen>=0&&screen<width,"physical hit center visible");
            require(Math.abs((screen-offset)/physicalScale-x)<0.001f,"physical/logical input round trip");
          }
        }
      }
    require(!SideControls192.available(0,480,640,false,44,1.2f),"zero width rejected");
    require(!SideControls192.available(1920,0,640,false,44,1.2f),"zero height rejected");
    require(!SideControls192.available(640,480,640,false,44,1.2f),"4:3 cannot move controls outside");
    require(layouts>1000,"substantial layout population sampled");
    System.out.println("{\"passed\":true,\"layouts\":"+layouts+",\"controlBounds\":"+controls+"}");
  }
}
