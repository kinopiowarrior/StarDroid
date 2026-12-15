package org.openbw.androidtest;

import android.graphics.*;
import java.nio.file.*;
import java.util.*;
import javax.imageio.ImageIO;
import org.json.*;

/** Template populated with the exact production drawing methods by its runner. */
public final class EudTimingUi99Harness {
  static int checks;
  static void check(boolean okay,String why){checks++;if(!okay)throw new AssertionError(why);}
  static final class Fonts {NativeArt.Font dialogue,small,large;}
  Fonts glue=new Fonts();Paint paint=new Paint();int key='e';NativeArt.Font observedFont;String observedCaption;
  int menuColor(float x,float y,float w,float h,boolean enabled){return enabled?3:5;}
  void queueMenuButton(RectF rect,Runnable action,boolean enabled,String label,boolean navigation,java.util.function.Consumer<String> draw){
    draw.accept(enabled?MenuHotkeys.decorate(PortText.text(label),key):NativeArt.clean(PortText.text(label)));
  }
  /* PRODUCTION_BUTTON_METHODS */
  public static void main(String[] args)throws Exception {
    NativeBridge.root=Paths.get(args[0]);Path out=Paths.get(args[1]);PortText.load(Files.newInputStream(Paths.get(args[2])));
    NativeArt art=new NativeArt();NativeArt.PCX tint=art.pcx("glue/palnl/tfont.pcx",false,-1),background=art.pcx("glue/palnl/backgnd.pcx",false,-1);
    EudTimingUi99Harness host=new EudTimingUi99Harness();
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
    System.out.println("RESULT "+new JSONObject().put("checks",checks).put("renders",rendered).put("smallerFontCaptions",smallerCaptions).put("languages",5).put("profiles",3).put("metrics",metrics));
    System.out.println("PASS timing99 controls: original fonts, localized labels, enabled/disabled/hotkey states and bounded pixels");
  }
}
