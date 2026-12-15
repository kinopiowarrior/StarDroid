package org.openbw.androidtest;

import java.io.*;
import java.text.Normalizer;
import java.util.*;

/** SetNextScenario resolves only unchanged maps already imported by the player. */
final class NativeScenarioChain112 {
  static boolean shouldFollow(int outcome,boolean multiplayer,boolean replay,boolean campaignMission,boolean ums,String next) {
    return outcome==1&&!multiplayer&&!replay&&!campaignMission&&ums&&next!=null&&!next.trim().isEmpty();
  }
  static String normalize(String source) {
    if(source==null||source.length()>2048)return "";
    String value=Normalizer.normalize(source.trim().replace('\\','/'),Normalizer.Form.NFC).toLowerCase(Locale.ROOT);
    for(int i=0;i<value.length();i++)if(value.charAt(i)<32||value.charAt(i)==127)return "";
    ArrayDeque<String> parts=new ArrayDeque<>();
    for(String part:value.split("/+")){if(part.isEmpty()||part.equals("."))continue;if(part.equals("..")&&!parts.isEmpty()&&!parts.peekLast().equals(".."))parts.removeLast();else parts.addLast(part);}
    return String.join("/",parts);
  }
  static String basename(String source){int slash=source.lastIndexOf('/');return source.substring(slash+1);}
  static File resolve(File files,String currentSource,String requested)throws IOException {
    String next=normalize(requested);if(next.isEmpty()||!NativeMaps.isMap(next))throw new IOException("The next scenario must name a .scm or .scx map.");
    List<File> maps=NativeMaps.list(files);String current=normalize(currentSource);int slash=current.lastIndexOf('/');
    if(slash>=0&&!requested.startsWith("/")&&!requested.startsWith("\\")&&requested.indexOf(':')<0) {
      String relative=normalize(current.substring(0,slash+1)+requested);File found=match(maps,relative,false);if(found!=null)return found;
    }
    File found=match(maps,next,false);if(found!=null)return found;
    found=match(maps,basename(next),true);if(found!=null)return found;
    throw new IOException("The next scenario is not imported.\n"+requested+"\nImport this map to continue.");
  }
  private static File match(List<File> maps,String wanted,boolean leaf)throws IOException {
    File found=null;
    for(File map:maps)if(map!=null)for(String source:NativeMaps.sourceNames112(map)) {
      String candidate=normalize(source);if(leaf)candidate=basename(candidate);
      if(candidate.equals(wanted)){if(found!=null&&!found.equals(map))throw new IOException("More than one imported map matches the next scenario.\n"+wanted);found=map;break;}
    }
    return found;
  }
  static MatchSetup setup(MatchSetup previous,NativeMapInfo info,int timing,int options)throws IOException {
    MatchSetup next=new MatchSetup(false);next.speed=previous.speed;next.difficulty=previous.difficulty;next.matchOptions113=previous.matchOptions113;next.eudTiming99=timing;next.eudOptions109=options;
    next.setMapSettings(info.owners,info.races,info.forces,false,previous.firstHumanSlot());return next;
  }
}
