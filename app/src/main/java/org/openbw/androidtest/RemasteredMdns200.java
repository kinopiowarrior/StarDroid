package org.openbw.androidtest;

import java.io.ByteArrayOutputStream;
import java.io.DataOutputStream;
import java.io.EOFException;
import java.io.IOException;
import java.net.InetAddress;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** Browses the Remastered game subtype and its Blizzard type-66 metadata. */
final class RemasteredMdns200 {
    static final String SERVICE = "_blizzard._udp.local";
    static final String SUBTYPE = "_sexpe9._sub." + SERVICE;
    static final int PORT = 5353, MAX_PACKET = 8192;
    static final long LEASE_MS = 60000;
    private static final int PTR = 12, SRV = 33, BLIZZARD = 66;
    private final Map<String, Entry> entries = new LinkedHashMap<>();

    static final class Room {
        final String id, name, map, hostName, mapFile, mapMd5;
        final int sdkType, subtype, speed, turnRate, closedSlots, computers, observers;
        final long mapFileSize, mapCrc, saveGameId, flags, sdkFlags;
        final boolean proxy, replay;
        final int players, limit, port;
        final InetAddress host;
        Room(String key, Metadata data, InetAddress source, int servicePort) {
            id=key; hostName=data.hostName; mapFile=data.mapFile; mapMd5=data.mapMd5;
            sdkType=data.sdkType; subtype=data.subtype; speed=data.speed; turnRate=data.turnRate;
            mapFileSize=data.mapFileSize; mapCrc=data.mapCrc; saveGameId=data.saveGameId;
            closedSlots=data.closedSlots; computers=data.computers; observers=data.observers; flags=data.flags; sdkFlags=data.sdkFlags; proxy=data.proxy; replay=data.replay;
            name=data.name; map=data.map; players=data.players; limit=data.limit; host=source; port=servicePort;
        }
        boolean sameAdvertisement(Room other){
            return title().equals(other.title()) && hostName.equals(other.hostName) && port==other.port &&
                mapFile.equals(other.mapFile) && mapMd5.equals(other.mapMd5) && mapFileSize==other.mapFileSize &&
                mapCrc==other.mapCrc && sdkType==other.sdkType && subtype==other.subtype && speed==other.speed &&
                turnRate==other.turnRate && saveGameId==other.saveGameId && closedSlots==other.closedSlots &&
                computers==other.computers && observers==other.observers && flags==other.flags && sdkFlags==other.sdkFlags && proxy==other.proxy && replay==other.replay;
        }
        String title(){return name + (name.equals(map) ? "" : " · "+map) + " · "+players+"/"+limit;}
    }

    private static final class Metadata {
        String name="", map="", hostName="", mapFile="", mapMd5="";
        int sdkType=-1,subtype=-1,speed=-1,turnRate=-1,closedSlots=-1,computers=-1,observers=-1;
        long mapFileSize=-1,mapCrc=-1,saveGameId=-1,flags=-1,sdkFlags=-1;
        // Missing or unrecognized booleans are ineligible for a direct new game.
        boolean proxy=true,replay=true;
        int players=-1, limit=-1;
    }
    private static final class Entry {
        final InetAddress source;
        final String wireName;
        long pointerUntil, dataUntil, serviceUntil;
        Metadata data;
        int port;
        Entry(InetAddress source, String name) {this.source=source; wireName=name;}
    }
    private static final class Record {
        String instance;
        int type, port;
        long ttl;
        Metadata data;
    }

    // Names are kept as ISO-8859-1 octets with length prefixes. A literal dot in an instance
    // never becomes a DNS separator, and case folding is limited to DNS's ASCII letters.
    static String dnsName(String dotted) {
        StringBuilder out=new StringBuilder();
        for(String label:dotted.split("\\."))out.append((char)label.length()).append(label);
        return out.toString();
    }
    private static final String GAME_SUFFIX=dnsName(SERVICE), GAME_QUERY=dnsName(SUBTYPE);
    private static boolean gameName(String name) {
        return !name.isEmpty() && name.length()==1+name.charAt(0)+GAME_SUFFIX.length()
            && name.endsWith(GAME_SUFFIX) && !name.substring(1,1+name.charAt(0)).startsWith("pnm:");
    }
    static boolean isRoomId(String id) {return id!=null && id.startsWith("scr:");}

