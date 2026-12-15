package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;
import org.json.*;

/** Original archives, embedded payloads and UMS setup survive transfer/save wrappers. */
public final class UmsArchive89Test {
  static int checks;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  public static void main(String[] args)throws Exception {
    File assets=new File(args[0]),out=new File(args[1]);out.mkdirs();
    for(String name:new String[]{"EclecticDefense_v1.scx","TerranObstacleCourse_v1.scx","ZergObstacleCourse_v1.scx"}) {
      byte[] original=Files.readAllBytes(new File(assets,name).toPath());
      File transferred=NativeData.nearbyMap(original,out);
      check(Arrays.equals(original,Files.readAllBytes(transferred.toPath())),"Full UMS map archive changed during transfer: "+name);
      check(NearbyProtocol.digest(original).equals(NearbyProtocol.digest(Files.readAllBytes(transferred.toPath()))),"Transferred map digest differs");
      byte[] corrupt=original.clone();Arrays.fill(corrupt,20,24,(byte)255);
      boolean failed=false;try{NativeData.nearbyMap(corrupt,out);}catch(IOException expected){failed=true;}
      check(failed&&Arrays.equals(original,Files.readAllBytes(transferred.toPath())),"Invalid archive replaced a usable map");
      check(!new File(out,"nearby-map.pending").exists(),"Failed archive transfer leaked staging file");
      NativeSaves saves=new NativeSaves(out);MatchSetup setup=new MatchSetup(false);
      int[] owners=new int[8],races=new int[8],forces=new int[8];owners[6]=6;owners[4]=5;races[6]=2;races[4]=0;
      setup.setMapSettings(owners,races,forces,false,6);
      JSONObject info=new JSONObject().put("missionCode",0).put("race",2).put("frame",120).put("name",name).put("setup",setup.json());
      byte[] snapshot=CacheSaves80Test.snapshot();CacheSaves80Test.put64(snapshot,8,5);
      long hash=0xcbf29ce484222325L;for(int i=0;i<snapshot.length-8;i++){hash^=snapshot[i]&255L;hash*=0x100000001b3L;}CacheSaves80Test.put64(snapshot,snapshot.length-8,hash);
      saves.write(0,info,snapshot,transferred);
      try(NativeSaves.Loaded loaded=saves.read(0,out)) {
        check(Arrays.equals(snapshot,loaded.state)&&Arrays.equals(original,Files.readAllBytes(loaded.map.toPath())),"UMS state/map did not survive save container");
        MatchSetup restored=MatchSetup.read(loaded.info.getJSONObject("setup"),false);
        check(restored.useMapSettings&&restored.firstHumanSlot()==6&&restored.controllers[4]==2,"UMS identity and scripted computer lost during save");
      }
      check(out.listFiles((directory,file)->file.startsWith("saved-map-")).length==0,"Closed saved map left a temporary archive");
    }
    check(NearbyProtocol.MAX_MAP==32*1024*1024,"UMS transfer size limit changed unexpectedly");
    System.out.println("PASS "+checks+" full UMS archive transfer/save checks");
  }
}
