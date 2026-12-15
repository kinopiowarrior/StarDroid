package org.openbw.androidtest;
import java.io.*;
/** Every game message belongs to one lobby revision; old transfers cannot alter a new game. */
final class RoomProtocol {
  static final int MAX_OBSERVERS204=4, MAX_GUESTS204=7+MAX_OBSERVERS204;
  static final int BUILD = 258, MAX=16384, HEADER=26;
  static final int HELLO=1,CONFIG=2,MAP_CHUNK=3,MAP_ACK=4,MAP_READY=5,STATE_CHUNK=6,STATE_ACK=7,READY=8,
    COUNTDOWN=9,START=10,INPUT=11,PAUSE=12,PING=13,PONG=14,LEAVE=15,ERROR=16,CHAT=17,RACE=18,DEPART=19,SAVE=20,FINISH=21,COLOR=22,DROP_CLOCK=23,
    BRIEFING=24,BRIEFING_READY=25,BRIEFING_CANCEL=26,WHISPER=27,WHISPER_DELIVER=28,WHISPER_ACK=29,WHISPER_RESULT=30,ADMISSION_REJECT=31,ADMISSION_ACK=32,OBSERVERS204=33;
  static final byte[] EMPTY=new byte[0],LEAVE_INPUT={2,0,87,1};
  static final class Message {
    final int type,epoch,number;final long hash;final byte[] data;
    Message(int t,int e,int n,long h,byte[] b){type=t;epoch=e;number=n;hash=h;data=b;}
  }
  static byte[] pack(int t,int epoch,int number,long hash,byte[] b)throws IOException {
    if(t<HELLO||t>OBSERVERS204||epoch<0||b==null||b.length>MAX)throw new IOException("Invalid game message");
    ByteArrayOutputStream bytes=new ByteArrayOutputStream();DataOutputStream out=new DataOutputStream(bytes);
    out.writeInt(0x4f425752);out.writeByte(1);out.writeByte(t);out.writeInt(epoch);out.writeInt(number);out.writeLong(hash);out.writeInt(b.length);out.write(b);return bytes.toByteArray();
  }
  static Message read(byte[] b)throws IOException {
    if(b==null||b.length<HEADER||b.length>MAX+HEADER)throw new IOException("Invalid game packet size");
    DataInputStream in=new DataInputStream(new ByteArrayInputStream(b));
    if(in.readInt()!=0x4f425752||in.readUnsignedByte()!=1)throw new IOException("All devices need the same app version");
    int t=in.readUnsignedByte(),e=in.readInt(),n=in.readInt();long h=in.readLong();int size=in.readInt();
    if(t<HELLO||t>OBSERVERS204||e<0||size!=in.available())throw new IOException("Invalid game packet");
    byte[] data=new byte[size];in.readFully(data);return new Message(t,e,n,h,data);
  }
  static String chatLine(String s){if(s==null)return "";s=s.replaceAll("[\\p{Cntrl}]"," ").trim();return limitChat(s,246);}
  static String chat(String s){if(s==null)return "";s=s.replaceAll("[\\p{Cntrl}]"," ").trim();return limitChat(s,180);}
  private static String limitChat(String value,int maximum){
    if(value.length()<=maximum)return value;
    int end=maximum;
    if(Character.isHighSurrogate(value.charAt(end-1))&&Character.isLowSurrogate(value.charAt(end)))end--;
    return value.substring(0,end);
  }
}
