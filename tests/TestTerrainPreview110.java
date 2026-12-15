package org.openbw.androidtest;

import android.graphics.Bitmap;
import java.nio.file.*;
import java.util.*;

/** Consumer checks against native-recipe expected minimap samples. */
public final class TestTerrainPreview110 {
  static long checks;
  static void need(boolean condition,String message) {
    checks++;
    if(!condition)throw new AssertionError(message);
  }
  static byte[] read(Path root,String name)throws Exception{return Files.readAllBytes(root.resolve(name));}
  static byte[] terrain(int... values) {
    byte[] bytes=new byte[values.length*2];
    for(int i=0;i<values.length;i++){bytes[2*i]=(byte)values[i];bytes[2*i+1]=(byte)(values[i]>>8);}
    return bytes;
  }
  static int[] palette(byte[] bytes) {
    int[] values=new int[bytes.length/4];
    for(int i=0;i<values.length;i++)for(int b=0;b<4;b++)values[i]|=(bytes[i*4+b]&255)<<(8*b);
    return values;
  }
  static Bitmap preview(NativeMapPreview renderer,int era,int... tiles)throws Exception {
    HashMap<String,byte[]> chunks=new HashMap<>();
    chunks.put("ERA ",terrain(era));chunks.put("MTXM",terrain(tiles));
    return renderer.create(chunks,tiles.length,1);
  }
  public static void main(String[] args)throws Exception {
    Path assets=Paths.get(args[0]),vectors=Paths.get(args[1]);NativeBridge.root=assets;
    String[] names={"badlands","platform","install","ashworld","jungle","desert","ice","twilight"};
    int changedSets=0;
    for(int era=0;era<8;era++) {
      String name=names[era];byte[] cv=read(assets,name+".cv5"),vf=read(assets,name+".vf4"),vx=read(assets,name+".vx4"),vr=read(assets,name+".vr4"),wpe=read(assets,name+".wpe");
      int[] base=palette(read(vectors,name+"-base.bin")),expected=palette(read(vectors,name+"-modern.bin"));
      String[] meta=Files.readString(vectors.resolve(name+".txt")).trim().split(" ");
      int positive=Integer.parseInt(meta[0]),classic=Integer.parseInt(meta[1]),empty=Integer.parseInt(meta[2]);
      int[] actual=base.clone();
      need(NativeTerrain110.apply(era,cv,vf,vx,vr,wpe,actual),name+" rejected exact classic inputs");
      for(int raw=0;raw<32768;raw++)need(actual[raw]==expected[raw],name+" palette differs from native recipe at "+raw);
      need(!NativeTerrain110.modern(era,terrain(classic),1),name+" classic tile selects modern mode");
      need(!NativeTerrain110.modern(era,terrain(empty),1),name+" old empty tile selects modern mode");
      need(!NativeTerrain110.modern(era,terrain(32767),1),name+" unknown tile selects modern mode");
      for(int changed=0;changed<4;changed++) {
        byte[] badCv=cv.clone(),badVf=vf.clone(),badVx=vx.clone(),badVr=vr.clone();
        (changed==0?badCv:changed==1?badVf:changed==2?badVx:badVr)[0]^=1;
        int[] unchanged=base.clone();
        need(!NativeTerrain110.apply(era,badCv,badVf,badVx,badVr,wpe,unchanged),name+" accepted altered fingerprint "+changed);
        need(Arrays.equals(unchanged,base),name+" altered palette before rejecting fingerprint");
      }
      NativeMapPreview renderer=new NativeMapPreview();
      Bitmap classicImage=preview(renderer,era,classic);
      need(classicImage.pixels[0]==base[classic],name+" classic preview differs");
      if(positive>=0) {
        changedSets++;
        need(NativeTerrain110.modern(era,terrain(positive),1),name+" newer tile does not select modern mode");
        Bitmap modernImage=preview(renderer,era,positive,empty);
        need(modernImage.pixels[0]==expected[positive],name+" modern preview differs");
        need(modernImage.pixels[modernImage.width-1]==expected[empty],name+" modern empty-group preview differs");
        Bitmap after=preview(renderer,era,empty);
        need(after.pixels[0]==base[empty],name+" modern cache contaminated classic map");
        need(preview(renderer,era,positive).pixels[0]==expected[positive],name+" classic cache contaminated modern map");
      }
      need(preview(renderer,era,32767).pixels[0]==0xff000000,name+" unknown preview does not use safe fallback");
      System.out.println("TILESET "+name+" preview passed");
    }
    need(changedSets==7,"Expected seven extended tilesets");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"tilesets\":8,\"extendedTilesets\":7,\"paletteEntries\":262144,\"classicCacheIsolation\":true,\"fingerprintRejection\":true}");
  }
}
