package org.openbw.androidtest;

import java.io.IOException;
import java.util.*;

/** Content-based launch admission. File extensions and translated names are not rules. */
final class MapExpansion116 {
  static final int UNKNOWN=0, CLASSIC=1, BROOD_WAR=2;
  static final String NEED_BROOD_WAR="This map requires Brood War. Select Brood War to play it.";
  static final String UNKNOWN_CLASSIC="This map's StarCraft compatibility could not be confirmed. Select Brood War to play it.";
  private static final int MAX_BYTES=64*1024*1024, MAX_SECTIONS=262144;
  static int u16(byte[] b,int p){return (b[p]&255)|((b[p+1]&255)<<8);}
  static long u32(byte[] b,int p){return (long)u16(b,p)|((long)u16(b,p+2)<<16);}
  static final class Span {final int p,n;Span(int p,int n){this.p=p;this.n=n;}}
  // Original units.dat expansion flags, plus the BW-only egg, heroes and spell
  // whose DAT flag is zero because they are not ordinary trainable units.
  static boolean broodWarUnit(int type) {
    switch(type) {
      case 34:case 58:case 60:case 61:case 62:case 63:case 88:
      case 93:case 94:case 96:case 97:case 98:case 99:case 100:case 102:case 103:case 104:case 105:
      case 128:case 129:case 175:case 189:case 190:case 200:case 201:return true;
      default:return false;
    }
  }
  static boolean unitCondition(int type){return type==2||type==3||type==5||type==6||type==7||type==8||type==15||type==16||type==17||type==18;}
  static boolean unitAction(int type){return type==7||type==11||type==17||type==18||type==20||type==22||type==23||type==24||type==25||type==29||type==33||type==34||type==36||type==38||type==39||type==42||type==43||type==44||type==45||type==46||type==48||type==49||type==50||type==51||type==53;}
  static int classify(byte[] b)throws IOException {
    if(b==null)throw new IOException("No scenario in this map.");
    if(b.length>MAX_BYTES)throw new IOException("Map scenario exceeds 64 MB.");
    Map<String,Span> last=new HashMap<>();ArrayList<Span> units=new ArrayList<>(),things=new ArrayList<>(),triggers=new ArrayList<>(),briefings=new ArrayList<>();
    BitSet visited=new BitSet();boolean complete=true;int at=0,count=0;long records=0;
    while(at+8<=b.length) {
      if(visited.get(at)){complete=false;break;}visited.set(at);
      if(++count>MAX_SECTIONS)throw new IOException("Map has too many sections.");
      int n=(int)u32(b,at+4),p=at+8;long next=(long)p+n;
      if(next<0||next>b.length){complete=false;break;}
      if(n<0)complete=false;
      else {
        String tag=new String(b,at,4,java.nio.charset.StandardCharsets.US_ASCII);Span span=new Span(p,n);last.put(tag,span);
        int record=0;
        if(tag.equals("UNIT")){units.add(span);record=36;}
        if(tag.equals("THG2")){things.add(span);record=10;}
        if(tag.equals("TRIG")){triggers.add(span);record=2400;}
        if(tag.equals("MBRF")){briefings.add(span);record=2400;}
        if(record!=0){if(n%record!=0)complete=false;if((records+=n)>2L*MAX_BYTES)throw new IOException("Map records exceed safe processing limits.");}
      }
      at=(int)next;
    }
    if(at!=b.length)complete=false;
    Span ver=last.get("VER "),type=last.get("TYPE"),era=last.get("ERA "),dim=last.get("DIM ");
    int version=ver!=null&&ver.n>=2?u16(b,ver.p):0;
    if(version==205||version==206)return BROOD_WAR;
    if(type!=null&&type.n>=4&&b[type.p]=='R'&&b[type.p+1]=='A'&&b[type.p+2]=='W'&&b[type.p+3]=='B')return BROOD_WAR;
    if(era!=null&&era.n>=2&&(u16(b,era.p)&7)>=5)return BROOD_WAR;
    int width=dim!=null&&dim.n==4?u16(b,dim.p):0,height=dim!=null&&dim.n==4?u16(b,dim.p+2):0;
    if(width<1||width>256||height<1||height>256)complete=false;
    for(Span s:units)for(int p=s.p;p+36<=s.p+s.n;p+=36)
      if(u16(b,p+4)<width*32&&u16(b,p+6)<height*32&&broodWarUnit(u16(b,p+8)))return BROOD_WAR;
    for(Span s:things)for(int p=s.p;p+10<=s.p+s.n;p+=10)
      if((u16(b,p+8)&0x1000)==0&&u16(b,p+2)<width*32&&u16(b,p+4)<height*32&&broodWarUnit(u16(b,p)))return BROOD_WAR;
    for(Span s:triggers)for(int p=s.p;p+2400<=s.p+s.n;p+=2400) {
      boolean enabled=false;for(int i=0;i<27;i++)enabled|=b[p+2372+i]!=0;
      if(!enabled||(u32(b,p+2368)&8)!=0)continue;
      for(int i=0;i<16;i++) {
        int q=p+i*20,id=b[q+15]&255;if(id==0)break;if((b[q+17]&2)!=0)continue;
        if(unitCondition(id)&&broodWarUnit(u16(b,q+12))
            &&(id!=15||(u32(b,q+4)<=26&&u16(b,q+18)!=0x4353)))return BROOD_WAR;
      }
      for(int i=0;i<64;i++) {
        int q=p+320+i*32,id=b[q+26]&255;if((b[q+28]&2)!=0)continue;if(id==0)break;
        if(unitAction(id)&&broodWarUnit(u16(b,q+24))
            &&(id!=45||(u32(b,q+16)<=26&&u16(b,q+30)!=0x4353)))return BROOD_WAR;
      }
    }
    for(Span s:briefings)for(int p=s.p;p+2400<=s.p+s.n;p+=2400) {
      boolean enabled=false;for(int i=0;i<27;i++)enabled|=b[p+2372+i]!=0;if(!enabled)continue;
      for(int i=0;i<64;i++) {
        int q=p+320+i*32,id=b[q+26]&255;if(id==0)break;if((b[q+28]&2)!=0)continue;
        if(id==5&&broodWarUnit(u16(b,q+24)))return BROOD_WAR;
      }
    }
    Span settings=last.get("UNIx");
    if(settings!=null&&settings.n>=228)for(int i=0;i<228;i++)if(broodWarUnit(i)&&b[settings.p+i]==0)return BROOD_WAR;
    for(String tag:new String[]{"TECx","UPGx"}) {
      settings=last.get(tag);int begin=tag.equals("TECx")?24:46,end=tag.equals("TECx")?44:61;
      if(settings!=null&&settings.n>=end)for(int i=begin;i<end;i++)if(b[settings.p+i]==0)return BROOD_WAR;
    }
    settings=last.get("PUNI");
    if(settings!=null&&settings.n>=5700)for(int player=0;player<12;player++)for(int i=0;i<228;i++)
      if(broodWarUnit(i)&&b[settings.p+2964+player*228+i]==0&&b[settings.p+player*228+i]!=0)return BROOD_WAR;
    for(String tag:new String[]{"PTEx","PUPx"}) {
      settings=last.get(tag);int n=tag.equals("PTEx")?44:61,begin=tag.equals("PTEx")?24:46;
      if(settings==null||settings.n<38*n)continue;
      for(int player=0;player<12;player++)for(int i=begin;i<n;i++) {
        boolean defaults=b[settings.p+26*n+player*n+i]!=0;
        int available=settings.p+(defaults?24*n:player*n)+i;
        int level=settings.p+(defaults?25*n:12*n+player*n)+i;
        if(b[level]!=0||!defaults&&b[available]!=0)return BROOD_WAR;
      }
    }
    return complete&&(version==59||version==63||version==64)?CLASSIC:UNKNOWN;
  }
  static void require(int classification,boolean expansion)throws IOException {
    if(!expansion&&classification!=CLASSIC)throw new IOException(classification==BROOD_WAR?NEED_BROOD_WAR:UNKNOWN_CLASSIC);
  }
}
