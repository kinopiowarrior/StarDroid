package org.openbw.androidtest;
import java.lang.reflect.Method;
public final class StarsImport158Test {
 public static void main(String[] args)throws Exception{
  String path="sd/tileset/platform.spk";
  if(!path.equals(RemasteredPack.assetPath(path))||!RemasteredPack.archiveCandidate("StarCraft/SD/TileSet/platform.spk",4196))throw new AssertionError("Exact SD artwork filtered");
  for(String invalid:new String[]{"sd/parallax/star.spk","sd/tileset/ice.spk","sd/tileset/units.dat"})if(RemasteredPack.assetPath(invalid)!=null)throw new AssertionError("Broadened SD namespace");
  Method shared=CarbotPack141.class.getDeclaredMethod("baseAsset",String.class);shared.setAccessible(true);
  if(!Boolean.TRUE.equals(shared.invoke(null,path)))throw new AssertionError("Carbot shared view lost Classic artwork");
  System.out.println("PASS exact archive namespace and Carbot sharing");
 }
}
