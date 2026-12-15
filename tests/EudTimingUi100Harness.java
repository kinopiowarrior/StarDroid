package org.openbw.androidtest;

import android.graphics.*;
import java.nio.file.*;
import java.util.*;
import javax.imageio.ImageIO;
import org.json.*;

/** Template populated with the exact production drawing methods by its runner. */
public final class EudTimingUi100Harness {
  static final int REPLAY_RATE_WIDTH=/* PRODUCTION_REPLAY_RATE_WIDTH */40;
  static final int REPLAY_PLAY_WIDTH=/* PRODUCTION_REPLAY_PLAY_WIDTH */92;
  static int checks;
  static void check(boolean okay,String why){checks++;if(!okay)throw new AssertionError(why);}
  static final class Fonts {NativeArt.Font dialogue,small,large,button;}
  static final class Button {RectF rect;}
  String page="game";Button pressed;
  Fonts glue=new Fonts();Paint paint=new Paint();int key='e',observedWidth;NativeArt.Font observedFont;String observedCaption;
  NativeArt.Font replayFont(boolean large){return large?glue.dialogue:glue.small;}
  void fallbackMenu(Canvas c,String label,float x,float y,int width,int height,int color){throw new AssertionError("Unexpected fallback menu");}
  int menuColor(float x,float y,float w,float h,boolean enabled){return enabled?3:5;}
  void queueMenuButton(RectF rect,Runnable action,boolean enabled,String label,boolean navigation,java.util.function.Consumer<String> draw){
    draw.accept(enabled?MenuHotkeys.decorate(PortText.text(label),key):NativeArt.clean(PortText.text(label)));
  }
  /* PRODUCTION_BUTTON_METHODS */
  public static void main(String[] args)throws Exception {
    NativeBridge.root=Paths.get(args[0]);Path out=Paths.get(args[1]);PortText.load(Files.newInputStream(Paths.get(args[2])));
    NativeArt art=new NativeArt();NativeArt.PCX tint=art.pcx("glue/palnl/tfont.pcx",false,-1),background=art.pcx("glue/palnl/backgnd.pcx",false,-1);
    EudTimingUi100Harness host=new EudTimingUi100Harness();
    host.glue.dialogue=art.font("14",tint,background.palette,1);host.glue.small=art.font("10",tint,background.palette,1);
    check(!host.glue.dialogue.fallback&&!host.glue.small.fallback,"original FONT unavailable");
    check(host.glue.dialogue.height<=20&&host.glue.small.height<=20,"font exceeds control height");
    JSONArray metrics=new JSONArray();int rendered=0,smallerCaptions=0;
    for(String language:new String[]{"en","ru","de","es","fr"})for(int profile=0;profile<=2;profile++){
      PortText.select(language);MatchSetup setup=new MatchSetup(false);setup.useMapSettings=true;setup.eudTiming99=profile;
      String label=setup.eudTimingLabel(),shown=PortText.text(label);
      NativeArt.Font font=host.glue.dialogue.measure(label)>182?host.glue.small:host.glue.dialogue;
      check(font.measure(label)<=182,"unabbreviated label exceeds control: "+shown);
      metrics.put(new JSONObject().put("language",language).put("profile",profile).put("text",shown)
        .put("fontHeight",font.height).put("labelPixels",font.measure(label)).put("availablePixels",182));
      for(boolean enabled:new boolean[]{true,false})for(int hotkey:new int[]{'e','9'}){
        host.key=hotkey;Bitmap bitmap=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);Canvas canvas=new Canvas(bitmap);
        canvas.drawBitmap(background.image,0,0,NativeArt.PIXELS);int[] before=new int[640*480];bitmap.getPixels(before,0,640,0,0,640,480);
        host.mapSettingButton(canvas,label,410,57,190,20,()->{},enabled);
        int changed=0,escaped=0;
        for(int y=0;y<480;y++)for(int x=0;x<640;x++)if(bitmap.getPixel(x,y)!=before[y*640+x]){
          changed++;if(x<410||x>=600||y<57||y>=77)escaped++;
        }
        check(changed>0,"button not drawn");check(escaped==0,"button pixels leave control bounds");
        check(host.observedFont!=null,"production caption not rendered");
        if(host.observedFont==host.glue.small)smallerCaptions++;
        String caption=host.observedCaption,fitted=MenuHotkeys.fit(host.observedFont,caption,182);
        check(host.observedFont.measure(fitted)<=182,"decorated hotkey caption exceeds bounds");
        check(NativeArt.clean(fitted).equals(NativeArt.clean(caption)),"profile loses text to ellipsis: "+language+"/"+profile+"/"+hotkey);
        if(enabled&&(hotkey=='e'||language.equals("ru")&&profile==1))ImageIO.write(bitmap.image.getSubimage(404,51,202,32),"png",out.resolve("timing-"+language+"-"+profile+(hotkey=='e'?"":"-suffix")+".png").toFile());
        rendered++;
      }
    }
    JSONArray replayMetrics=new JSONArray();int replayRendered=0;
    for(String language:new String[]{"en","ru","de","es","fr"})for(String label:new String[]{"Play","Pause"}) {
      PortText.select(language);String shown=PortText.text(label);
      int available=REPLAY_PLAY_WIDTH-8;
      Bitmap bitmap=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);Canvas canvas=new Canvas(bitmap);
      host.key=0;host.replayButton(canvas,label,400,398,REPLAY_PLAY_WIDTH,21,()->{},true,false);
      NativeArt.Font font=host.observedFont;shown=host.observedCaption;
      replayMetrics.put(new JSONObject().put("language",language).put("text",shown)
        .put("fontHeight",font.height).put("labelPixels",font.measure(shown)).put("availablePixels",available));
      check(font.measure(shown)<=host.observedWidth,"replay Play/Pause clipped: "+shown+"/"+font.measure(shown));
      check(NativeArt.clean(MenuHotkeys.fit(font,shown,host.observedWidth)).equals(NativeArt.clean(shown)),"replay localized caption abbreviated");
      int changed=0,escaped=0;
      for(int y=0;y<480;y++)for(int x=0;x<640;x++)if(bitmap.getPixel(x,y)!=0){changed++;if(x<400||x>=400+REPLAY_PLAY_WIDTH||y<398||y>=419)escaped++;}
      check(changed>0&&escaped==0,"localized replay button leaves bounds");
      ImageIO.write(bitmap.image.getSubimage(396,394,REPLAY_PLAY_WIDTH+8,29),"png",out.resolve("replay-"+language+"-"+label+".png").toFile());replayRendered++;
    }
    PortText.select("en");
    for(int speed=0;speed<=6;speed++)for(int multiplier:new int[]{1,2,4,8,16}) {
      String label=ReplayPacing100.label(speed,multiplier);
      int available=REPLAY_RATE_WIDTH-8;
      Bitmap bitmap=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);Canvas canvas=new Canvas(bitmap);
      host.replayButton(canvas,label,400,398,REPLAY_RATE_WIDTH,21,()->{},true,false);
      NativeArt.Font font=host.observedFont;
      replayMetrics.put(new JSONObject().put("speed",speed).put("multiplier",multiplier).put("text",label)
        .put("fontHeight",font.height).put("labelPixels",font.measure(label)).put("availablePixels",available));
      check(font.measure(label)<=available,"replay rate label clipped: "+label+"/"+font.measure(label));
      check(host.observedCaption.equals(label),"numeric replay label changed");
      int changed=0,escaped=0;
      for(int y=0;y<480;y++)for(int x=0;x<640;x++)if(bitmap.getPixel(x,y)!=0){changed++;if(x<400||x>=400+REPLAY_RATE_WIDTH||y<398||y>=419)escaped++;}
      check(changed>0&&escaped==0,"numeric replay button leaves bounds");
      ImageIO.write(bitmap.image.getSubimage(396,394,REPLAY_RATE_WIDTH+8,29),"png",out.resolve("replay-rate-"+speed+"-"+multiplier+".png").toFile());replayRendered++;
    }
    System.out.println("RESULT "+new JSONObject().put("checks",checks).put("renders",rendered+replayRendered).put("timingRenders",rendered).put("replayRenders",replayRendered).put("smallerFontCaptions",smallerCaptions).put("languages",5).put("profiles",3).put("metrics",metrics).put("replayMetrics",replayMetrics));
    System.out.println("PASS timing100 controls: original fonts, localized labels, enabled/disabled/hotkey states and bounded pixels");
  }
}
