package org.openbw.androidtest;
import java.nio.file.*;
public final class Owners95Test {
  static int checks;
  static void need(boolean okay,String why){checks++;if(!okay)throw new AssertionError(why);}
  static NativeMapInfo read(String path)throws Exception{return NativeMapInfo.parse(Files.readAllBytes(Paths.get(path)));}
  public static void main(String[] args)throws Exception{
    NativeMapInfo passive=read(args[0]);
    need(passive.placedUnitCount==245,"Passive authored units omitted from capacity census");
    need(passive.starts==1,"Extended starts counted as valid lobby slots");
    need(passive.unsupportedFeatures.contains("244 passive objects")&&passive.unsupportedFeatures.contains("neutral colors")&&passive.unsupportedFeatures.contains("not emulated"),"Missing honest compatibility warning");
    need(passive.eudWarning.isEmpty(),"Passive owner IDs mislabeled EUD triggers");
    need(read(args[1]).unsupportedFeatures.isEmpty(),"Ordinary neutral units warned");
    for(int i=2;i<6;i++)need(read(args[i]).unsupportedFeatures.contains("cannot start"),"Unsupported active/dying owner lacks admission warning");
    need(read(args[6]).unsupportedFeatures.contains("244 passive objects"),"Pure sprites missing compatibility warning");
    NativeMapInfo zone=read(args[7]),guardians=read(args[8]),eud=read(args[9]);
    need(zone.unsupportedFeatures.contains("15 passive objects"),"Zone actual extended-owner count incorrect");
    need(guardians.unsupportedFeatures.contains("2 passive objects"),"Guardian actual extended-owner count incorrect");
    need(!eud.eudWarning.isEmpty()&&eud.unsupportedFeatures.isEmpty(),"EUD error obscured by decorative warning");
    NativeMapInfo bounded=read(args[10]);
    need(!bounded.eudWarning.isEmpty()&&bounded.unsupportedFeatures.isEmpty(),"Bounded EUP/EUD fixture incorrectly reported as blocked");
    need(read(args[11]).unsupportedFeatures.contains("cannot start"),"Hallucinated extended owner lacks admission warning");
    System.out.println("PASS "+checks+" ownership95 metadata checks");
  }
}
