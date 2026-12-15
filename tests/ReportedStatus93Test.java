package org.openbw.androidtest;

import android.graphics.*;
import java.nio.file.*;
import java.nio.file.Path;
import java.util.*;
import javax.imageio.ImageIO;
import org.json.JSONObject;

/** Real NativeHud + original fonts/consoles, replaying actual native bridge captures. */
public final class ReportedStatus93Test {
  static int checks;
  static void check(boolean pass,String why){++checks;if(!pass)throw new AssertionError(why);}
  static int differences(Bitmap a,Bitmap b){
    int count=0;for(int y=0;y<a.getHeight();++y)for(int x=0;x<a.getWidth();++x)
      if(a.getPixel(x,y)!=b.getPixel(x,y))++count;return count;
  }
  static Bitmap render(NativeHud hud,int width){
    Bitmap image=Bitmap.createBitmap(width,480,Bitmap.Config.ARGB_8888);
    Canvas canvas=new Canvas(image);canvas.drawBitmap(NativeBridge.world,0,0,NativeArt.PIXELS);
    hud.draw(canvas,NativeBridge.world,width,1,0);return image;
  }
  public static void main(String[] args)throws Exception {
    NativeBridge.root=Paths.get(args[0]);Path captures=Paths.get(args[1]),out=Paths.get(args[2]);
    JSONObject maps=new JSONObject(new String(Files.readAllBytes(Paths.get(args[3])),"UTF-8"));
    for(int type:new int[]{65,67,0})for(int elapsed:new int[]{0,338,675,1013,1323}) {
      String name="hallucination-"+type+"-"+elapsed;NativeBridge.load(captures,name);
      String details=NativeBridge.text(4);String[] rows=details.split("\n",-1),fields=rows[0].split("\t",-1);
      int remaining=(1350-elapsed)/10;
      check(Integer.parseInt(fields[3])==remaining&&Integer.parseInt(fields[4])==135,"Captured timer does not match natural elapsed frames");
      for(int race=0;race<3;++race)for(int width:new int[]{640,1000}) {
        NativeHud hud=new NativeHud(new NativeArt(),race,maps);
        NativeBridge.texts.put(4,details);Bitmap actual=render(hud,width);
        fields[3]="-1";rows[0]=String.join("\t",fields);NativeBridge.texts.put(4,String.join("\n",rows));
        Bitmap empty=render(hud,width),expected=render(hud,width);
        hud.tiny.draw(new Canvas(expected),"\u0010"+remaining+"/135",160+(width-640)*.4f,464,80,1,2,0);
        check(differences(actual,empty)>8,"Lifetime text is invisible below wireframe");
        check(differences(actual,expected)==0,"Production HUD does not draw the captured remaining lifetime");
        // Every changed lifetime pixel must remain inside the bottom statistics row.
        for(int y=0;y<480;++y)for(int x=0;x<width;++x)if(actual.getPixel(x,y)!=empty.getPixel(x,y))
          check(y>=464&&y<480&&x>=160+(width-640)*.4f&&x<240+(width-640)*.4f,"Lifetime statistics clip out of their row");
        if(type==67&&(elapsed==0||elapsed==675||elapsed==1323))
          ImageIO.write(actual.image,"png",out.resolve(name+"-race-"+race+"-width-"+width+".png").toFile());
        NativeBridge.texts.put(4,details);hud.close();
      }
    }
    System.out.println("PASS "+checks+" HUD checks: full production NativeHud, native wireframe pixels and captured bridge values; 3 unit types, 5 natural lifetime samples, 3 race consoles, 2 widths");
  }
}
