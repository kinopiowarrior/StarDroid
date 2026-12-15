package org.openbw.androidtest;
import android.graphics.*;
import java.nio.file.*;
import java.nio.file.Path;
import javax.imageio.ImageIO;
import org.json.*;

/** Full production NativeHud using original consoles/fonts and native minimap captures. */
public final class Minimap94Test {
  static int checks;
  static void check(boolean pass,String why){++checks;if(!pass)throw new AssertionError(why);}
  public static void main(String[]args)throws Exception {
    NativeBridge.root=Paths.get(args[0]);Path captured=Paths.get(args[1]),out=Paths.get(args[2]);
    Minimap94Surface input=new Minimap94Surface();
    JSONObject commands=new JSONObject(new String(Files.readAllBytes(Paths.get(args[3])),"UTF-8"));
    NativeBridge.load(Paths.get(args[4]),"hallucination-67-0");
    for(int[]size:new int[][]{{128,128},{128,256},{256,128}})for(int sample=0;sample<7;sample++){
      String name=size[0]+"x"+size[1]+"-z"+sample;
      JSONObject metadata=new JSONObject(new String(Files.readAllBytes(captured.resolve(name+".json")),"UTF-8"));
      byte[]rgba=Files.readAllBytes(captured.resolve(name+".rgba"));
      int[]pixels=new int[128*128];for(int i=0;i<pixels.length;i++)pixels[i]=0xff000000|(rgba[i*4]&255)<<16|(rgba[i*4+1]&255)<<8|(rgba[i*4+2]&255);
      NativeBridge.minimapPixels=pixels;NativeBridge.values.put(9,size[0]);NativeBridge.values.put(10,size[1]);

      float zoom=(float)metadata.getDouble("zoom");
      int sourceWidth=Math.max(320,Math.round(640/zoom)),sourceHeight=Math.max(160,Math.round(480/zoom));
      byte[]worldRgba=Files.readAllBytes(captured.resolve(name+"-world.rgba"));
      int[]worldPixels=new int[sourceWidth*sourceHeight];for(int i=0;i<worldPixels.length;i++)worldPixels[i]=0xff000000|(worldRgba[i*4]&255)<<16|(worldRgba[i*4+1]&255)<<8|(worldRgba[i*4+2]&255);
      for(int race=0;race<3;race++)for(int width:new int[]{640,1000}){
        NativeHud hud=new NativeHud(new NativeArt(),race,commands);
        Bitmap world=Bitmap.createBitmap(sourceWidth,sourceHeight,Bitmap.Config.ARGB_8888);world.setPixels(worldPixels,0,sourceWidth,0,0,sourceWidth,sourceHeight);
        Bitmap frame=Bitmap.createBitmap(width,480,Bitmap.Config.ARGB_8888);
        Canvas canvas=new Canvas(frame);canvas.save();canvas.clipRect(0,0,width,NativeHud.WORLD_BOTTOM);canvas.drawBitmap(world,null,new RectF(0,0,width,480),NativeArt.PIXELS);canvas.restore();
        hud.draw(canvas,world,width,zoom,0);
        int expectedWidth=size[0]>=size[1]?128:64,expectedHeight=size[1]>=size[0]?128:64;
        check(hud.minimap.width()==expectedWidth&&hud.minimap.height()==expectedHeight,"HUD stretched map proportions");
        check(hud.minimap.left==6+(128-expectedWidth)/2&&hud.minimap.top==347+(128-expectedHeight)/2,"HUD did not center non-square map");
        input.hud=hud;
        for(float fx:new float[]{0,.25f,.5f,.75f,.999f,1})for(float fy:new float[]{0,.25f,.5f,.75f,.999f,1})for(boolean right:new boolean[]{false,true}){
          input.mini(hud.minimap.left+hud.minimap.width()*fx,hud.minimap.top+hud.minimap.height()*fy,right);
          int[] call=NativeBridge.lastCommand;
          check(call[0]==37&&call[1]==Math.min(size[0]*32-1,(int)(fx*size[0]*32))&&call[2]==Math.min(size[1]*32-1,(int)(fy*size[1]*32))&&call[3]==(right?1:0),"Production minimap input depends on world zoom or loses map proportions");
        }
        Bitmap terrainButton=hud.dialogButtons[NativeBridge.value(14,0)!=0?4:3];
        for(int y=0;y<128;y++)for(int x=0;x<128;x++){
          // Original button artwork overlaps a few pixels of the map's top
          // frame. Exclude only its nontransparent chrome, not map pixels.
          int by=y+347-323;
          boolean chrome=x<terrainButton.getWidth()&&by>=0&&by<terrainButton.getHeight()&&(terrainButton.getPixel(x,by)>>>24)!=0;
          if(!chrome)check(frame.getPixel(x+6,y+347)==pixels[y*128+x],"HUD minimap was resampled, clipped or overdrawn "+name+" race="+race+" width="+width+" x="+x+" y="+y);
        }
        if(width==640&&(sample==0||sample==2||sample==6)&&race==1)
          ImageIO.write(frame.image,"png",out.resolve(name+"-hud.png").toFile());
        hud.close();
      }
    }
    System.out.println("PASS "+checks+" full NativeHud minimap checks: native pixel identity, 3 map shapes, 7 zooms, 3 original race consoles, 2 logical widths, zoom-independent map-coordinate input, no clipping");
  }
}
