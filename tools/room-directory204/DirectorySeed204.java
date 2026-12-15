package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.nio.file.*;
import java.nio.file.attribute.*;
import java.security.*;
import java.security.spec.*;
import java.util.*;

/** Run a directory on a UDP endpoint you operate. It only speaks the StarDroid directory protocol. */
public final class DirectorySeed204 {
    private static KeyPair key(Path path)throws Exception{
        if(!Files.exists(path)){
            KeyPairGenerator gen=KeyPairGenerator.getInstance("EC");gen.initialize(new ECGenParameterSpec("secp256r1"));KeyPair result=gen.generateKeyPair();
            Path temporary;
            if(FileSystems.getDefault().supportedFileAttributeViews().contains("posix"))
                temporary=Files.createTempFile(path.toAbsolutePath().getParent(),".stardroid-seed-",null,PosixFilePermissions.asFileAttribute(PosixFilePermissions.fromString("rw-------")));
            else temporary=Files.createTempFile(path.toAbsolutePath().getParent(),".stardroid-seed-",null);
            try{
                try(DataOutputStream out=new DataOutputStream(Files.newOutputStream(temporary))){
                    for(byte[] bytes:new byte[][]{result.getPublic().getEncoded(),result.getPrivate().getEncoded()}){out.writeShort(bytes.length);out.write(bytes);}
                }
                // Link is atomic and cannot replace another live seed's identity.
                try{Files.createLink(path,temporary);}catch(FileAlreadyExistsException existing){}
            }finally{Files.deleteIfExists(temporary);}
        }
        try(DataInputStream d=new DataInputStream(Files.newInputStream(path))){
            KeyFactory factory=KeyFactory.getInstance("EC");
            byte[] pk=field(d),sk=field(d);if(d.read()!=-1)throw new IOException("Invalid seed key file");
            return new KeyPair(factory.generatePublic(new X509EncodedKeySpec(pk)),factory.generatePrivate(new PKCS8EncodedKeySpec(sk)));
        }
    }
    private static byte[] field(DataInputStream d)throws IOException{
        int n=d.readUnsignedShort();if(n==0||n>256)throw new IOException("Invalid seed key");byte[] bytes=new byte[n];d.readFully(bytes);return bytes;
    }
    private static InetSocketAddress endpoint(String s)throws Exception{
        java.net.URI uri=new java.net.URI("udp://"+s);String host=uri.getHost();
        if(host==null||uri.getUserInfo()!=null||uri.getQuery()!=null||uri.getFragment()!=null||!uri.getPath().isEmpty())throw new IOException("Invalid neighboring seed address");
        InetSocketAddress result=new InetSocketAddress(InetAddress.getByName(host),uri.getPort()<0?Directory204.PORT:uri.getPort());
        if(!Directory204.valid(result))throw new IOException("Invalid neighboring seed endpoint");return result;
    }
    public static void main(String[] args)throws Exception{
        if(args.length<2||args.length>10)throw new IllegalArgumentException("Usage: DirectorySeed204 KEYFILE UDP_PORT [NEIGHBOR_HOST:PORT ...]");
        Path file=Paths.get(args[0]);int port=Integer.parseInt(args[1]);if(port<1||port>65535)throw new IllegalArgumentException("Invalid UDP port");
        List<InetSocketAddress> peers=new ArrayList<>();for(int i=2;i<args.length;i++)peers.add(endpoint(args[i]));
        Directory204 directory=new Directory204(key(file),RoomProtocol.BUILD,peers,true,false,new Directory204.Events(){
            public void found(String id,String label){}public void lost(String id){}public void interest(byte[] id,List<InetSocketAddress> candidates){}
        });
        try(DatagramSocket socket=new DatagramSocket(port)){
            socket.setSoTimeout(100);
            directory.attach((to,bytes)->socket.send(new DatagramPacket(bytes,bytes.length,to)),()->(InetSocketAddress)socket.getLocalSocketAddress());
            System.out.println("StarDroid directory listening on UDP "+port+"  "+Directory204.hex(directory.fingerprint()));
            byte[] bytes=new byte[1200];DatagramPacket packet=new DatagramPacket(bytes,bytes.length);
            while(!Thread.currentThread().isInterrupted()){
                long now=System.nanoTime()/1000000L;directory.tick(now);
                try{packet.setLength(bytes.length);socket.receive(packet);directory.receive((InetSocketAddress)packet.getSocketAddress(),Arrays.copyOf(bytes,packet.getLength()),now);}
                catch(SocketTimeoutException quiet){}
            }
        }
    }
}
