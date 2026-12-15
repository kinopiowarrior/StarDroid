package org.openbw.androidtest;

import javax.crypto.KeyAgreement;
import javax.crypto.Mac;
import javax.crypto.spec.SecretKeySpec;
import java.io.*;
import java.net.*;
import java.nio.ByteBuffer;
import java.security.*;
import java.security.spec.*;
import java.util.*;

/** A room-only datagram relay shared by a playing helper and an operator's standalone server. */
final class GameRelay204 {
    static final int MAGIC=0x53445234, HELLO=1, COOKIE=2, ALLOC=3, ACCEPT=4, SEND=5, DELIVER=6, KEEP=7, ALIVE=8;
    static final int MAX_PACKET=1232, MAX_PAYLOAD=1000;
    private static final long LEASE=75000;
    private static final SecureRandom RNG=new SecureRandom();
    interface Wire { void send(InetSocketAddress address,byte[] bytes) throws IOException; }
    interface Policy { boolean allow(byte[] host,byte[] peer,byte[] target,InetSocketAddress source); }
    interface Delivery { void deliver(byte[] data) throws Exception; }
    interface Fields { void write(DataOutputStream out) throws IOException; }

    static byte[] make(int kind,Fields fields) throws IOException {
        ByteArrayOutputStream buffer=new ByteArrayOutputStream();
        DataOutputStream out=new DataOutputStream(buffer);
        out.writeInt(MAGIC);out.writeByte(kind);fields.write(out);return buffer.toByteArray();
    }
    static byte[] random(int n){byte[] b=new byte[n];RNG.nextBytes(b);return b;}
    static byte[] sha(byte[] b)throws GeneralSecurityException{return MessageDigest.getInstance("SHA-256").digest(b);}
    static byte[] mac(byte[] key,byte[] data)throws GeneralSecurityException{
        Mac m=Mac.getInstance("HmacSHA256");m.init(new SecretKeySpec(key,"HmacSHA256"));return m.doFinal(data);
    }
    static KeyPair key()throws GeneralSecurityException{
        KeyPairGenerator g=KeyPairGenerator.getInstance("EC");g.initialize(new ECGenParameterSpec("secp256r1"));return g.generateKeyPair();
    }
    static byte[] fp(KeyPair kp)throws GeneralSecurityException{return sha(kp.getPublic().getEncoded());}
    static PublicKey pub(byte[] encoded)throws GeneralSecurityException{
        PublicKey k=KeyFactory.getInstance("EC").generatePublic(new X509EncodedKeySpec(encoded));
        if(!(k instanceof java.security.interfaces.ECPublicKey) ||
           ((java.security.interfaces.ECPublicKey)k).getParams().getCurve().getField().getFieldSize()!=256)
            throw new InvalidKeyException("Unsupported relay curve");
        return k;
    }
    static byte[] sign(KeyPair pair,byte[] data)throws GeneralSecurityException{
        Signature s=Signature.getInstance("SHA256withECDSA");s.initSign(pair.getPrivate());s.update(data);return s.sign();
    }
    static boolean verify(PublicKey pub,byte[] raw,byte[] sig)throws GeneralSecurityException{
        Signature s=Signature.getInstance("SHA256withECDSA");s.initVerify(pub);s.update(raw);return s.verify(sig);
    }
    static byte[] fields(byte[] input,int n){return Arrays.copyOf(input,n);}
    static String hex(byte[] b){
        char[] chars=new char[2*b.length],digits="0123456789abcdef".toCharArray();
        for(int i=0;i<b.length;i++){chars[i*2]=digits[(b[i]&255)>>>4];chars[i*2+1]=digits[b[i]&15];}
        return new String(chars);
    }
    static byte[] unhex(String h){
        if(h==null||h.length()!=64)throw new IllegalArgumentException("Expected 64 hexadecimal digits");
        byte[] b=new byte[32];for(int i=0;i<b.length;i++){
            int a=Character.digit(h.charAt(i*2),16),c=Character.digit(h.charAt(i*2+1),16);
            if(a<0||c<0)throw new IllegalArgumentException("Invalid hexadecimal identity");b[i]=(byte)((a<<4)|c);
        }return b;
    }
    static boolean eq(byte[] a,byte[] b){return MessageDigest.isEqual(a,b);}
    static void blob(DataOutputStream out,byte[] b)throws IOException{out.writeByte(b.length);out.write(b);}
    static byte[] read(DataInputStream in,int n)throws IOException{
        if(n<0||n>MAX_PACKET||n>in.available())throw new EOFException();
        byte[] b=new byte[n];in.readFully(b);return b;
    }
    static byte[] blob(DataInputStream in,int maximum)throws IOException{
        int n=in.readUnsignedByte();if(n==0||n>maximum)throw new IOException("Invalid relay field");return read(in,n);
    }
    static byte[] join(byte[] a,byte[] b){
        byte[] out=Arrays.copyOf(a,a.length+b.length);System.arraycopy(b,0,out,a.length,b.length);return out;
    }
    static byte[] withSig(byte[] body,KeyPair signer)throws Exception{
        byte[] signature=sign(signer,body);return join(join(body,new byte[]{(byte)signature.length}),signature);
    }
    static boolean signature(DataInputStream in,PublicKey signer,byte[] wire)throws Exception {
        int length=wire.length-in.available();byte[] sig=blob(in,80);
        return in.available()==0&&verify(signer,fields(wire,length),sig);
    }
    static byte[] agreement(KeyPair ephemeral,PublicKey other,byte[] request,byte[] response)throws Exception{
        KeyAgreement e=KeyAgreement.getInstance("ECDH");e.init(ephemeral.getPrivate());e.doPhase(other,true);
        return mac(sha(join(sha(request),sha(response))),e.generateSecret());
    }
    static DataInputStream stream(byte[] data){return new DataInputStream(new ByteArrayInputStream(data));}
    static int kind(byte[] raw){
        return raw.length>=5&&raw.length<=MAX_PACKET&&ByteBuffer.wrap(raw).getInt()==MAGIC?raw[4]&255:0;
    }
    static byte[] packet(int type,byte[] id,long seq,byte[] payload,byte[] key)throws Exception{
        byte[] body=make(type,o->{o.write(id);o.writeLong(seq);o.write(payload);});
        return join(body,fields(mac(key,body),16));
    }
    static boolean checkPacket(byte[] wire,byte[] key)throws Exception{
        return wire.length>=4+1+16+8+16 && wire.length<=4+1+16+8+16+MAX_PAYLOAD &&
            eq(Arrays.copyOfRange(wire,wire.length-16,wire.length),fields(mac(key,fields(wire,wire.length-16)),16));
    }
    static final class Window {
        long max,bits;
        boolean accept(long seq){
            if(seq<=0)return false;
            if(seq>max){long step=seq-max;bits=(step<64?bits<<step:0)|1L;max=seq;return true;}
            long back=max-seq;if(back>=64||(bits&(1L<<back))!=0)return false;bits|=1L<<back;return true;
        }
    }
    static final class Budget{
        long boundary=Long.MIN_VALUE;int used;
        boolean take(long now,int amount,int limit){
            long sec=now/1000;if(boundary!=sec){boundary=sec;used=0;}
            if(amount>limit-used)return false;used+=amount;return true;
        }
    }
    static final class Lease {
        InetSocketAddress endpoint;byte[] id,key,accept,nonce;String pair,reverse;long seen,seq;
        final Window window=new Window();final Budget bytes=new Budget();
    }
    static final class Server{
        final KeyPair identity;final byte[] id,access,cookieSecret=random(32);final Wire wire;final Policy policy;
        final Map<String,Lease> pairs=new HashMap<>(),ids=new HashMap<>();
        final Budget replies=new Budget(),allocations=new Budget(),bytes=new Budget(),frames=new Budget();
        long forwarded;
        Server(KeyPair identity,byte[] access,Wire wire,Policy policy)throws Exception{
            this.identity=identity;this.access=access==null?null:access.clone();this.wire=wire;this.policy=policy;id=fp(identity);
        }
        private byte[] cookie(InetSocketAddress source,byte[] nonce,long bucket)throws Exception{
            ByteArrayOutputStream buffer=new ByteArrayOutputStream();DataOutputStream out=new DataOutputStream(buffer);
            out.write(source.getAddress().getAddress());out.writeShort(source.getPort());out.write(nonce);out.writeLong(bucket);
            return fields(mac(cookieSecret,buffer.toByteArray()),16);
        }
        void expire(long now){
            for(Iterator<Lease> it=pairs.values().iterator();it.hasNext();){
                Lease l=it.next();if(now-l.seen>=LEASE){it.remove();ids.remove(hex(l.id));}
            }
        }
        void clear(){pairs.clear();ids.clear();}
        void receive(InetSocketAddress src,byte[] data,long now)throws Exception{
            int kind=kind(data);if(src.getAddress()==null||!frames.take(now,1,4096))return;
            DataInputStream in=stream(data);in.skipBytes(5);
            if(kind==HELLO){
                if(data.length!=53||!eq(id,read(in,32))||!replies.take(now,1,128))return;
                byte[] nonce=read(in,16),proof=cookie(src,nonce,now/10000);
                wire.send(src,make(COOKIE,o->{o.write(nonce);o.write(proof);}));return;
            }
            if(kind==ALLOC){
                byte[] nonce=read(in,16),proof=read(in,16);
                if(!eq(proof,cookie(src,nonce,now/10000))&&!eq(proof,cookie(src,nonce,now/10000-1)))return;
                byte[] dest=read(in,32),host=read(in,32),target=read(in,32);
                byte[] encoded=blob(in,120),remoteEph=blob(in,120),from=sha(encoded);
                if(!eq(id,dest)||eq(from,target)||(!eq(host,from)&&!eq(host,target)))return;
                int content=data.length-in.available();
                byte[] permission=read(in,16);
                if(access!=null&&!eq(permission,fields(mac(access,fields(data,content)),16)))return;
                String base=hex(host)+"/",pair=base+hex(from)+"/"+hex(target),reverse=base+hex(target)+"/"+hex(from);
                Lease prior=pairs.get(pair);
                if(prior!=null&&eq(prior.nonce,nonce)&&src.equals(prior.endpoint)&&now-prior.seen<LEASE){
                    if(replies.take(now,1,128))wire.send(src,prior.accept);return;
                }
                if(!policy.allow(host,from,target,src) ||
                   (access==null&&!eq(from,host)&&!pairs.containsKey(reverse)) ||
                   !allocations.take(now,1,40)||!signature(in,pub(encoded),data))return;
                expire(now);
                if(prior==null&&pairs.size()>=96)return;
                int sameAddress=0;for(Lease l:pairs.values())if(src.getAddress().equals(l.endpoint.getAddress()))sameAddress++;
                if(prior==null&&sameAddress>=24)return;
                Lease l=new Lease();l.id=random(16);l.nonce=nonce;l.endpoint=src;l.seen=now;l.pair=pair;l.reverse=reverse;
                KeyPair ephemeral=key();
                byte[] ack=make(ACCEPT,o->{o.write(nonce);o.write(l.id);blob(o,identity.getPublic().getEncoded());blob(o,ephemeral.getPublic().getEncoded());o.write(shaIo(data));});
                l.key=agreement(ephemeral,pub(remoteEph),data,ack);l.accept=withSig(ack,identity);
                if(prior!=null)ids.remove(hex(prior.id));pairs.put(pair,l);ids.put(hex(l.id),l);wire.send(src,l.accept);return;
            }
            if(kind==SEND||kind==KEEP){
                byte[] lease=read(in,16);Lease l=ids.get(hex(lease));
                if(l==null||now-l.seen>=LEASE||!src.equals(l.endpoint)||!checkPacket(data,l.key))return;
                if(!l.window.accept(in.readLong()))return;l.seen=now;
                if(kind==KEEP){
                    if(data.length==45&&replies.take(now,1,128))wire.send(src,packet(ALIVE,l.id,++l.seq,new byte[0],l.key));
                    return;
                }
                if(data.length<=45)return;
                Lease to=pairs.get(l.reverse);if(to==null||now-to.seen>=LEASE)return;
                if(!l.bytes.take(now,data.length,160*1024)||!bytes.take(now,data.length,1536*1024))return;
                wire.send(to.endpoint,packet(DELIVER,to.id,++to.seq,read(in,in.available()-16),to.key));forwarded++;
            }
        }
    }
    private static byte[] shaIo(byte[] data)throws IOException{
        try{return sha(data);}catch(GeneralSecurityException e){throw new IOException(e);}
    }
    static final class Client {
        final InetSocketAddress relay;final byte[] server,access,host,target;final KeyPair identity;final Wire wire;
        KeyPair ephemeral;byte[] nonce,registration,lease,auth;long retryAt,helloAt,keepAt,seq,lastReply;
        Window received=new Window();
        Client(InetSocketAddress relay,byte[] server,byte[] access,byte[] host,byte[] target,KeyPair identity,Wire wire)throws Exception{
            this.relay=relay;this.server=server.clone();this.access=access==null?null:access.clone();
            this.host=host.clone();this.target=target.clone();this.identity=identity;this.wire=wire;reset();
        }
        void reset()throws Exception{
            ephemeral=key();nonce=random(16);registration=null;lease=null;auth=null;retryAt=0;helloAt=0;seq=0;received=new Window();
        }
        void tick(long now)throws Exception{
            if(lease!=null&&now-lastReply>=25000)reset();
            if(lease!=null){
                if(now>=keepAt){keepAt=now+8000;wire.send(relay,packet(KEEP,lease,++seq,new byte[0],auth));}
            }else if(now>=retryAt){
                retryAt=now+900;
                if(helloAt==0||now-helloAt>=8000){
                    if(helloAt!=0){nonce=random(16);ephemeral=key();}
                    helloAt=now;registration=null;
                    wire.send(relay,make(HELLO,o->{o.write(server);o.write(nonce);}));
                }else if(registration!=null)wire.send(relay,registration);
                else wire.send(relay,make(HELLO,o->{o.write(server);o.write(nonce);}));
            }
        }
        void send(byte[] data)throws Exception{
            if(lease!=null&&data.length>0&&data.length<=MAX_PAYLOAD)wire.send(relay,packet(SEND,lease,++seq,data,auth));
        }
        boolean receive(byte[] data,long now,Delivery listener)throws Exception{
            int k=kind(data);DataInputStream in=stream(data);in.skipBytes(5);
            if(k==COOKIE){
                if(data.length!=37||lease!=null||!eq(nonce,read(in,16)))return false;
                byte[] cookie=read(in,16);
                if(registration!=null){wire.send(relay,registration);return true;}
                byte[] body=make(ALLOC,o->{o.write(nonce);o.write(cookie);o.write(server);o.write(host);o.write(target);
                    blob(o,identity.getPublic().getEncoded());blob(o,ephemeral.getPublic().getEncoded());});
                byte[] proof=access==null?new byte[16]:fields(mac(access,body),16);
                registration=withSig(join(body,proof),identity);retryAt=now+900;wire.send(relay,registration);return true;
            }
            if(k==ACCEPT){
                if(lease!=null||registration==null||!eq(nonce,read(in,16)))return false;
                byte[] id=read(in,16),pub=blob(in,120),eph=blob(in,120),binding=read(in,32);
                int n=data.length-in.available();
                if(!eq(sha(pub),server)||!eq(sha(registration),binding)||!signature(in,pub(pub),data))return false;
                auth=agreement(ephemeral,pub(eph),registration,fields(data,n));lease=id;lastReply=now;keepAt=now+8000;return true;
            }
            if(k==DELIVER||k==ALIVE){
                if(lease==null||!eq(lease,read(in,16))||!checkPacket(data,auth)||!received.accept(in.readLong()))return false;
                lastReply=now;byte[] inner=read(in,in.available()-16);if(k==ALIVE)return inner.length==0;
                if(inner.length==0)return false;listener.deliver(inner);return true;
            }
            return false;
        }
    }
    private GameRelay204(){}
}
