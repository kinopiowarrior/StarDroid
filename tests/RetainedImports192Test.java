package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

/** Existing 1.9 receipt bytes, read without running an importer or migration. */
final class RetainedImports192Test {
  static int checks, cases;
  static void need(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
  static void put(File root,String relative,byte[] bytes)throws IOException {
    File file=new File(root,relative);file.getParentFile().mkdirs();Files.write(file.toPath(),bytes);
  }
  static void text(File root,String relative,String text)throws IOException {
    put(root,relative,text.getBytes(StandardCharsets.US_ASCII));
  }
  static Object invoke(Object activity,String name)throws Exception {
    java.lang.reflect.Method method=activity.getClass().getDeclaredMethod(name);
    method.setAccessible(true);return method.invoke(activity);
  }
  static boolean ready(ImportGate160Test.Activity activity)throws Exception{return (Boolean)invoke(activity,"ready");}
  static boolean required(ImportGate160Test.Surface surface)throws Exception{return (Boolean)invoke(surface,"requireCurrentImports160");}
  static void prompt(ImportGate160Test.Activity activity)throws Exception{invoke(activity,"showRequiredImportDialog160");}
  static void core(File root)throws IOException {
    byte[] bytes=new byte[40];bytes[0]='M';bytes[1]='P';bytes[2]='Q';bytes[3]=26;
    for(String name:CoreImport175.CORE)put(root,"mpq/"+name,bytes);
    text(root,CoreImport175.RECEIPT,"StarDroid core import 1.9\n7\n");
    text(root,"profiles/keep","existing profiles");text(root,"saves/keep","existing save");
    text(root,"replays/keep","existing replay");text(root,"maps/keep","existing map");
  }
  static void carbot(File pack)throws IOException {
    File view=new File(pack,CarbotPack141.VIEW);
    text(view,"carbot-ready141","StarDroid Cartooned presentation 141\n");
    for(String file:new String[]{"main_000.anim","images.rel","hd2/unit/cmdicons/cmdicons.dds.grp"})put(view,file,new byte[]{1});
    for(String tile:new String[]{"badlands","platform","install","ashworld","jungle","desert","ice","twilight"})
      put(view,"hd2/tileset/"+tile+".dds.vr4",new byte[]{1});
    for(String race:new String[]{"terran","zerg","protoss"})
      put(view,"hd2/game/consoles/"+race+"/console_center.dds",new byte[]{1});
  }
  public static void main(String[] args)throws Exception {
    File root=new File(args[0]);root.mkdirs();
    // Release receipt source hashes in the runner prove these releases share
    // this exact protocol. These are existing-byte fixtures, not old APK runs.
    for(String introduced:new String[]{"1.9","1.9.1","1.9.2-build178"})
      for(String mode:new String[]{"classic-only","graphics-hd","installation-sd","installation-hd","installation-carbot"}) {
        File data=new File(root,introduced+"-"+mode);core(data);
        ImportGate160Test.Activity activity=new ImportGate160Test.Activity(data);
        ImportGate160Test.Surface surface=new ImportGate160Test.Surface(activity);
        File pack=null;
        if(!mode.equals("classic-only")) {
          pack=new File(activity.hd2SpriteRoot(),"pack-existing");pack.mkdirs();
          String scope=mode.startsWith("graphics")?"graphics":"installation";
          text(pack,ImportGeneration160.RECEIPT,"StarDroid asset import 1\n2\n"+scope+"\n");
          if(scope.equals("installation")){text(pack,"locale-info149.json","{}");text(pack,"source-build.info","retained installation");}
          if(mode.endsWith("carbot"))carbot(pack);
          Hd2SpritePack.select(activity.hd2SpriteRoot(),pack,!mode.endsWith("sd"),mode.endsWith("carbot"));
        }
        Map<String,String> before=GameContentImport128Harness.snapshot(data);
        for(int reopen=0;reopen<3;reopen++) {
          need(activity.importsCurrent160(),introduced+" "+mode+" imports became stale");
          need(ready(activity)&&required(surface),introduced+" "+mode+" launch rejected");
          activity.requestRequiredImport160();prompt(activity);
          need(activity.home==0&&activity.importPrompt160==null&&!activity.importPromptShown160,"Current import prompted again");
          need(Objects.equals(pack,Hd2SpritePack.current(activity.hd2SpriteRoot())),"Existing generation selection changed");
          if(mode.endsWith("carbot"))need(Hd2SpritePack.selection(activity.hd2SpriteRoot()).carbot,"Carbot selection lost");
          activity=new ImportGate160Test.Activity(data);surface=new ImportGate160Test.Surface(activity);
        }
        need(before.equals(GameContentImport128Harness.snapshot(data)),"Startup rewrote existing data/receipts");
        cases++;
      }
    // Required validation still rejects genuinely incomplete/stale imports.
    for(String invalid:new String[]{"missing-core-receipt","partial-core-receipt","malformed-core-receipt","missing-core","short-core","old-graphics","missing-graphics-receipt"}) {
      File data=new File(root,invalid);core(data);
      ImportGate160Test.Activity activity=new ImportGate160Test.Activity(data);
      if(invalid.equals("missing-core-receipt"))Files.delete(new File(data,CoreImport175.RECEIPT).toPath());
      if(invalid.equals("partial-core-receipt"))text(data,CoreImport175.RECEIPT,"StarDroid core import 1.9\n3\n");
      if(invalid.equals("malformed-core-receipt"))text(data,CoreImport175.RECEIPT,"StarDroid core import 1.9\n7\nextra");
      if(invalid.equals("missing-core"))Files.delete(new File(data,"mpq/patch_rt.mpq").toPath());
      if(invalid.equals("short-core"))put(data,"mpq/patch_rt.mpq",new byte[1]);
      if(invalid.endsWith("graphics")||invalid.equals("missing-graphics-receipt")) {
        File pack=new File(activity.hd2SpriteRoot(),"pack-old");pack.mkdirs();
        if(invalid.equals("old-graphics"))text(pack,ImportGeneration160.RECEIPT,"StarDroid asset import 1\n1\ngraphics\n");
        Hd2SpritePack.select(activity.hd2SpriteRoot(),pack,false);
      }
      Map<String,String> before=GameContentImport128Harness.snapshot(data);
      need(!activity.importsCurrent160()&&!ready(activity),"Invalid import bypassed: "+invalid);
      need(!required(new ImportGate160Test.Surface(activity)),"Invalid import reached engine: "+invalid);
      need(activity.importPrompt160!=null&&activity.importPrompt160.isShowing(),"Invalid import lacks recovery path");
      need(before.equals(GameContentImport128Harness.snapshot(data)),"Validation mutated invalid import");cases++;
    }
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"cases\":"+cases+",\"preservedInstalls\":15}");
  }
}
