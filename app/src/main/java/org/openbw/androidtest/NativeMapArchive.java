package org.openbw.androidtest;

import java.io.*;
import java.util.*;

/** Stores occupied MPQ ranges without moving encrypted FIX_KEY blocks. */
final class NativeMapArchive {
  private static final long MAGIC=0x4f42574d41503031L; // OBWMAP01, versioned independently of game state
  private static final int MAX_PREFIX=1024*1024, MAX_BLOCKS=524288;
  private static final long MAX_FILE=0xffffffffL+MAX_PREFIX;
  static final class Range {
    final long offset; long length;
    Range(long o,long n){offset=o;length=n;}
  }
  static final class Plan {
    final long length, bytes; final List<Range> ranges;
    Plan(long n,List<Range> r){length=n;ranges=r;long total=20+16L*r.size();for(Range x:r)total+=x.length;bytes=total;}
  }
  private static IOException damaged(){return new IOException("Mission archive has invalid bounds");}
  private static void range(List<Range> ranges,long offset,long length,long end)throws IOException {
    if(offset<0||length<1||offset>end||length>end-offset)throw damaged();
    ranges.add(new Range(offset,length));
  }
  private static boolean fits(long offset,long bytes,long length) {
    return offset>=0&&bytes>=0&&offset<=length&&bytes<=length-offset;
  }
  private static long absolute(long base,long relative) {return (base+relative)&0xffffffffL;}

