package org.openbw.androidtest;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.ByteBuffer;
import java.nio.charset.CharacterCodingException;
import org.openbw.androidtest.scrprovider.LobbyResolution201;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/** Direct-LAN framing and two-peer turn delivery for the observed SCR 1.23.10.13515 profile. */
final class ScrLanPeer200 {
  static final int RANDOM_RACE = 6;
  private ScrLanPeer200() {}
  private static void require(boolean value,String message) throws IOException {
    if(!value)throw new IOException(message);
  }
  private static int word(byte[] b,int at){return (b[at]&255)|(b[at+1]&255)<<8;}
  private static long dword(byte[] b,int at){return word(b,at)|(long)word(b,at+2)<<16;}
  private static void word(byte[] b,int at,int value){b[at]=(byte)value;b[at+1]=(byte)(value>>>8);}
  private static void dword(byte[] b,int at,long value){word(b,at,(int)value);word(b,at+2,(int)(value>>>16));}
  private static int sums(byte[] b,int offset){
    int first=0, second=0;
    for(int i=b.length-1;i>=offset;i--){first=(first+(b[i]&255))%255;second=(second+first)%255;}
    return (first<<8)|second;
  }

  static final class Packet {
    final int seq, ack, channel, subtype, player, flags;
    final byte[] payload;
    Packet(int seq,int ack,int channel,int subtype,int player,int flags,byte[] payload){
      this.seq=seq;this.ack=ack;this.channel=channel;this.subtype=subtype;this.player=player;this.flags=flags;
      this.payload=payload.clone();
    }
    static Packet parse(byte[] bytes) throws IOException {
      require(bytes.length>=12 && bytes.length<=512 && word(bytes,2)==bytes.length,"Invalid SCR provider size");
      require((bytes[8]&255)<=2 && sums(bytes,0)==0,"Invalid SCR provider header or checksum");
      return new Packet(word(bytes,4),word(bytes,6),bytes[8]&255,bytes[9]&255,bytes[10]&255,bytes[11]&255,
                        Arrays.copyOfRange(bytes,12,bytes.length));
    }
    byte[] encode() throws IOException {
      require(seq>=0 && seq<=65535 && ack>=0 && ack<=65535 && channel>=0 && channel<=2 && payload.length<=500
          && (subtype&~255)==0 && (player&~255)==0 && (flags&~255)==0,"Invalid outgoing provider fields");
      byte[] b=new byte[payload.length+12];word(b,2,b.length);word(b,4,seq);word(b,6,ack);
      b[8]=(byte)channel;b[9]=(byte)subtype;b[10]=(byte)player;b[11]=(byte)flags;
      System.arraycopy(payload,0,b,12,payload.length);
      int sum=sums(b,2),a=sum>>>8,high=255-(a+(sum&255))%255;
      word(b,0,255-(a+high)%255 | high<<8);
      return b;
    }
  }

