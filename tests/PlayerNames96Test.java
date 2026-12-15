package org.openbw.androidtest;

import java.nio.charset.StandardCharsets;
import java.util.Arrays;

public final class PlayerNames96Test {
  static int checks;
  static void check(boolean value){checks++;if(!value)throw new AssertionError("Roster check "+checks);}
  public static void main(String[] args) {
    String[] names={"Host","Guest","abcdefghijklmnopqrstuvwxZ","12345678901234567890123é",
      "한글이름한글이름끝","🎮🎮🎮🎮🎮🎮🎮","A\u0000B\nC\tD\u007fE",null};
    byte[][] a=PlayerNames96.encode(names),b=PlayerNames96.encode(names.clone());
    for(int i=0;i<8;i++) {
      check(Arrays.equals(a[i],b[i]));check(a[i].length<=24);
      String decoded=new String(a[i],StandardCharsets.UTF_8);
      check(Arrays.equals(a[i],decoded.getBytes(StandardCharsets.UTF_8)));
      for(byte value:a[i])check((value&255)>=32&&(value&255)!=127);
    }
    check(new String(a[2],StandardCharsets.UTF_8).equals("abcdefghijklmnopqrstuvwx"));
    check(new String(a[3],StandardCharsets.UTF_8).equals("12345678901234567890123"));
    check(new String(a[4],StandardCharsets.UTF_8).equals("한글이름한글이름"));
    check(new String(a[5],StandardCharsets.UTF_8).equals("🎮🎮🎮🎮🎮🎮"));
    check(new String(a[6],StandardCharsets.UTF_8).equals("ABCDE"));check(a[7].length==0);
    byte[][] solo=PlayerNames96.solo(5,"My Profile");
    for(int i=0;i<8;i++)check(new String(solo[i],StandardCharsets.UTF_8).equals(i==5?"My Profile":""));
    for(int invalid:new int[]{-1,8})try{PlayerNames96.solo(invalid,"x");throw new AssertionError();}catch(IllegalArgumentException expected){checks++;}
    try{PlayerNames96.encode(new String[7]);throw new AssertionError();}catch(IllegalArgumentException expected){checks++;}
    System.out.println("PASS PlayerNames96Test "+checks+" checks: shared UTF-8 roster, classic byte limit, no partial characters");
  }
}