  private static int scenarioBlock(RandomAccessFile in,long hashOffset,int hashCount)throws IOException {
    byte[] hashes=new byte[hashCount*16];in.seek(hashOffset);in.readFully(hashes);
    hashes=NativeData.decodeTable(hashes,"(hash table)");
    String name="staredit\\scenario.chk";
    long hash1=NativeData.hash(name,1)&0xffffffffL,hash2=NativeData.hash(name,2)&0xffffffffL;
    int first=(int)((NativeData.hash(name,0)&0xffffffffL)%hashCount),selected=-1,neutral=-1,localized=-1;
    for(int n=0;n<hashCount;n++) {
      int slot=(first+n)%hashCount,at=slot*16;long index=NativeData.u32(hashes,at+12);
      if(index==0xffffffffL)break;
      if(index==0xfffffffeL||NativeData.u32(hashes,at)!=hash1||NativeData.u32(hashes,at+4)!=hash2
          ||hashes[at+10]!=0)continue;
      int block=(int)(index&0x0fffffffL),locale=(hashes[at+8]&255)|((hashes[at+9]&255)<<8);
      if(locale==0x409){selected=block;break;}
      if(locale==0)neutral=block;else if(localized<0)localized=block;
    }
    if(selected<0)selected=neutral>=0?neutral:localized;
    return selected;
  }
  /** Validate the real scenario, not the deliberately bogus entries in protected maps. */
  private static void scenario(RandomAccessFile in,long length,long base,int shift,
      int selected,byte[] blocks)throws IOException {
    if(selected<0||selected>=blocks.length/16)throw damaged();
    int at=selected*16;long relative=NativeData.u32(blocks,at),offset=absolute(base,relative);
    long packed=NativeData.u32(blocks,at+4),size=NativeData.u32(blocks,at+8),flags=NativeData.u32(blocks,at+12);
    if(size<8||size>64L*1024*1024||!fits(offset,0,length))throw damaged();
    if((flags&0x01000300L)==0||(flags&0x01000000L)!=0) {
      if(!fits(offset,packed,length))throw damaged();
      if((flags&0x300)==0&&packed!=size
          &&!((flags&0x10000)!=0&&packed==((size+3)&~3L)))throw damaged();
      if(packed==0)throw damaged();
      return;
    }
    // Sector-compressed protectors can falsify packed size. The sector table
    // supplies the physical span, matching the native reader. FIX_KEY uses the
    // original relative offset; neither the header nor the ciphertext is changed.
    long sector=512L<<shift,sectors=(size+sector-1)/sector;
    int count=(int)(sectors+1+((flags&0x04000000L)!=0?1:0));
    long tableBytes=4L*count;
    if(count<2||tableBytes>8L*1024*1024||!fits(offset,tableBytes,length))throw damaged();
    byte[] table=new byte[(int)tableBytes];in.seek(offset);in.readFully(table);
    if((flags&0x10000)!=0) {
      int key=NativeData.hash("scenario.chk");
      if((flags&0x20000)!=0)key=(key+(int)relative)^(int)size;
      table=NativeData.cipher(table,key-1,false);
    }
    long previous=tableBytes;
    for(int n=0;n<count;n++) {
      long next=NativeData.u32(table,n*4);
      if(next<previous||!fits(offset,next,length))throw damaged();
      previous=next;
    }
  }
  static Plan inspect(File map,int limit)throws IOException {
    try(RandomAccessFile in=new RandomAccessFile(map,"r")) {
      long length=in.length();if(length<32||length>MAX_FILE)throw damaged();
      byte[] header=new byte[32];long base=0,ht=0,bt=0,hn=0,bn=0;int shift=0;
      // Match the native classic reader: skip fake aligned headers, ignore
      // protected archive/version fields, and bound actual table reads.
      for(;;base+=512) {
        if(base>MAX_PREFIX||base+32>length)throw new IOException("Mission archive header is missing");
        in.seek(base);in.readFully(header);
        if(NativeData.u32(header,0)!=0x1a51504dL||NativeData.u32(header,4)<32)continue;
        shift=header[14]&31;if(shift>22)continue;
        ht=absolute(base,NativeData.u32(header,16));bt=absolute(base,NativeData.u32(header,20));
        hn=NativeData.u32(header,24)&0x0fffffffL;bn=NativeData.u32(header,28)&0x0fffffffL;
        if(hn<1||hn>MAX_BLOCKS||bn<1||bn>MAX_BLOCKS||!fits(ht,16*hn,length)||!fits(bt,16*bn,length))continue;
        break;
      }
      long archive=NativeData.u32(header,8),relativeHash=NativeData.u32(header,16),relativeBlock=NativeData.u32(header,20);
      boolean sparse=NativeData.u32(header,4)==32&&header[12]==0&&header[13]==0
          &&archive>=32&&archive<=length-base&&hn==NativeData.u32(header,24)&&bn==NativeData.u32(header,28)
          &&relativeHash>=32&&relativeBlock>=32&&fits(relativeHash,16*hn,archive)&&fits(relativeBlock,16*bn,archive);
      List<Range> ranges=new ArrayList<Range>();
      range(ranges,0,base+32,length);range(ranges,ht,16*hn,length);range(ranges,bt,16*bn,length);
      byte[] blocks=new byte[(int)bn*16];in.seek(bt);in.readFully(blocks);
      blocks=NativeData.decodeTable(blocks,"(block table)");
      int selected=scenarioBlock(in,ht,(int)hn);
      if(selected>=blocks.length/16)throw damaged();
      if(selected>=0&&(NativeData.u32(blocks,selected*16+12)&0x80000000L)==0)sparse=false;
      for(int i=0;i<bn;i++) {
        long flags=NativeData.u32(blocks,i*16+12);if((flags&0x80000000L)==0)continue;
        long offset=NativeData.u32(blocks,i*16),packed=NativeData.u32(blocks,i*16+4);
        if(packed==0) {
          if((flags&0x300)!=0&&NativeData.u32(blocks,i*16+8)!=0)sparse=false;
          continue;
        }
        if(offset<32||base+offset>0xffffffffL||!fits(offset,packed,archive)||!fits(base+offset,packed,length)){sparse=false;continue;}
        range(ranges,base+offset,packed,length);
      }
      if(!sparse) {
        // Never infer sparse ranges from protector decoys. Nearby maps are
        // already size-bounded; keep all opaque EUD data and original offsets.
        scenario(in,length,base,shift,selected,blocks);
        List<Range> whole=new ArrayList<Range>();range(whole,0,length,length);
        Plan plan=new Plan(length,whole);
        if(plan.bytes>limit)throw new IOException("Mission content exceeds the 256 MB save limit");
        return plan;
      }
      // Preserve a possible trailer as well as a launcher prefix.
      if(base+archive<length)range(ranges,base+archive,length-base-archive,length);
      Collections.sort(ranges,(a,b)->Long.compare(a.offset,b.offset));
      List<Range> merged=new ArrayList<Range>();
      for(Range r:ranges) {
        Range previous=merged.isEmpty()?null:merged.get(merged.size()-1);
        if(previous!=null&&r.offset<=previous.offset+previous.length)
          previous.length=Math.max(previous.length,r.offset+r.length-previous.offset);
        else merged.add(r);
      }
      Plan plan=new Plan(length,merged);
      if(plan.bytes>limit)throw new IOException("Mission content exceeds the 256 MB save limit");
      return plan;
    }
  }
  static void write(File map,Plan plan,OutputStream stream)throws IOException {
    DataOutputStream out=new DataOutputStream(stream);
    out.writeLong(MAGIC);out.writeLong(plan.length);out.writeInt(plan.ranges.size());
    for(Range r:plan.ranges){out.writeLong(r.offset);out.writeLong(r.length);}
    try(RandomAccessFile in=new RandomAccessFile(map,"r")) {
      if(in.length()!=plan.length)throw new IOException("Mission archive changed while saving");
      byte[] b=new byte[65536];
      for(Range r:plan.ranges) {
        in.seek(r.offset);long left=r.length;
        while(left>0){int n=(int)Math.min(left,b.length);in.readFully(b,0,n);out.write(b,0,n);left-=n;}
      }
    }
    out.flush(); // The save writer owns the output stream.
  }
  static long restore(InputStream stream,long encodedBytes,int limit,File map)throws IOException {
    if(encodedBytes<36||encodedBytes>limit)throw damaged();
    DataInputStream in=new DataInputStream(stream);
    if(in.readLong()!=MAGIC)throw new IOException("Unsupported saved map version");
    long length=in.readLong();int count=in.readInt();
    if(length<32||length>MAX_FILE||count<1||count>MAX_BLOCKS+4||20+16L*count>encodedBytes)throw damaged();
    List<Range> ranges=new ArrayList<Range>();long previous=0,total=20+16L*count;
    for(int i=0;i<count;i++) {
      long offset=in.readLong(),n=in.readLong();
      if(offset<previous||n>encodedBytes-total)throw damaged();
      range(ranges,offset,n,length);previous=offset+n;total+=n;
    }
    if(total!=encodedBytes||ranges.get(0).offset!=0||ranges.get(0).length<32)throw damaged();
    try(RandomAccessFile out=new RandomAccessFile(map,"rw")) {
      out.setLength(0);out.setLength(length);byte[] b=new byte[65536];
      for(Range r:ranges) {
        out.seek(r.offset);long left=r.length;
        while(left>0){int n=(int)Math.min(left,b.length);in.readFully(b,0,n);out.write(b,0,n);left-=n;}
      }
      if(in.read()!=-1)throw damaged();out.getFD().sync();
    }
    return length;
  }
}