  /** Ordinary direct Battle.net GameProxy messages. The sender owns the per-session tag key. */
  static final class Proxy {
    private final Object[] fields;
    private Proxy(Object[] fields){this.fields=fields;}
    private long scalar(int n,long fallback){return fields[n] instanceof Long?(Long)fields[n]:fallback;}
    private byte[] bytes(int n){return fields[n] instanceof byte[]?(byte[])fields[n]:null;}
    private static long var(byte[] data,int[] pos) throws IOException {
      long out=0;
      for(int shift=0;shift<=63;shift+=7){
        require(pos[0]<data.length,"Truncated SCR integer");
        int v=data[pos[0]++]&255;require(shift<63||v<=1,"SCR integer overflow");
        out|=(long)(v&127)<<shift;if(v<128)return out;
      }
      throw new IOException("Invalid SCR integer");
    }
    static Proxy parse(byte[] data) throws IOException {
      require(data.length<=2048,"Large SCR datagram");
      Object[] values=new Object[13];int[] pos={0};
      while(pos[0]<data.length){
        long tag=var(data,pos);int n=(int)(tag>>>3),wire=(int)(tag&7);
        require(tag>0 && tag<104 && n>0 && values[n]==null,"Unsupported SCR field");
        long v=var(data,pos);
        if(wire==0)values[n]=v;
        else{
          require(wire==2 && v>=0 && v<=data.length-pos[0],"Invalid SCR bytes field");
          values[n]=Arrays.copyOfRange(data,pos[0],pos[0]+(int)v);pos[0]+=(int)v;
        }
      }
      return new Proxy(values);
    }
    private static void var(ByteArrayOutputStream out,long value){
      while((value&~127L)!=0){out.write((int)(value&127)|128);value>>>=7;}
      out.write((int)value);
    }
    private static void number(ByteArrayOutputStream o,int n,long v){var(o,n<<3);var(o,v);}
    private static void bytes(ByteArrayOutputStream o,int n,byte[] b){var(o,n<<3|2);var(o,b.length);o.write(b,0,b.length);}
    static long tag(byte[] bytes,long peerKey){
      long hash=0;
      for(byte b:bytes){
        hash^=b&255;
        for(int j=0;j<8;j++)hash=(hash>>>1)^((hash&1)!=0?0x95ac9329ac4bc9b5L:0L);
      }
      return hash^peerKey;
    }
    Packet packet() throws IOException {
      require(scalar(1,1)==1 && scalar(12,1)==1,"Expected a direct provider datagram");
      byte[] service=bytes(2);
      require(service!=null && service.length>=16 && service.length<=516 && dword(service,0)==0,"Unsupported service payload");
      return Packet.parse(Arrays.copyOfRange(service,4,service.length));
    }
    // Verifies known test/reference sender context. Ordinary peers do not exchange a shared signing key.
    boolean matchesKnownSenderTag(long key){byte[] service=bytes(2);return service!=null && fields[5] instanceof Long && scalar(5,0)==tag(service,key);}
    long timestamp(){return scalar(9,0);}
    boolean isProbeAnswer(){return scalar(12,1)==9;}
    static byte[] destination(byte[] ipv4,int port) throws IOException {
      require(ipv4.length==4 && port>0 && port<=65535,"Invalid direct IPv4 route");
      ByteArrayOutputStream route=new ByteArrayOutputStream();
      number(route,6,dword(ipv4,0));number(route,7,port);
      return route.toByteArray();
    }
    static byte[] data(Packet packet,long key,long timestamp,byte[] address) throws IOException{
      byte[] inner=packet.encode(), service=new byte[inner.length+4];System.arraycopy(inner,0,service,4,inner.length);
      ByteArrayOutputStream out=new ByteArrayOutputStream();
      number(out,1,1);bytes(out,2,service);long hash=tag(service,key);if(hash!=0)number(out,5,hash);
      if(timestamp!=0)number(out,9,timestamp);bytes(out,11,address);return out.toByteArray();
    }
    byte[] address(){byte[] b=bytes(11);return b==null?new byte[0]:b.clone();}
    byte[] answerDirectProbe() throws IOException {
      require(scalar(1,1)==1 && fields[9]!=null && bytes(11)!=null,"Invalid SCR probe");
      Proxy route=parse(bytes(11));require(route.scalar(5,0)==0 && route.fields[6] instanceof Long
          && route.fields[7] instanceof Long,"Only direct IPv4 routes supported");
      ByteArrayOutputStream address=new ByteArrayOutputStream();
      number(address,5,0);number(address,6,route.scalar(6,0));number(address,7,route.scalar(7,0));
      ByteArrayOutputStream reply=new ByteArrayOutputStream();
      number(reply,1,1);number(reply,3,scalar(3,0));number(reply,4,scalar(4,0));number(reply,9,timestamp());
      bytes(reply,11,address.toByteArray());number(reply,12,9);return reply.toByteArray();
    }
  }

  static final class Join {
    private final byte[] nickname;
    private int phase;
    Join(String localNickname) throws IOException {
      nickname=localNickname.getBytes(StandardCharsets.UTF_8);
      require(nickname.length>0 && nickname.length<=24 && localNickname.indexOf(0)<0,"Invalid local player name");
    }
    Packet request() throws IOException {
      require(phase==0,"Join already started");phase=1;
      return new Packet(0,1,0,1,255,0,new byte[]{1,0,0,0});
    }
    static Packet accept(Packet request) throws IOException {
      require(request.channel==0 && request.subtype==1 && request.player==255
          && Arrays.equals(request.payload,new byte[]{1,0,0,0}),"Unknown join request");
      return new Packet(1,(request.seq+1)&65535,0,2,0,0,new byte[]{1,0,0,0});
    }
    Packet[] confirm(Packet accepted) throws IOException {
      require(phase==1 && accepted.channel==0 && accepted.subtype==2 && accepted.player==0
          && Arrays.equals(accepted.payload,new byte[]{1,0,0,0}),"Unexpected join response");
      phase=2;int ack=(accepted.seq+1)&65535;
      return new Packet[]{new Packet(1,ack,0,3,255,0,new byte[]{1,0,0,0}),
          new Packet(2,ack,0,7,255,0,Arrays.copyOf(nickname,nickname.length+3))};
    }
  }

