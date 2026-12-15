package org.openbw.androidtest;
import java.io.*;import java.nio.*;import java.nio.file.*;import java.util.*;
public final class EudInput95Test {
 static int checks;static void need(boolean okay,String why){++checks;if(!okay)throw new AssertionError(why);}
 static void put(byte[] b,int p,long v){for(int i=0;i<4;i++)b[p+i]=(byte)(v>>>(8*i));}
 static byte[] condition(long addr,long amount,long mask,boolean masked) {
  byte[] data=new byte[2408];System.arraycopy(new byte[]{'T','R','I','G'},0,data,0,4);put(data,4,2400);int c=8;
  data[c+2372]=1;data[c+15]=15;data[c+14]=10;put(data,c+4,((addr-0x58a364L)&0xffffffffL)/4);put(data,c+8,amount);
  if(masked){put(data,c,mask);data[c+18]=0x53;data[c+19]=0x43;}return data;
 }
 static void keys(byte[] data,int... expected){need(Arrays.equals(EudInput95.parse(data).keys(false),expected),"Unexpected keys "+Arrays.toString(EudInput95.parse(data).keys(false))+" expected "+Arrays.toString(expected));}
 public static void main(String[] args)throws Exception {
  keys(Files.readAllBytes(Paths.get(args[0])),69,81,87,116,118,119);
  keys(Files.readAllBytes(Paths.get(args[1])),90);
  byte[] larva=Files.readAllBytes(Paths.get(args[2]));keys(larva,18);need(EudInput95.parse(larva).camera,"Larva camera controls missing");
  for(int key=0;key<256;key++) {
   long address=EudInput95.KEYS+(key&~3),amount=1L<<((key&3)*8);
   keys(condition(address,amount,0,false),key);keys(condition(address,amount,255L<<((key&3)*8),true),key);
   keys(condition(address,0,255L<<((key&3)*8),true),key);
   need(!EudInput95.label(key).isEmpty(),"Empty key caption");
  }
  byte[] disabled=condition(EudInput95.KEYS+0x58,65536,0,false);disabled[8+17]=2;need(!EudInput95.parse(disabled).hasReferencedKeys(),"Disabled condition exposed key");
  disabled[8+17]=0;disabled[8+2368]=8;need(!EudInput95.parse(disabled).hasReferencedKeys(),"Disabled trigger exposed key");
  disabled[8+2368]=0;disabled[8+2372]=0;need(!EudInput95.parse(disabled).hasReferencedKeys(),"Unowned trigger exposed key");
  byte[] jump=new byte[16];System.arraycopy(new byte[]{'J','U','M','P'},0,jump,0,4);put(jump,4,0xfffffff8L);need(!EudInput95.parse(jump).hasReferencedKeys(),"Protected CHK cycle failed");
  need(!EudInput95.parse(new byte[7]).hasReferencedKeys(),"Short CHK failed");need(!EudInput95.parse(null).hasReferencedKeys(),"Null CHK failed");
  EudInput95 empty=new EudInput95();int[] all=empty.keys(true);Set<Integer> unique=new HashSet<>();for(int k:all)need(unique.add(k),"Duplicate keyboard button");need(unique.contains(18)&&unique.contains(90)&&unique.contains(119),"Generic keyboard lacks actual map keys");
  for(int width:new int[]{320,480,640,854,1280,1600}){
   EudInput95.Layout l=new EudInput95.Layout(width);need(l.x>=0&&l.x+l.width<=width&&l.y+l.height<=480,"Panel clips viewport");
   for(int cell=0;cell<l.perPage;cell++){float x=l.keyX(cell),y=l.keyY(cell);need(x>=l.x&&x+l.keyWidth<=l.x+l.width&&y>=l.y&&y+38<=l.y+240,"Key clips panel/footer");}
  }
  System.out.println("PASS "+checks+" EUD metadata/key layout checks: original WW2,maze,Larva controls; all256DWORDlanes/masks; disabled/truncated/cyclic CHKs; bounded pages");
 }
}
