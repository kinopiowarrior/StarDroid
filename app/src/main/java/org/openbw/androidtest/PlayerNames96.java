package org.openbw.androidtest;

import java.nio.charset.StandardCharsets;
import java.util.Arrays;

/** The classic roster has 24 name bytes plus a terminating zero. */
final class PlayerNames96 {
  private PlayerNames96() {}

  static byte[][] encode(String[] names) {
    if(names==null||names.length!=8)throw new IllegalArgumentException("Invalid player names");
    byte[][] result=new byte[8][];
    for(int i=0;i<8;i++) {
      String value=names[i]==null?"":names[i];
      StringBuilder clean=new StringBuilder();
      for(int at=0;at<value.length();) {
        int cp=value.codePointAt(at);at+=Character.charCount(cp);
        if(cp>=32&&cp!=127)clean.appendCodePoint(cp);
      }
      byte[] utf8=clean.toString().getBytes(StandardCharsets.UTF_8);
      int count=Math.min(24,utf8.length);
      // Do not leave half of a UTF-8 character at the classic byte limit.
      if(count<utf8.length)while(count>0&&(utf8[count]&0xc0)==0x80)--count;
      result[i]=Arrays.copyOf(utf8,count);
    }
    return result;
  }

  static byte[][] solo(int slot,String name) {
    if(slot<0||slot>=8)throw new IllegalArgumentException("Invalid player slot");
    String[] names=new String[8];names[slot]=name;return encode(names);
  }
}