    byte[] query(long now)throws IOException {
        List<String> missing=new ArrayList<>();
        for(Entry e:entries.values())
            if(e.pointerUntil>now && (e.dataUntil<=now || e.serviceUntil<=now) && missing.size()<4)missing.add(e.wireName);
        ByteArrayOutputStream bytes=new ByteArrayOutputStream();
        DataOutputStream out=new DataOutputStream(bytes);
        out.writeInt(0);out.writeShort(1+missing.size()*2);out.writeInt(0);out.writeShort(0);
        question(out,GAME_QUERY,PTR);
        for(String name:missing){question(out,name,BLIZZARD);question(out,name,SRV);}
        return bytes.toByteArray();
    }
    private static void question(DataOutputStream out,String name,int type)throws IOException {
        out.write(name.getBytes(StandardCharsets.ISO_8859_1));out.writeByte(0);out.writeShort(type);out.writeShort(1);
    }

    void receive(byte[] bytes,int length,InetAddress from,long now)throws IOException {
        if(length<12 || length>MAX_PACKET || length>bytes.length)throw new IOException("Invalid DNS length");
        Reader p=new Reader(bytes,0,length);
        p.u16();int flags=p.u16();
        if((flags&0xfb0f)!=0x8000)return; // plain, complete, successful response
        int questions=p.u16(), count=p.u16()+p.u16()+p.u16();
        if(questions>64 || count>192)throw new IOException("DNS record limit");
        for(int i=0;i<questions;i++){p.name();p.skip(4);}
        List<Record> records=new ArrayList<>();
        for(int i=0;i<count;i++){
            String owner=p.name();int type=p.u16(),rrClass=p.u16()&0x7fff;
            long ttl=((long)p.u16()<<16)|p.u16();
            Reader data=p.slice(p.u16());
            if(rrClass!=1)continue;
            Record r=new Record();r.type=type;r.ttl=ttl;
            if(type==PTR && owner.equals(GAME_QUERY)) {
                r.instance=data.name(); if(data.pos!=data.end || !gameName(r.instance))continue;
            } else if(gameName(owner) && (type==BLIZZARD || type==SRV)) {
                r.instance=owner;
                if(type==SRV && ttl>0) {
                    data.skip(4);r.port=data.u8() | (data.u8()<<8);
                    data.name();if(r.port==0 || data.pos!=data.end)continue;
                }
                if(type==BLIZZARD && ttl>0){
                    try{r.data=metadata(data);}catch(IOException otherMetadata){continue;}
                }
            } else continue;
            records.add(r);
        }
        if(p.pos!=length)throw new IOException("Unparsed DNS bytes");
        expire(now);
        for(Record r:records){
            String id="scr:"+from.getHostAddress()+"/"+r.instance;
            Entry e=entries.get(id);
            if(e==null){
                if(r.ttl==0 || entries.size()>=32)continue;
                e=new Entry(from,r.instance);entries.put(id,e);
            }
            long until=now+Math.min(LEASE_MS,r.ttl*1000L);
            if(r.type==PTR) {
                if(r.ttl==0){entries.remove(id);continue;}e.pointerUntil=until;
            } else if(r.type==BLIZZARD){e.data=r.data;e.dataUntil=until;}
            else {e.port=r.port;e.serviceUntil=until;}
        }
    }
    Map<String,Room> rooms(long now) {
        expire(now);
        Map<String,Room> result=new LinkedHashMap<>();
        for(Map.Entry<String,Entry> item:entries.entrySet()){
            Entry e=item.getValue();
            if(e.pointerUntil>now && e.dataUntil>now && e.serviceUntil>now && e.data!=null)
                result.put(item.getKey(),new Room(item.getKey(),e.data,e.source,e.port));
        }
        return result;
    }
    private void expire(long now){
        entries.values().removeIf(e->e.pointerUntil<=now && e.dataUntil<=now && e.serviceUntil<=now);
    }
    private static Metadata metadata(Reader data)throws IOException {
        Metadata result=new Metadata();
        for(int fields=0;data.pos<data.end;fields++){
            if(fields>=96)throw new IOException("Game field limit");
            int tag=data.varInt();
            if(tag!=26){data.skipField(tag);continue;}
            Reader attribute=data.bytes();
            String key=null,value=null;
            while(attribute.pos<attribute.end){
                int inner=attribute.varInt();
                if(inner==10)key=attribute.bytes().utf8(64);
                else if(inner==18)value=attribute.bytes().utf8(1024);
                else attribute.skipField(inner);
            }
            if(key==null || value==null)continue;
            switch(key){
                case "_name": result.name=display(value);break;
                case "host_name": result.hostName=display(value);break;
                case "map_file_name": result.mapFile=display(value);break;
                case "map_md5": if(value.matches("[0-9A-Fa-f]{32}"))result.mapMd5=value.toUpperCase(java.util.Locale.ROOT);break;
                case "_type": result.sdkType=(int)number(value,255);break;
                case "_subtype": result.subtype=(int)number(value,65535);break;
                case "game_speed": result.speed=(int)number(value,6);break;
                case "net_turn_rate": result.turnRate=(int)number(value,255);break;
                case "observers_current": result.observers=(int)number(value,4);break;
                case "flags": result.flags=number(value,0xffffffffL);break;
                case "_flags": result.sdkFlags=number(value,0xffffffffL);break;
                case "players_ai": result.computers=(int)number(value,8);break;
                case "closed_slots": result.closedSlots=(int)number(value,12);break;
                case "save_game_id": result.saveGameId=number(value,0xffffffffL);break;
                case "map_file_size": result.mapFileSize=number(value,0xffffffffL);break;
                case "map_crc": result.mapCrc=number(value,0xffffffffL);break;
                case "proxy": result.proxy=!"false".equals(value);break;
                case "is_replay": result.replay=!"false".equals(value);break;
                case "map_name": result.map=display(value);break;
                case "players_current": result.players=slots(value);break;
                case "players_max": result.limit=slots(value);break;
                default:break;
            }
        }
        if(result.name.isEmpty() || result.map.isEmpty() || result.players<1 || result.limit<result.players || result.limit>8)
            throw new IOException("Incomplete Remastered game");
        return result;
    }
    private static long number(String digits,long max){
        if(digits.isEmpty() || digits.length()>10)return -1;
        long n=0;
        for(int i=0;i<digits.length();i++){int d=digits.charAt(i)-'0';if(d<0 || d>9)return -1;n=n*10+d;}
        return n>max ? -1 : n;
    }
    private static int slots(String value){
        return value.length()==1 && value.charAt(0)>='0' && value.charAt(0)<='8' ? value.charAt(0)-'0' : -1;
    }
    private static String display(String text) {
        StringBuilder out=new StringBuilder();
        for(int i=0;i<text.length() && out.length()<96;){
            int cp=text.codePointAt(i);i+=Character.charCount(cp);
            if(!Character.isISOControl(cp) && Character.getType(cp)!=Character.FORMAT)out.appendCodePoint(cp);
        }
        return out.toString().trim();
    }
    private static final class Reader {
        final byte[] bytes;
        final int end,messageEnd;
        int pos;
        Reader(byte[] bytes,int start,int end){this(bytes,start,end,end);}
        Reader(byte[] b,int from,int to,int limit){bytes=b;pos=from;end=to;messageEnd=limit;}
        int u8()throws IOException{if(pos>=end)throw new EOFException();return bytes[pos++]&255;}
        int u16()throws IOException{return (u8()<<8)|u8();}
        void skip(int n)throws IOException{if(n<0 || n>end-pos)throw new EOFException();pos+=n;}
        Reader slice(int n)throws IOException{int from=pos;skip(n);return new Reader(bytes,from,pos,messageEnd);}
        String name()throws IOException{
            StringBuilder name=new StringBuilder();int at=pos,limit=end;boolean jumped=false;
            for(int hops=0;hops<96;hops++){
                if(at>=limit)break;
                int value=bytes[at++]&255;
                if(value==0){if(!jumped)pos=at;return name.toString();}
                if((value&0xc0)==0xc0){
                    if(at>=limit)break;int origin=at-1,target=((value&63)<<8)|(bytes[at++]&255);
                    if(target>=origin || target<12)break;
                    if(!jumped)pos=at;
                    jumped=true;at=target;limit=messageEnd;continue;
                }
                if(value>63 || value>limit-at || name.length()+1+value>254)break;
                name.append((char)value);
                for(int i=0;i<value;i++){int c=bytes[at++]&255;name.append((char)(c>='A'&&c<='Z'?c+32:c));}
            }
            throw new IOException("Invalid DNS name");
        }
        int varInt()throws IOException{
            int v=0;
            for(int shift=0;shift<=28;shift+=7){
                int b=u8();if(shift==28 && b>7)break;
                v|=(b&127)<<shift;if((b&128)==0)return v;
            }
            throw new IOException("Invalid game field");
        }
        Reader bytes()throws IOException{return slice(varInt());}
        String utf8(int limit)throws IOException{
            if(end-pos>limit)throw new IOException("Game text limit");
            String value=StandardCharsets.UTF_8.newDecoder().decode(ByteBuffer.wrap(bytes,pos,end-pos)).toString();
            pos=end;return value;
        }
        void skipField(int tag)throws IOException{
            if(tag<8)throw new IOException("Invalid game field");
            switch(tag&7){
                case 0:for(int i=0;i<10;i++)if((u8()&128)==0)return;break;
                case 1:skip(8);return;case 2:skip(varInt());return;case 5:skip(4);return;default:break;
            }
            throw new IOException("Invalid game field");
        }
    }
}
