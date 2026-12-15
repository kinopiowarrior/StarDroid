package org.openbw.androidtest;
import java.lang.reflect.Field;
public final class PortraitInit97Test {
 static int checks;
 static void check(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
 static int graphic(NativePortrait p)throws Exception {Field f=NativePortrait.class.getDeclaredField("graphic");f.setAccessible(true);return f.getInt(p);}
 static void word(byte[] data,int at,int value){for(int i=0;i<4;i++)data[at+i]=(byte)(value>>>(8*i));}
 public static void main(String[] args)throws Exception {
  byte[] data=new byte[110*12];for(int i=0;i<110;i++){word(data,i*4,1);word(data,110*4+i*4,1);}
  NativeArt art=new NativeArt();NativeBridge.portraits[0]=17;NativeBridge.portraits[1]=60;
  NativePortrait p=new NativePortrait(art,data,new String[]{"portrait"},17);
  check(graphic(p)==17&&NativeArt.opened==0,"HUD init must store its graphic without opening a movie");
  p.target(-1,false);check(graphic(p)==-1&&NativeArt.opened==0,"Empty selection must clear initial identity without playing advisor");
  p.target(0,false);check(graphic(p)==17&&NativeArt.opened==1,"Selected portrait did not enter normal movie flow");
  p.target(0,false);check(NativeArt.opened==1,"Unchanged selected portrait reopened its movie");
  NativeBridge.portraits[0]=38;p.target(0,false);
  check(graphic(p)==38&&NativeArt.opened==2&&NativeArt.closed==1,"Same-type authored portrait change stayed cached");
  p.target(1,true);check(graphic(p)==60&&NativeArt.opened==3,"Transmission portrait lost its own identity");
  p.close();NativePortrait hidden=new NativePortrait(art,data,new String[]{"portrait"},-1);
  check(graphic(hidden)==-1&&NativeArt.opened==3,"Hidden initial graphic opened an advisor movie");
  hidden.target(0,false);check(graphic(hidden)==38&&NativeArt.opened==4,"Hidden init graphic suppressed an active selection");
  hidden.target(1,true);check(graphic(hidden)==60&&NativeArt.opened==5,"Hidden init graphic suppressed a transmission");
  NativeBridge.portraits[1]=65535;hidden.target(1,true);
  check(graphic(hidden)==65535&&NativeArt.opened==5,"Out-of-range active portrait read an arbitrary file");
  hidden.close();System.out.println("PASS "+checks+" portrait initialization Java checks");
 }
}
