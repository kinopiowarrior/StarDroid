package org.openbw.androidtest;

import java.nio.charset.Charset;

/** Bounded, hex-transported authored labels; null retains the original identity. */
final class EudPlayerNames105 {
  static String[] parse(String wire) {
    return parse(wire, GameLanguage.charset());
  }
  static String[] parse(String wire, Charset charset) {
    String[] result=new String[12];
    if(wire==null||wire.length()>614)return result;
    String[] rows=wire.split("\\n",-1);if(rows.length!=13||!rows[0].equals("PLAYERS105"))return result;
    for(int p=0;p<12;p++) {
      String row=rows[p+1];if(row.equals("0"))continue;
      if(!row.startsWith("1")||row.length()>49||(row.length()&1)==0)return new String[12];
      byte[] bytes=new byte[(row.length()-1)/2];
      for(int i=0;i<bytes.length;i++) {
        int high=Character.digit(row.charAt(1+i*2),16),low=Character.digit(row.charAt(2+i*2),16);
        if(high<0||low<0||(high==0&&low==0))return new String[12];bytes[i]=(byte)((high<<4)|low);
      }
      result[p]=NativeScenarioText.decode(bytes,0,bytes.length,charset);
    }
    return result;
  }
}
