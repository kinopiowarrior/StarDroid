package org.openbw.androidtest;

import java.io.*;
import java.util.*;

/** Per-peer selective-repeat transport. Sequence numbers count fragments; RoomMatch receives whole original packets in order. */
final class InternetReliable204 {
    static final int MAX_PACKET=RoomProtocol.HEADER+RoomProtocol.MAX, FRAGMENT=720, WINDOW=32, MAX_PENDING=2048;
    private static final int DATA=1, ACK=2;
    interface Wire { void emit(byte[] plaintext)throws Exception; }
    interface Delivery {void packet(byte[] bytes)throws Exception;}
    private static final class Part {
        final byte[] bytes; long lastSent=-1;int transmissions;
        Part(byte[] b){bytes=b;}
    }
    final TreeMap<Integer,Part> outgoing=new TreeMap<>();
    private final TreeMap<Integer,byte[]> incoming=new TreeMap<>();
    private final Wire wire;
    private final Delivery delivery;
    private int allocated,firstUnsent,remoteNext,next,assembled,total,partsTaken;
    private byte[] building;
    private boolean ackDue;
    InternetReliable204(Wire wire,Delivery delivery){this.wire=wire;this.delivery=delivery;}
    void send(byte[] packet)throws IOException {
        int parts=(packet.length+FRAGMENT-1)/FRAGMENT;
        if(packet.length<1 || packet.length>MAX_PACKET || outgoing.size()+parts>MAX_PENDING || allocated>Integer.MAX_VALUE-64-parts)
            throw new IOException("Internet room send queue is full");
        for(int i=0;i<parts;i++){
            int size=Math.min(FRAGMENT,packet.length-i*FRAGMENT);
            ByteArrayOutputStream bytes=new ByteArrayOutputStream(size+3);
            DataOutputStream out=new DataOutputStream(bytes);
            out.writeShort(packet.length);out.writeByte(i);out.write(packet,i*FRAGMENT,size);
            outgoing.put(allocated++,new Part(bytes.toByteArray()));
        }
    }
    void receive(byte[] bytes)throws Exception {
        DataInputStream in=new DataInputStream(new ByteArrayInputStream(bytes));
        int type=in.readUnsignedByte(),ack=in.readInt(),mask=in.readInt();
        if(ack<0||ack>firstUnsent||type!=DATA&&type!=ACK)throw new IOException("Invalid room acknowledgement");
        remoteNext=Math.max(remoteNext,ack);
        outgoing.headMap(ack).clear();
        for(int i=0;i<WINDOW;i++)if((mask&(1<<i))!=0){
            long seq=(long)ack+i;
            if(seq>=firstUnsent)throw new IOException("Acknowledgement for unsent game data");
            outgoing.remove((int)seq);
        }
        if(type==ACK){if(in.available()!=0)throw new IOException("Trailing acknowledgement");return;}
        int seq=in.readInt(),length=in.readUnsignedShort(),index=in.readUnsignedByte();
        int expected=Math.min(FRAGMENT,length-index*FRAGMENT);
        if(seq<0 || length<1 || length>MAX_PACKET || expected<1 || in.available()!=expected)
            throw new IOException("Invalid game fragment");
        ackDue=true;
        if(seq<next || (long)seq-next>=WINDOW)return;
        byte[] part=Arrays.copyOfRange(bytes,13,bytes.length);
        byte[] previous=incoming.putIfAbsent(seq,part);
        if(previous!=null&&!Arrays.equals(previous,part))throw new IOException("Conflicting game fragment");
        while((part=incoming.remove(next))!=null){
            int size=((part[0]&255)<<8)|(part[1]&255),indexInPacket=part[2]&255;
            if(building==null){building=new byte[size];total=size;assembled=0;partsTaken=0;}
            if(size!=total||indexInPacket!=partsTaken++||part.length-3>total-assembled)
                throw new IOException("Room packet fragments disagree");
            System.arraycopy(part,3,building,assembled,part.length-3);assembled+=part.length-3;next++;
            if(assembled==total){byte[] complete=building;building=null;delivery.packet(complete);}
        }
    }
    void rebound(){for(Part p:outgoing.values())p.lastSent=-1;ackDue=true;}
    private void emit(int seq,Part part)throws Exception {
        ByteArrayOutputStream bytes=new ByteArrayOutputStream(FRAGMENT+16);
        DataOutputStream out=new DataOutputStream(bytes);out.writeByte(part==null?ACK:DATA);out.writeInt(next);
        int mask=0;for(int i:incoming.keySet())mask|=1<<(i-next);out.writeInt(mask);
        if(part!=null){out.writeInt(seq);out.write(part.bytes);}
        wire.emit(bytes.toByteArray());ackDue=false;
    }
    void tick(long now)throws Exception {
        int budget=16;
        for(Map.Entry<Integer,Part> e:outgoing.entrySet()){
            int seq=e.getKey();Part part=e.getValue();
            if((long)seq>=((long)remoteNext+WINDOW))break;
            long retry=Math.min(1200,150L<<Math.min(3,Math.max(0,part.transmissions-1)));
            if(part.lastSent<0||now-part.lastSent>=retry){
                emit(seq,part);part.lastSent=now;part.transmissions++;firstUnsent=Math.max(firstUnsent,seq+1);
                if(--budget==0)break;
            }
        }
        if(ackDue)emit(0,null);
    }
}
