package org.openbw.androidtest;

import java.nio.ByteBuffer;
import java.nio.charset.*;
import java.util.*;

/** Lazy CHK text access, including Remastered STRx tables and original color codes. */
final class NativeScenarioText {
  private final byte[] data;
  private final int word, count;
  private final Charset charset;
  private final Map<Integer,String> cache=new LinkedHashMap<Integer,String>(64,.75f,true) {
    protected boolean removeEldestEntry(Map.Entry<Integer,String> entry){return size()>64;}
  };

  NativeScenarioText(byte[] chk,NativeMapInfo.Scan scan,Charset charset) {
    NativeMapInfo.Section version=scan.last.get("VER ");
    int ver=version!=null&&version.length>=2?NativeMapInfo.u16(chk,version.offset):0;
    boolean extended=NativeMapInfo.useWideStrings(scan,ver);
    NativeMapInfo.Section section=extended?scan.wideStrings:scan.strings;
    word=extended?4:2;this.charset=charset;
    data=section==null?new byte[0]:Arrays.copyOfRange(chk,section.offset,section.offset+section.length);
    count=data.length<word?0:(int)Math.min(extended?NativeMapInfo.u32(data,0):NativeMapInfo.u16(data,0),(data.length-word)/word);
  }

  String text(int id) {
    // Classic consumers use the low WORD even when protected triggers keep
    // padding in the action's upper bits. STRx indices remain full-width.
    if(word==2)id&=0xffff;
    if(id<=0||id>count)return "";
    String found=cache.get(id);if(found!=null)return found;
    int p=offset(id);
    if(p<0)return "";
    int end=stringEnd(p);
    found=decode(data,p,end-p,charset);
    cache.put(id,found);return found;
  }

  private int offset(int id) {
    if(word==2)id&=0xffff;
    if(id<=0||id>count)return -1;
    int at=id*word;
    long start=word==4?NativeMapInfo.u32(data,at):NativeMapInfo.u16(data,at);
    return start<data.length?(int)start:-1;
  }

  private int stringEnd(int start) {
    int end=start,stop=start+Math.min(65536,data.length-start);
    while(end<stop&&data[end]!=0)end++;
    return end;
  }

  String nextScenarioName(int id) {
    int start=offset(id);
    if(start<0)return "";
    int end=Math.min(stringEnd(start),start+31);
    return decode(data,start,end-start,charset);
  }

  int displayDuration(int id) {
    int start=offset(id);
    int bytes=start<0?0:stringEnd(start)-start;
    return Math.max(4000,bytes*50);
  }

  static String decode(byte[] bytes,int offset,int length,Charset fallback) {
    try {
      return StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT)
          .onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(bytes,offset,length)).toString();
    }catch(CharacterCodingException legacy){return new String(bytes,offset,length,fallback);}
  }
}