  static byte[] matchingMapStatus(byte[] offer,long localBytes,long localChecksum) throws IOException {
    require(offer.length>=15 && offer[0]==0x4f && word(offer,1)==offer.length-3 && offer[3]==1
        && offer[offer.length-1]==0 && dword(offer,5)==localBytes && dword(offer,9)==localChecksum,"Local map does not match SCR offer");
    byte[] answer={0x4f,8,0,0,offer[4],0,1,0,0,0,0};dword(answer,7,localBytes);return answer;
  }

  static final class LobbySeat {
    final int slot,peer,type,race,color,team,downloadPercent;
    final boolean local,host,mapReady,colorLocked;
    final String name;
    LobbySeat(int slot,int peer,int type,int race,int color,int team,int percent,String name,int localPeer,boolean colorLocked) {
      this.colorLocked=colorLocked;
      this.slot=slot;this.peer=peer;this.type=type;this.race=race;this.color=color;this.team=team;
      this.downloadPercent=percent;this.name=name;local=peer>=0 && peer==localPeer;host=peer==0;
      mapReady=host || percent==100;
    }
  }

  /** A new copy of the eight physical lobby rows. Resolved game slots may differ after the host starts. */
  static final class LobbyView {
    final int localPeer,localSlot,countdownSeconds,tileset;
    final LobbySeat[] seats;
    boolean canPickColor(int slot) {
      return slot>=0 && slot<seats.length && slot==localSlot && countdownSeconds<0 && !seats[slot].colorLocked;
    }
    boolean colorAvailable(int slot,int color) {
      if(!canPickColor(slot) || color<0 || color>LobbyResolution201.COLOR_NONE)return false;
      if(color==LobbyResolution201.COLOR_NONE)return true;
      if(!LobbyResolution201.mapAllowsPlayerColor(tileset,color))return false;
      for(LobbySeat seat:seats){
        if(seat.slot!=slot && (seat.type==1||seat.type==2||seat.type==5||seat.type==6)
            && LobbyResolution201.playerColorsConflict(color,seat.color))return false;
      }
      return true;
    }
    byte[] colorRequest(int slot,int color) {
      return colorAvailable(slot,color)?new byte[]{0x67,(byte)slot,(byte)color}:null;
    }
    LobbyView(int localPeer,int countdownSeconds,LobbySeat[] seats,int tileset) {
      this.tileset=tileset;
      this.localPeer=localPeer;this.countdownSeconds=countdownSeconds;this.seats=seats;
      int found=-1;
      for(LobbySeat seat:seats)if(seat.local)found=seat.slot;
      localSlot=found;
    }
  }

  /** Lobby and game chat use the reliable message channel, with distinct headers and UTF-8 bounds. */
  static final class ChatSend {
    final int target;
    final byte[] packet;
    ChatSend(int target,byte[] packet){this.target=target;this.packet=packet;}
  }

  static ChatSend addressedChat(boolean game,String line,int local,int lastSender,int[] slots,String[] names) {
    if(line==null)return null;
    String stripped=line.trim();
    int boundary=0;
    while(boundary<stripped.length() && !Character.isWhitespace(stripped.charAt(boundary)))boundary++;
    String command=stripped.substring(0,boundary);
    boolean to=command.equalsIgnoreCase("/w") || command.equalsIgnoreCase("/whisper");
    boolean reply=command.equalsIgnoreCase("/r") || command.equalsIgnoreCase("/reply");
    int target=game?-2:-1;
    String body=line;
    if(to || reply){
      if(!game || slots==null)return null;
      body=stripped.substring(boundary).trim();
      target=lastSender;
      if(to){
        target=-1;
        if(body.length()>2 && body.charAt(0)>='1' && body.charAt(0)<='8' && body.charAt(1)==' '){
          int slot=body.charAt(0)-'1';
          for(int peer=0;peer<slots.length;peer++)if(slots[peer]==slot)target=peer;
          body=body.substring(2).trim();
        }else{
          int best=-1;
          for(int peer=0;peer<slots.length;peer++){
            String name=names[peer];
            if(slots[peer]<0 || name==null || name.isEmpty() || name.length()<best || body.length()<name.length())continue;
            if((body.length()!=name.length() && body.charAt(name.length())!=' ') || !body.regionMatches(true,0,name,0,name.length()))continue;
            target=name.length()==best?-1:peer;
            best=name.length();
          }
          if(best<0)return null;
          body=body.substring(best).trim();
        }
      }
      if(target<0 || target>=slots.length || slots[target]<0 || target==local)return null;
    }
    byte[] packet=chatPacket(game,body);
    if(packet==null)return null;
    if(target>=0)packet[0]=1;
    return new ChatSend(target,packet);
  }

