package org.openbw.androidtest;
import java.io.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

/** Independent capability/namespace checks against the actual importer classes. */
public final class CarbotAvailability141Test {
 static int checks,validations;
 static void check(boolean b,String why){checks++;if(!b)throw new AssertionError(why);}
 interface Action{void run()throws Exception;}
 static void rejects(Action a,String why)throws Exception{try{a.run();throw new AssertionError(why);}catch(IOException expected){checks++;}}
 static Path write(Path p,byte[] b)throws Exception{Files.createDirectories(p.getParent());Files.write(p,b);return p;}
 static String prepare(Path p)throws Exception{return CarbotPack141.prepare(p.toFile(),999,dir->{validations++;return 999;},(m,d,t)->true);}
 static final String READY="StarDroid Cartooned presentation 141\n";
 public static void main(String[]args)throws Exception{
  Path root=Paths.get(args[0]);Files.createDirectories(root);
  check(!CarbotPack141.available(null)&&CarbotPack141.renderDirectory(null)==null,"Null generation offered Carbot");
  Path gen=root.resolve("absent");Files.createDirectory(gen);check(prepare(gen).isEmpty()&&!CarbotPack141.available(gen.toFile()),"No Carbot manifest changed normal import");check(validations==0,"Missing optional data ran validator");
  Path view=gen.resolve(CarbotPack141.VIEW);Files.createDirectory(view);write(view.resolve("carbot-ready141"),READY.getBytes(StandardCharsets.US_ASCII));check(!CarbotPack141.available(gen.toFile()),"Marker-only forged view enabled Carbot");
  List<String> critical=new ArrayList<>(Arrays.asList("main_000.anim","images.rel","hd2/unit/cmdicons/cmdicons.dds.grp"));
  for(String t:new String[]{"badlands","platform","install","ashworld","jungle","desert","ice","twilight"})critical.add("hd2/tileset/"+t+".dds.vr4");
  for(String race:new String[]{"terran","zerg","protoss"})critical.add("hd2/game/consoles/"+race+"/console_center.dds");
  for(String n:critical)write(view.resolve(n),new byte[]{1});check(CarbotPack141.available(gen.toFile())&&CarbotPack141.renderDirectory(gen.toFile()).equals(view.toFile()),"Complete attested private view not selected");
  for(String n:critical){Path f=view.resolve(n);byte[] b=Files.readAllBytes(f);Files.delete(f);check(!CarbotPack141.available(gen.toFile()),"Missing critical file accepted: "+n);write(f,b);}
  Path zero=view.resolve("main_000.anim");write(zero,new byte[0]);check(!CarbotPack141.available(gen.toFile()),"Empty critical sprite accepted");write(zero,new byte[]{1});
  Path linkTarget=root.resolve("external");Files.createDirectory(linkTarget);write(linkTarget.resolve("cmdicons.dds.grp"),new byte[]{1});Path linked=view.resolve("hd2/unit/cmdicons");Files.delete(linked.resolve("cmdicons.dds.grp"));Files.delete(linked);Files.createSymbolicLink(linked,linkTarget);check(!CarbotPack141.available(gen.toFile()),"Symlink directory in capability path accepted");Files.delete(linked);write(linked.resolve("cmdicons.dds.grp"),new byte[]{1});
  Path marker=view.resolve("carbot-ready141");write(marker,"wrong\n".getBytes(StandardCharsets.US_ASCII));check(!CarbotPack141.available(gen.toFile()),"Invalid readiness marker accepted");Files.delete(marker);Path externalMarker=write(root.resolve("external-marker"),READY.getBytes(StandardCharsets.US_ASCII));Files.createSymbolicLink(marker,externalMarker);check(!CarbotPack141.available(gen.toFile()),"Symlink readiness marker accepted");Files.delete(marker);write(marker,READY.getBytes(StandardCharsets.US_ASCII));
  Path linkedGen=root.resolve("linked-generation");Files.createSymbolicLink(linkedGen,gen);check(!CarbotPack141.available(linkedGen.toFile()),"Symlink generation accepted");
  for(String bad:new String[]{"../hd2/anim/carbot/skin.json","hd2/carbot/../../arr/units.dat","/hd2/carbot/game/a.dds","C:/hd2/carbot/game/a.dds","hd2/carbot/game/./a.dds","hd2/carbot/game/a\u0000.dds"})rejects(()->RemasteredPack.archiveCandidate(bad,128),"Unsafe Carbot archive path accepted");
  for(String yes:new String[]{"hd2/anim/carbot/skin.json","hd2/anim/carbot/main_000.anim","hd2/carbot/tileset/badlands.dds.vr4","hd2/carbot/game/consoles/terran/console_center.dds","carbot/portrait/terran/marine0.webm"})check(RemasteredPack.archiveCandidate("Wrapper/"+yes,128),"Valid wrapped Carbot asset filtered: "+yes);
  for(String no:new String[]{"carbot/arr/units.dat","carbot/scripts/aiscript.bin","carbot/templates/now.bin","carbot/game/data.exe"})check(RemasteredPack.assetPath(no)==null&&!CarbotPack141.sourcePath(no),"Skin data could replace simulation: "+no);
  int badIndex=0;
  for(String manifest:new String[]{"{}","not JSON","{\"id\":1,\"imageList\":[0]}","{\"id\":2,\"imageList\":[]}","{\"id\":2,\"imageList\":[-1]}","{\"id\":2,\"imageList\":[999]}","{\"id\":2,\"imageList\":[0.5]}","{\"id\":2,\"imageList\":[\"0\"]}"}){
   Path p=root.resolve("invalid-"+(badIndex++));write(p.resolve("hd2/anim/carbot/skin.json"),manifest.getBytes(StandardCharsets.UTF_8));String summary=prepare(p);check(summary.contains("incomplete or unsupported")&&!CarbotPack141.available(p.toFile())&&!Files.exists(p.resolve(CarbotPack141.VIEW)),"Malformed optional manifest did not leave base usable");
  }
  check(validations==0,"Invalid metadata reached native validator");
  Path prebuilt=root.resolve("prebuilt");Files.createDirectories(prebuilt.resolve(CarbotPack141.VIEW));rejects(()->prepare(prebuilt),"Untrusted prebuilt view admitted");
  System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"scope\":\"Capability and optional manifest/namespace boundaries only; marker attests full import validation, dummy files are not render validation\"}");
 }
}
