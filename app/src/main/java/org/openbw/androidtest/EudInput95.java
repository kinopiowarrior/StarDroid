package org.openbw.androidtest;

import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;

/** Map-authored keyboard controls. Addresses are virtual Win32 bytes, never host memory. */
final class EudInput95 {
  static final long DEATHS = 0x58a364L, KEYS = 0x596a18L;
  final boolean[] referenced = new boolean[256];
  boolean camera;
  private static long u32(byte[] b,int p) {
    return (b[p]&255L)|((b[p+1]&255L)<<8)|((b[p+2]&255L)<<16)|((b[p+3]&255L)<<24);
  }
  private static int u16(byte[] b,int p) {return (b[p]&255)|((b[p+1]&255)<<8);}
  static EudInput95 parse(byte[] b) {
    EudInput95 result = new EudInput95();
    if(b==null||b.length>64*1024*1024)return result;
    HashSet<Integer> visited = new HashSet<Integer>();
    for(int p=0;p>=0&&p<=b.length-8&&visited.size()<262144;) {
      if(!visited.add(p))break;
      long length=(int)u32(b,p+4),next=p+8L+length;
      if(next<0||next>b.length)break;
      if(length>=0&&b[p]=='T'&&b[p+1]=='R'&&b[p+2]=='I'&&b[p+3]=='G') {
        for(int t=p+8;t+2400<=next;t+=2400) {
          boolean owned=false;for(int owner=0;owner<27;owner++)owned|=b[t+2372+owner]!=0;
          if(!owned||(u32(b,t+2368)&8)!=0)continue;
          for(int c=t;c<t+320;c+=20) {
            if(b[c+15]==0)break;
            if((b[c+17]&2)!=0||b[c+15]!=15)continue;
            long address=(DEATHS+4*u32(b,c+4)+48L*u16(b,c+12))&0xffffffffL;
            if(address==0x628448L||address==0x628470L)result.camera=true;
            if(address<KEYS||address>KEYS+252)continue;
            long mask=u16(b,c+18)==0x4353?u32(b,c):0xffffffffL;
            long expected=u32(b,c+8)&mask;
            // Legacy conditions compare a packed dword. Only a nonzero expected
            // byte identifies a pressed key; a zero test depends on all masked lanes.
            for(int lane=0;lane<4;lane++) {
              long laneMask=(mask>>>(lane*8))&255;
              if(laneMask==0||expected!=0&&((expected>>>(lane*8))&255)==0)continue;
              int key=(int)(address-KEYS)+lane;
              if(key>=0&&key<256)result.referenced[key]=true;
            }
          }
        }
      }
      p=(int)next;
    }
    return result;
  }
  int[] keys(boolean all) {
    List<Integer> list=new ArrayList<Integer>();
    if(!all)for(int key=0;key<256;key++)if(referenced[key])list.add(key);
    if(all||list.isEmpty()) {
      int[] specials={16,17,18,9,32,13,27,8,37,38,39,40,33,34,35,36,45,46,20,144,145,19};
      for(int key:specials)list.add(key);
      for(int key='A';key<='Z';key++)list.add(key);
      for(int key='0';key<='9';key++)list.add(key);
      for(int key=112;key<=135;key++)list.add(key);
      for(int key=96;key<=107;key++)list.add(key);
      for(int key=109;key<=111;key++)list.add(key);
      for(int key:new int[]{186,187,188,189,190,191,192,219,220,221,222})list.add(key);
    }
    int[] result=new int[list.size()];for(int i=0;i<result.length;i++)result[i]=list.get(i);
    return result;
  }
  boolean handles(int key,boolean compiled) {return key>=0&&key<256&&(compiled||referenced[key]);}
  static String label(int key) {
    if(key>='A'&&key<='Z'||key>='0'&&key<='9')return Character.toString((char)key);
    if(key>=112&&key<=135)return "F"+(key-111);
    if(key>=96&&key<=105)return "Num "+(key-96);
    switch(key) {
      case 8:return "Bksp";case 9:return "Tab";case 13:return "Enter";
      case 16:return "Shift";case 17:return "Ctrl";case 18:return "Alt";case 27:return "Esc";
      case 32:return "Space";case 33:return "PgUp";case 34:return "PgDn";
      case 35:return "End";case 36:return "Home";case 37:return "Left";
      case 38:return "Up";case 39:return "Right";case 40:return "Down";
      case 45:return "Ins";case 46:return "Del";case 20:return "Caps";case 144:return "Num";case 145:return "Scroll";case 19:return "Pause";
      case 106:return "Num *";case 107:return "Num +";case 109:return "Num -";case 110:return "Num .";case 111:return "Num /";
      case 186:return ";";case 187:return "=";case 188:return ",";case 189:return "-";case 190:return ".";case 191:return "/";case 192:return "`";
      case 219:return "[";case 220:return "\\";case 221:return "]";case 222:return "'";
      default:return String.format(java.util.Locale.ROOT,"%02X",key);
    }
  }
  boolean hasReferencedKeys() {for(boolean key:referenced)if(key)return true;return false;}
  static final class Layout {
    final float x,y,width,height,keyWidth,footer;
    final int columns,perPage;
    Layout(int logicalWidth) {this(logicalWidth,24);}
    Layout(int logicalWidth,int keyCount) {
      width=Math.min(488,Math.max(280,logicalWidth-24));x=(logicalWidth-width)/2f;
      columns=width>=480?8:6;perPage=columns*3;
      keyWidth=(float)Math.floor((width-32-8*(columns-1))/columns/8)*8;
      int rows=Math.max(1,Math.min(3,(keyCount+columns-1)/columns));
      footer=96+rows*48;height=footer+124;y=(480-height)/2;
    }
    float keyX(int cell) {return x+(width-columns*keyWidth-(columns-1)*8)/2+(cell%columns)*(keyWidth+8);}
    float keyY(int cell) {return y+52+(cell/columns)*48;}
  }
}