  static byte[] chatPacket(boolean inGame,String text) {
    if(text==null || text.isEmpty() || text.length()>(inGame?80:119))return null;
    for(int i=0;i<text.length();i++)if(Character.isISOControl(text.charAt(i)))return null;
    byte[] utf=text.getBytes(StandardCharsets.UTF_8);
    if(utf.length>(inGame?80:119))return null;
    int start=inGame?2:1;
    byte[] packet=new byte[start+utf.length+1];
    if(!inGame)packet[0]=0x4c;
    System.arraycopy(utf,0,packet,start,utf.length);
    return packet;
  }

  static String chatText(boolean inGame,byte[] packet) {
    int start=inGame?2:1;
    if(packet.length<=start+1 || (inGame ? packet[0]!=0 && packet[0]!=1 : packet[0]!=0x4c))return null;
    int end=start,limit=Math.min(packet.length,start+(inGame?80:119)+1);
    while(end<limit && packet[end]!=0)++end;
    if(end==start || end==limit)return null;
    try {
      String text=StandardCharsets.UTF_8.newDecoder().decode(ByteBuffer.wrap(packet,start,end-start)).toString();
      for(int i=0;i<text.length();i++)if(Character.isISOControl(text.charAt(i)))return null;
      return text;
    } catch(CharacterCodingException invalid) {return null;}
  }

  static final class RoomSetup {
    int width, height, assigned=-1;
    long mapBytes=-1, mapChecksum=-1, seed=-1;
    int seedTurn=-1;
    String mapName="";
    boolean countdown,mapConfirmed;
    final int[][] slots=new int[8][];
    final int[] download=new int[8];
    boolean rosterChanged=true;
    private byte[] settings;
    private final byte[] lobbyData=new byte[153];
    RoomSetup(){
      Arrays.fill(download,-1);
      Arrays.fill(lobbyData,17,25,(byte)LobbyResolution201.COLOR_NONE);
    }
    int slotFor(int peer){
      if(peer<0 || peer>=8)return -1;
      for(int i=0;i<slots.length;i++)if(slots[i]!=null && slots[i][1]==2 && slots[i][0]==peer)return i;
      return -1;
    }
    void left(int peer){
      if(peer<0 || peer>=8)return;
      int i=slotFor(peer);
      if(i>=0)slots[i]=new int[]{255,settings==null ? 6 : settings[7+i]&255,slots[i][2],slots[i][3]};
      download[peer]=-1;rosterChanged=true;
    }
    void progress(int peer,int percent){
      if(peer>=0 && peer<8 && download[peer]!=percent){
        download[peer]=percent;rosterChanged=true;
      }
    }
    LobbyView snapshot(int local,int seconds,String[] names){
      LobbySeat[] seats=new LobbySeat[slots.length];
      for(int i=0;i<slots.length;i++){
        int[] s=slots[i];int type=s==null?0:s[1];
        int peer=type==2 && s[0]<8?s[0]:-1;
        seats[i]=new LobbySeat(i,peer,type,s==null?7:s[2],lobbyData[17+i]&255,s==null?0:s[3],
          peer<0?-1:download[peer],peer>=0 && names[peer]!=null?names[peer]:"",local,lobbyData[9+i]!=0);
      }
      return new LobbyView(local,seconds,seats,settings==null?0:word(settings,1)&7);
    }
    void message(boolean fromHost,byte[] p) throws IOException{
      require(p.length>0,"Empty room update");
      if(fromHost && p[0]==0x4a){
        require(p.length==63 && word(p,1)<8,"Invalid PC map settings");width=word(p,3);height=word(p,5);settings=p.clone();
      }else if(fromHost && p[0]==0x49){
        require(p.length==5 && dword(p,1)<8,"Invalid local player assignment");assigned=(int)dword(p,1);
      }else if(p[0]==0x4f){
        require(p.length>=5 && word(p,1)==p.length-3,"Invalid map update");
        if(fromHost && p[3]==1){
          require(p.length>=15 && p[p.length-1]==0,"Invalid map announcement");
          mapBytes=dword(p,5);mapChecksum=dword(p,9);mapName=new String(p,13,p.length-14,StandardCharsets.UTF_8);
          mapConfirmed=false;
        }else if(!fromHost && p[3]==0 && p.length==11 && p[6]==1){
          mapConfirmed=dword(p,7)==mapBytes;
        }
      }
    }
    void hostTurn(int number,byte[] p) throws IOException{
      if(p.length==1 && p[0]==0x3c){countdown=true;return;}
      if(p.length==6 && p[0]==0x3e){
        int index=p[1]&255;require(index<8,"Invalid lobby slot");
        int[] next={p[2]&255,p[3]&255,p[4]&255,p[5]&255};
        if(!Arrays.equals(slots[index],next)){slots[index]=next;rosterChanged=true;}
      }else if(p.length==154 && p[0]==0x69){
        System.arraycopy(p,1,lobbyData,0,lobbyData.length);rosterChanged=true;
      }else if(p.length==3 && p[0]==0x68 && (p[1]&255)<8){
        int index=17+(p[1]&255);
        if(lobbyData[index]!=p[2]){lobbyData[index]=p[2];rosterChanged=true;}
      }else if(p.length>0 && p[0]==0x48){
        require(p.length==13 && countdown && (seed<0||seed==dword(p,1)),"Invalid game seed");
        seed=dword(p,1);seedTurn=number;
      }
    }
    LobbyResolution201.Result resolve(byte[] options) throws IOException {
      require(settings!=null && options.length==32 && seed>=0,"The PC lobby has incomplete game settings.");
      LobbyResolution201.Table table=new LobbyResolution201.Table();
      table.tileset=word(settings,1);
      for(int i=0;i<12;i++){
        table.templateType[i]=settings[7+i]&255;
        table.templateRace[i]=settings[19+i]&255;
        table.savedType[i]=settings[31+i]&255;
        if(i>=8)continue;
        int[] slot=slots[i];
        if(slot!=null){
          table.playerId[i]=slot[0]==255 ? -1 : slot[0];
          table.type[i]=slot[1];table.race[i]=slot[2];table.team[i]=slot[3];
        }
        table.templateTeam[i]=settings[43+i]&255;
        table.selectableRace[i]=settings[55+i]!=0;
        table.colorKept[i]=lobbyData[1+i]!=0;
        table.colorLock[i]=lobbyData[9+i]!=0;
        table.lobbyColor[i]=lobbyData[17+i]&255;
        if(table.colorKept[i]){
          int rgb=0;
          for(int channel=0;channel<3;channel++){
            float value=Float.intBitsToFloat((int)dword(lobbyData,25+i*16+channel*4));
            rgb=rgb<<8 | (int)(Math.max(0f,Math.min(1f,value))*255);
          }
          table.mapColor[i]=rgb;
        }
      }
      for(int i=0;i<4;i++)table.forceFlags[i]=settings[51+i]&255;
      table.customColorFlag=lobbyData[0]!=0;
      LobbyResolution201.Options rules=new LobbyResolution201.Options(true,false,options[16]&255,options[13]!=0,options[18]!=0);
      return LobbyResolution201.resolve(table,rules,(int)seed);
    }
  }

