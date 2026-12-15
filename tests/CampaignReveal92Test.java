package org.openbw.androidtest;

import android.graphics.*;
import java.nio.file.*;
import java.util.*;
import javax.imageio.ImageIO;

/** Production glue draw and actual BIN records; unavailable movies use opaque test frames. */
final class CampaignReveal92Test {
  static int checks;
  static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  static Bitmap draw(NativeGlue glue,double elapsed,boolean exiting,int hot) {
    glue.elapsed=elapsed;glue.animationElapsed=elapsed;glue.exiting=exiting;glue.hot=hot;
    Bitmap b=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);glue.draw(new Canvas(b),0);return b;
  }
  static NativeGlue.Layer layer(NativeArt.Widget widget,NativeArt.Anim spec) {
    NativeGlue.Layer layer=new NativeGlue.Layer();layer.widget=widget;layer.spec=spec;
    NativeBridge.syntheticMovieColor=0xffe4bc61;layer.movie=new NativeArt.Movie(new byte[]{1});NativeBridge.syntheticMovieColor=0;return layer;
  }
  static void blend(int bg,int end,int observed,int alpha,String context) {
    for(int shift:new int[]{16,8,0}) {
      int base=(bg>>shift)&255,full=(end>>shift)&255,pixel=(observed>>shift)&255;
      int expected=(full*alpha+base*(255-alpha)+127)/255;
      check(Math.abs(pixel-expected)<=2,context+" alpha="+alpha+" pixel="+pixel+" expected="+expected);
    }
  }
  public static void main(String[] args)throws Exception {
    NativeBridge.root=Paths.get(args[0]);Path out=Paths.get(args[1]);NativeArt art=new NativeArt();
    int scenarios=0;check(NativeGlue.ENTER_MS==670,"Campaign entry gate changed");
    for(boolean smooth:new boolean[]{false,true})for(String name:new String[]{"glucmpgn","gluexpcmpgn"}) {
      NativeArt.setSmoothGraphics(smooth);NativeGlue glue=new NativeGlue(art,name,"palcs",true);
      glue.layers.clear();glue.panels.clear();glue.fixedPanelDecorations.clear();
      for(int id:new int[]{6,7,8}) {
        NativeArt.Widget widget=glue.layout.get(id);check(widget!=null,"Campaign choice widget missing");
        Set<Integer> flags=new HashSet<>();
        for(NativeArt.Anim spec:glue.layout.animations(widget)) {
          flags.add(spec.flags);if(spec.flags!=4&&spec.flags!=7&&spec.flags!=12)continue;
          scenarios++;NativeGlue.Layer layer=layer(widget,spec);glue.layers.clear();glue.layers.add(layer);
          int x=widget.x+spec.x+4,y=widget.y+spec.y+4;
          check(x>=0&&x<640&&y>=0&&y<480,"Actual movie anchor is outside capture");
          int hot=spec.flags==12?id:-1;
          int bg=draw(glue,NativeGlue.ENTER_MS-1,false,hot).getPixel(x,y);
          int end=draw(glue,NativeGlue.ENTER_MS+600,false,hot).getPixel(x,y);
          check(bg!=end,"Opaque synthetic frame is not drawn at its BIN anchor");
          for(int millis:new int[]{0,150,300,450,600,900}) {
            int actual=draw(glue,NativeGlue.ENTER_MS+millis,false,hot).getPixel(x,y);
            blend(bg,end,actual,255,name+" choice="+id+" flags="+spec.flags+" smooth="+smooth+" reveal+"+millis+"ms");
          }
          check(draw(glue,NativeGlue.EXIT_MS/2.0,true,id).getPixel(x,y)==bg,"Campaign art remains visible during exit");
          glue.slide=false;
          int immediate=draw(glue,0,false,hot).getPixel(x,y);check(immediate==end,"Non-sliding campaign is not immediately opaque");
          blend(bg,end,draw(glue,300,false,hot).getPixel(x,y),255,"Non-sliding campaign remains opaque");glue.slide=true;
          if(spec.flags==12) {
            glue.elapsed=NativeGlue.ENTER_MS+100;glue.animationElapsed=glue.elapsed;glue.exiting=false;glue.hot=-1;
            Bitmap before=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);glue.draw(new Canvas(before),0);
            check(before.getPixel(x,y)==bg,"Inactive hover movie is drawn");
            glue.hot=id;Bitmap mid=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);glue.draw(new Canvas(mid),200);
            blend(bg,end,mid.getPixel(x,y),255,"Entering hover after reveal must be fully opaque");
            if(!smooth&&id==6)ImageIO.write(mid.image,"png",out.resolve(name+"-hover-revealed-synthetic.png").toFile());
          }
          layer.movie.close();
        }
        check(flags.containsAll(Arrays.asList(4,7,12)),"Original campaign BIN no longer supplies disk/idle/hover flags 4/7/12");
      }
      glue.close();
    }
    // Other menus still honor their authored BIN fade flags.
    NativeGlue ordinary=new NativeGlue(art,"glucustm","palnl",false);ordinary.layers.clear();ordinary.panels.clear();ordinary.fixedPanelDecorations.clear();
    NativeArt.Widget widget=new NativeArt.Widget();widget.id=44;widget.x=20;widget.y=20;widget.w=32;widget.h=32;
    NativeArt.Anim fade=new NativeArt.Anim();fade.flags=1;fade.name="synthetic/noncampaign-fade.smk";
    NativeGlue.Layer fading=layer(widget,fade);ordinary.layers.add(fading);
    int background=draw(ordinary,0,false,-1).getPixel(24,24),opaque=draw(ordinary,600,false,-1).getPixel(24,24);
    check(background!=opaque,"Unrelated fade fixture never draws");
    for(boolean smooth:new boolean[]{false,true}){NativeArt.setSmoothGraphics(smooth);for(int millis:new int[]{0,150,300,450,600})blend(background,opaque,draw(ordinary,millis,false,-1).getPixel(24,24),(int)(255*Math.min(1,millis/600f)),"Unrelated authored fade");}
    fade.flags=4;check(draw(ordinary,0,false,-1).getPixel(24,24)==opaque,"Unrelated non-fading layer gained a fade");ordinary.close();
    NativeArt.setSmoothGraphics(true);
    System.out.println("PASS "+checks+" campaign reveal/opacity checks across "+scenarios+" original BIN layers; both campaigns, all three characters, disk4/idle7/hover12, hidden before the 670ms entry gate, immediately opaque at the gate, later frames, exit, hover changes and smoothing on/off; unrelated BIN fades preserved. Movie pixels are synthetic opaque frames; original movie assets were unavailable.");
  }
}
