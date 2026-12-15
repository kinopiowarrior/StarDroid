package org.openbw.androidtest;

import java.io.*;
import org.openbw.androidtest.scrprovider.StandardGame201;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.*;
import java.util.zip.CRC32;

/** Match the host's exact installed map archive. An advertised filename is display text only. */
final class ScrRoomMap200 {
  private ScrRoomMap200() {}

  static boolean supported(RemasteredMdns200.Room r) {
    return rejection(r)==null;
  }

  static String rejection(RemasteredMdns200.Room r) {
    if(r==null) return "The PC room is no longer available.";
    if(r.proxy) return "This is a relayed PC room. Choose Local Area Network on the PC.";
    if(r.replay) return "An Android player cannot join a PC replay.";
    if(r.saveGameId!=0) return "Joining a saved PC game is unsupported.";
    if((r.flags&16)!=0 && r.flags>=0) return "This PC room uses an EUD map.";
    if((r.flags&4)!=0 && r.flags>=0) return "Turn off Use Original Unit Limits in the PC lobby.";
    if(r.computers>0) return "Joining PC rooms with computer opponents is unsupported.";
    if(r.observers>0) return "PC rooms with active observers are unsupported.";
    if(r.players<1 || r.limit<2 || r.limit>8) return "The PC room has no available player slots.";
    if(r.players>=r.limit) return "The PC room is full.";
    String reason=StandardGame201.rejection(r.sdkType,r.subtype,r.speed,r.turnRate);
    if(reason!=null) return reason;
    if(r.mapFileSize<=0 || r.mapFileSize>NearbyProtocol.MAX_MAP) return "The PC map size is missing or exceeds the map transfer limit.";
    if(r.mapCrc<0 || r.mapMd5.length()!=32) return "The PC room did not advertise its map checksum.";
    return null;
  }

  static File find(List<File> installed,long size,long crc,String md5) throws IOException {
    final MessageDigest digest;
    try{digest=MessageDigest.getInstance("MD5");}catch(NoSuchAlgorithmException unavailable){throw new IOException(unavailable);}
    byte[] block=new byte[65536];
    for(File map:installed) {
      if(Thread.currentThread().isInterrupted())throw new InterruptedIOException();
      if(map==null || !map.isFile() || map.length()!=size)continue;
      CRC32 check=new CRC32();digest.reset();long total=0;
      try(InputStream in=new BufferedInputStream(new FileInputStream(map))){
        int n;
        while((n=in.read(block))!=-1 && total<=size){
          if(Thread.currentThread().isInterrupted())throw new InterruptedIOException();
          total+=n;check.update(block,0,n);digest.update(block,0,n);
        }
      }catch(InterruptedIOException stopped){throw stopped;}catch(IOException unavailable){continue;}
      if(total!=size || ((~check.getValue())&0xffffffffL)!=crc)continue;
      StringBuilder found=new StringBuilder(32);
      for(byte b:digest.digest()){found.append(Character.forDigit((b&255)>>>4,16));found.append(Character.forDigit(b&15,16));}
      if(md5.equalsIgnoreCase(found.toString()))return map;
    }
    return null;
  }
}