  static byte[] gameTurn(byte[] sync,int[] retailSelection) throws IOException {
    require(sync.length==7 && sync[0]==0x37 && retailSelection.length<=12,"Invalid SCR turn input");
    if(retailSelection.length==0)return sync.clone();
    byte[] turn=Arrays.copyOf(sync,9+4*retailSelection.length);
    turn[7]=0x63;turn[8]=(byte)retailSelection.length;
    for(int i=0;i<retailSelection.length;i++){
      require(retailSelection[i]!=0,"Missing retail unit tag");dword(turn,9+4*i,retailSelection[i]);
    }
    return turn;
  }

  static final class Turns {
    private int next;
    private final Map<Integer,byte[][]> pending=new HashMap<>();
    Turns(int first){next=first&65535;}
    int next(){return next;}
    List<byte[][]> receive(int player,int number,byte[] payload) throws IOException {
      require(player>=0 && player<2 && (number&~65535)==0 && payload.length<=500,"Invalid SCR peer turn");
      List<byte[][]> completed=new ArrayList<>();int distance=(number-next)&65535;
      if(distance>=32768)return completed;
      require(distance<64,"SCR peer turn is too far ahead");
      byte[][] pair=pending.get(number);
      if(pair==null){pair=new byte[2][];pending.put(number,pair);}
      require(pair[player]==null||Arrays.equals(pair[player],payload),"Conflicting SCR peer turn");
      pair[player]=payload.clone();
      while((pair=pending.get(next))!=null && pair[0]!=null && pair[1]!=null){
        completed.add(pair);pending.remove(next);next=(next+1)&65535;
      }
      return completed;
    }
  }
}
