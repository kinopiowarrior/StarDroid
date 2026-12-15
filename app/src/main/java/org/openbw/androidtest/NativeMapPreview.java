package org.openbw.androidtest;
import android.graphics.Bitmap;
import java.io.IOException;
import java.util.*;

/** Original minimap terrain sample (CV5 -> VX4 -> VR4 pixel 55), without fog. */
final class NativeMapPreview {
  private static final String[] TILESETS={"badlands","platform","install","ashworld","jungle","desert","ice","twilight"};
  private final Map<Integer,int[]> colors=new HashMap<Integer,int[]>();
  private final Set<Integer> legacyRampFallbacks=new HashSet<Integer>();
  Bitmap create(byte[] chk) throws IOException {
    NativeMapInfo info=NativeMapInfo.parse(chk);
    return create(info.sections,info.width,info.height);
  }
  Bitmap create(Map<String,byte[]> chunks,int width,int height) throws IOException {
    if(width<1||height<1||width>256||height>256)throw new IOException("Unsupported preview dimensions");
    byte[] era=chunks.get("ERA "),mtxm=chunks.get("MTXM"),units=chunks.get("UNIT");
    if(mtxm==null||mtxm.length<width*height*2)throw new IOException("Map terrain is missing");
    if(era!=null&&era.length<2)throw new IOException("Preview tileset is missing");
    int tileset=era==null?0:era[0]&7;boolean modern110=NativeTerrain110.modern(tileset,mtxm,width*height);int key=tileset*2+(modern110?1:0);int[] palette=colors.get(key);
    if(palette==null) {
      String path="tileset/"+TILESETS[tileset];byte[] cv5=NativeBridge.asset(-1,path+".cv5"),vf4=NativeBridge.asset(-1,path+".vf4"),vx4=NativeBridge.asset(-1,path+".vx4"),vr4=NativeBridge.asset(-1,path+".vr4"),wpe=NativeBridge.asset(-1,path+".wpe");
      boolean wideReferences=vx4==null;
      if(wideReferences)vx4=NativeBridge.asset(-1,path+".vx4ex");
      if(cv5==null||vf4==null||vx4==null||vr4==null||wpe==null||wpe.length<1024)throw new IOException("Preview tileset is missing");
      int referenceBytes=wideReferences?4:2,megaBytes=16*referenceBytes;
      if(cv5.length%52!=0||vf4.length%32!=0||vx4.length==0||vx4.length%megaBytes!=0||vr4.length==0||vr4.length%64!=0)
        throw new IOException("Preview tileset has invalid tile records");
      int nativeTiles=cv5.length/52*16;
      boolean rampFallback=!wideReferences&&tileset==7&&cv5.length==77688&&vx4.length==167424&&vr4.length>=1799936;
      palette=new int[rampFallback||modern110?32768:nativeTiles];
      Arrays.fill(palette,0xff000000);
      for(int t=0;t<nativeTiles;t++) {
        int mega=NativeArt.u16(cv5,t/16*52+20+t%16*2),pixel=0;
        if(mega<vx4.length/megaBytes){
          long reference=wideReferences?NativeArt.u32(vx4,mega*megaBytes)&0xffffffffL:NativeArt.u16(vx4,mega*megaBytes);
          long mini=reference>>>1;
          if(mini>=vr4.length/64)throw new IOException("Preview tileset references a missing minitile");
          pixel=vr4[(int)mini*64+55]&255;
        }else throw new IOException("Preview tileset references a missing megatile");
        palette[t]=0xff000000|(wpe[pixel*4]&255)<<16|(wpe[pixel*4+1]&255)<<8|wpe[pixel*4+2]&255;
      }
      if(rampFallback&&!modern110) {
        // Same six classic-art recipes as native terrain_compat94.h. Gameplay
        // height and collision use the verified newer VF4, independently of art.
        int[] ids={29687,30145,30388,30883,31122,15953};
        int[] firstMinitiles={55248,33868,52775,49689,2872,51684};
        for(int i=0;i<ids.length;i++) {
          int pixel=vr4[firstMinitiles[i]/2*64+55]&255;
          palette[ids[i]]=0xff000000|(wpe[pixel*4]&255)<<16|(wpe[pixel*4+1]&255)<<8|wpe[pixel*4+2]&255;
        }
      }
      if(modern110&&!wideReferences)NativeTerrain110.apply(tileset,cv5,vf4,vx4,vr4,wpe,palette);
      if(rampFallback)legacyRampFallbacks.add(key);
      colors.put(key,palette);
    }
    boolean modernTerrain=false;
    for(int p=0;p<width*height*2;p+=2) {
      int tile=NativeArt.u16(mtxm,p)&0x7fff;
      if(tile==29687||tile==30145||tile==30388||tile==30883||tile==31122){modernTerrain=true;break;}
    }
    int w=Math.max(1,128*width/Math.max(width,height)),h=Math.max(1,128*height/Math.max(width,height));int[] pixels=new int[w*h];
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){int t=NativeArt.u16(mtxm,(y*height/h*width+x*width/w)*2)&0x7fff;pixels[y*w+x]=t==15953&&!modernTerrain&&!modern110&&legacyRampFallbacks.contains(key)?palette[0]:t<palette.length?palette[t]:0xff000000;}
    if(units!=null)for(int p=0;p+36<=units.length;p+=36) {
      int type=NativeArt.u16(units,p+8);if(type!=214&&type!=188&&(type<176||type>178))continue;
      int x=NativeArt.u16(units,p+4)*w/(width*32),y=NativeArt.u16(units,p+6)*h/(height*32),radius=type==214?2:1,color=type==214?0xffffff00:0xff00d4d4;
      for(int yy=Math.max(0,y-radius);yy<=Math.min(h-1,y+radius);yy++)for(int xx=Math.max(0,x-radius);xx<=Math.min(w-1,x+radius);xx++)pixels[yy*w+xx]=color;
    }
    return Bitmap.createBitmap(pixels,w,h,Bitmap.Config.ARGB_8888);
  }
}
