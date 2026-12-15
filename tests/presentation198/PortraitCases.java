package org.openbw.androidtest;
import android.graphics.*;

class PortraitCases {
  static void need(boolean value,String reason){if(!value)throw new AssertionError(reason);}
  static Object field(NativePortrait p,String name)throws Exception{return PortraitHandoff151Harness.get(p,name);}
  public static void main(String[] args)throws Exception {
    NativePortrait.Generator generator=new NativePortrait.Generator();
    for(int value:new int[]{0x29d2bc4e,0x4137b094,0xaf4e8f15,0xeae6ee0a,0xd99984a3,0xb101a6aa})
      need(generator.next()==value,"Private portrait sequence");
    byte[] data=new byte[12];data[0]=1;data[4]=2;data[11]=100;
    NativePortrait p=new NativePortrait(new NativeArt(),data,new String[]{"idle","talk"});
    p.selection(17);p.target(1,false,0);
    need((int)field(p,"variant")==3,"Initial idle ignored imported weights");
    Canvas c=new Canvas();
    for(int now:new int[]{0,100,250,500})p.draw(c,0,0,60,56,now,false,false);
    need((int)field(p,"noiseLevel")==0,"Static vanished before new clip ready");
    PortraitHandoff151Harness.movie(p).complete();
    for(int[] point:new int[][]{{505,50},{535,60},{565,70},{595,80}}){
      p.draw(c,0,0,60,56,point[0],false,false);
      need((int)field(p,"noiseLevel")==point[1],"Static transition "+point[0]);
    }
    p.target(1,true,0);
    int variant=(int)field(p,"variant");NativeArt.Movie talk=PortraitHandoff151Harness.movie(p);talk.complete();
    p.target(1,false,0);need(PortraitHandoff151Harness.movie(p)==talk,"Audible talk cut visible clip");
    p.draw(c,0,0,60,56,600,false,true);
    for(int now:new int[]{700,800,900})p.draw(c,0,0,60,56,now,false,true);
    need(!(boolean)field(p,"talking"),"Next clip continued beyond speech deadline");
    for(int i=0;i<15;i++){
      p.target(1,true,0);int next=(int)field(p,"variant");need(next!=variant,"Repeated active talk variant");variant=next;
      p.target(1,false,0);
    }
    p.close();System.out.println("PASS fixed private RNG, weighted first idle, talk avoidance/deadline, static held through delayed frames and 30ms fade");
  }
}
