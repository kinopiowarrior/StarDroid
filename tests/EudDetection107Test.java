package org.openbw.androidtest;

import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

/** Pre-launch classification and uncertainty, independent of a map's filename. */
public final class EudDetection107Test {
  private static int checks;
  private static Path fixtures;
  private static void check(boolean value, String message) {
    checks++;
    if (!value) throw new AssertionError(message);
  }
  private static void put16(byte[] data, int at, int value) {
    data[at]=(byte)value; data[at+1]=(byte)(value>>>8);
  }
  private static void put32(byte[] data, int at, long value) {
    for(int i=0;i<4;i++)data[at+i]=(byte)(value>>>(i*8));
  }
  private static byte[] join(byte[]... parts) throws Exception {
    ByteArrayOutputStream output=new ByteArrayOutputStream();
    for(byte[] part:parts)output.write(part);
    return output.toByteArray();
  }
  private static byte[] section(String name, byte[] body) throws Exception {
    byte[] header=new byte[8];
    System.arraycopy(name.getBytes(StandardCharsets.US_ASCII),0,header,0,4);
    put32(header,4,body.length);
    return join(header,body);
  }
  private static byte[] map(byte[]... sections) throws Exception {
    byte[] dim={32,0,32,0};
    return join(section("DIM ",dim),join(sections));
  }
  private static byte[] trigger() {
    byte[] trigger=new byte[2400];trigger[2372]=1;return trigger;
  }
  private static byte[] deaths(int player,int unit,int mask) {
    byte[] t=trigger();put32(t,4,player);put16(t,12,unit);t[15]=15;put16(t,18,mask);return t;
  }
  private static byte[] setDeaths(int player,int unit,int mask) {
    byte[] t=trigger();put32(t,336,player);put16(t,344,unit);t[346]=45;put16(t,350,mask);return t;
  }
  private static void verify(String name,byte[] data,boolean eud,boolean complete) throws Exception {
    NativeMapInfo info=NativeMapInfo.parse(data);
    check(info.usesEud==eud,name+": wrong current-engine EUD classification");
    check(info.eudDetectionComplete==complete,name+": wrong uncertainty flag");
    check(info.showEudOptions107()==(eud||!complete),name+": options hidden or exposed incorrectly");
    check(!info.eudWarning.isEmpty()==eud,name+": warning and admission disagree");
    Path file=fixtures.resolve(name+".chk");Files.write(file,data);
    System.out.println("FIXTURE\t"+file+"\t"+(eud?1:0)+"\t"+(complete?1:0)+"\t"+(info.showEudOptions107()?1:0));
  }
  private static void trig(String name,byte[] t,boolean eud,boolean complete) throws Exception {
    verify(name,map(section("TRIG",t)),eud,complete);
  }
  public static void main(String[] args) throws Exception {
    fixtures=Paths.get(args[0]);Files.createDirectories(fixtures);
    verify("no-triggers",map(),false,true);
    trig("empty-owned-trigger",trigger(),false,true);
    trig("ordinary-deaths",deaths(0,0,0),false,true);
    trig("ordinary-set-deaths",setDeaths(26,227,0),false,true);
    for(int unit:new int[]{229,230,231,232})trig("ordinary-wildcard-"+unit,deaths(26,unit,0),false,true);
    trig("extended-player-condition",deaths(27,0,0),true,true);
    trig("extended-player-action",setDeaths(27,0,0),true,true);
    trig("unsigned-player",deaths(-1,0,0),true,true);
    trig("unit228-condition",deaths(0,228,0),true,true);
    trig("unit233-action",setDeaths(0,233,0),true,true);
    trig("eudx-condition",deaths(0,0,0x4353),true,true);
    trig("eudx-action",setDeaths(0,0,0x4353),true,true);
    byte[] t=deaths(27,0,0);t[17]=2;trig("disabled-condition",t,false,true);
    t=setDeaths(27,0,0);t[348]=2;trig("disabled-action",t,false,true);
    t=deaths(27,0,0);t[2372]=0;trig("unowned-trigger",t,false,true);
    t=deaths(27,0,0);t[2372]=0;t[2398]=1;trig("last-owner-group",t,true,true);
    t=deaths(27,0,0);put32(t,2368,8);trig("disabled-trigger",t,false,true);
    t=trigger();System.arraycopy(deaths(27,0,0),0,t,20,20);trig("condition-after-terminator",t,false,true);
    t[17]=2;trig("condition-after-disabled-zero",t,false,true);
    t=trigger();System.arraycopy(setDeaths(27,0,0),320,t,352,32);trig("action-after-terminator",t,false,true);
    t[348]=2;trig("action-after-disabled-zero",t,true,true);
    t=trigger();t[15]=24;trig("unknown-condition",t,false,false);
    t[17]=2;trig("disabled-unknown-condition",t,false,true);
    t=trigger();t[346]=60;trig("unknown-action",t,false,false);
    t[348]=2;trig("disabled-unknown-action",t,false,true);
    t=deaths(27,0,0);t[346]=60;trig("eud-with-unknown-action",t,true,false);
    verify("briefing-is-not-game-trigger",map(section("MBRF",deaths(27,0,0))),false,true);
    verify("repeated-triggers",map(section("TRIG",trigger()),section("TRIG",setDeaths(27,0,0))),true,true);
    byte[] marker="uBeR\0\0\0\0".getBytes(StandardCharsets.US_ASCII);put32(marker,4,0x7fffffffL);
    verify("oversized-protection-tail",join(map(section("TRIG",trigger())),marker),false,false);
    verify("eud-before-protection-tail",join(map(section("TRIG",deaths(27,0,0))),marker),true,false);
    verify("short-trailing-header",join(map(),new byte[]{'T','R','I'}),false,false);
    byte[] jump="JUMP\0\0\0\0".getBytes(StandardCharsets.US_ASCII);put32(jump,4,-8);
    verify("signed-cycle",join(map(),jump),false,false);
    put32(jump,4,-100);verify("out-of-range-signed-jump",join(map(),jump),false,false);
    byte[] unit=new byte[36];put16(unit,4,100);put16(unit,6,100);unit[16]=12;
    verify("extended-active-owner",map(section("UNIT",unit)),false,false);
    put16(unit,8,215);put16(unit,12,16);put16(unit,26,16);
    verify("extended-passive-owner",map(section("UNIT",unit)),false,false);
    unit[16]=11;verify("ordinary-owner",map(section("UNIT",unit)),false,true);
    byte[] shortRecord=new byte[2399];
    try{NativeMapInfo.parse(map(section("TRIG",shortRecord)));throw new AssertionError("Truncated record accepted");}
    catch(java.io.IOException expected){check(expected.getMessage().contains("Truncated map records"),"Wrong malformed-record failure");}
    for(int i=1;i<args.length;i++) {
      Path file=Paths.get(args[i]);NativeMapInfo info=NativeMapInfo.parse(Files.readAllBytes(file));
      check(info.showEudOptions107()==(info.usesEud||!info.eudDetectionComplete),file+": corpus visibility contract");
      check(!info.eudWarning.isEmpty()==info.usesEud,file+": corpus warning and admission disagree");
      System.out.println("CORPUS\t"+file+"\t"+(info.usesEud?1:0)+"\t"+(info.eudDetectionComplete?1:0)+"\t"+(info.showEudOptions107()?1:0));
    }
    System.out.println("PASS\t"+checks);
  }
}
