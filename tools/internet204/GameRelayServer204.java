package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.nio.file.*;
import java.nio.file.attribute.PosixFilePermissions;
import java.security.*;
import java.security.spec.*;
import java.util.*;

/** Operator-run relay. Both directions require room-scoped allocations from enrolled clients. */
public final class GameRelayServer204 {
    private static final Base64.Encoder ENCODE=Base64.getEncoder();
    private static final Base64.Decoder DECODE=Base64.getDecoder();

    public static void main(String[] args)throws Exception {
        if(args.length==2&&args[0].equals("init")){
            Path path=Paths.get(args[1]);KeyPair pair=GameRelay204.key();byte[] access=GameRelay204.random(32);
            Files.createFile(path,PosixFilePermissions.asFileAttribute(PosixFilePermissions.fromString("rw-------")));
            Properties p=new Properties();p.setProperty("private",ENCODE.encodeToString(pair.getPrivate().getEncoded()));
            p.setProperty("public",ENCODE.encodeToString(pair.getPublic().getEncoded()));p.setProperty("access",GameRelay204.hex(access));
            try(OutputStream out=Files.newOutputStream(path)){p.store(out,"StarDroid game relay; keep private");}
            System.out.println("Private client credential (share with authorized players):");
            System.out.println(GameRelay204.hex(GameRelay204.fp(pair))+"."+GameRelay204.hex(access));return;
        }
        if(args.length!=4||!args[0].equals("serve"))throw new IllegalArgumentException(
            "Usage: GameRelayServer204 init NEW_PRIVATE_FILE | serve PRIVATE_FILE BIND_ADDRESS UDP_PORT");
        Properties p=new Properties();
        try(InputStream in=Files.newInputStream(Paths.get(args[1]))){p.load(in);}
        KeyFactory ec=KeyFactory.getInstance("EC");
        KeyPair pair=new KeyPair(GameRelay204.pub(DECODE.decode(p.getProperty("public"))),
            ec.generatePrivate(new PKCS8EncodedKeySpec(DECODE.decode(p.getProperty("private")))));
        int port=Integer.parseInt(args[3]);if(port<1||port>65535)throw new IllegalArgumentException("Invalid port");
        try(DatagramSocket socket=new DatagramSocket(new InetSocketAddress(InetAddress.getByName(args[2]),port))){
            socket.setSoTimeout(1000);
            GameRelay204.Server server=new GameRelay204.Server(pair,GameRelay204.unhex(p.getProperty("access")),
                (to,data)->socket.send(new DatagramPacket(data,data.length,to)),(host,from,to,src)->true);
            System.out.println("StarDroid room relay listening on "+socket.getLocalSocketAddress());
            byte[] buffer=new byte[GameRelay204.MAX_PACKET+1];DatagramPacket packet=new DatagramPacket(buffer,buffer.length);
            while(!Thread.currentThread().isInterrupted()){
                long now=System.nanoTime()/1000000L;server.expire(now);packet.setLength(buffer.length);
                try{socket.receive(packet);}catch(SocketTimeoutException idle){continue;}
                int n=packet.getLength();if(n<5||n>GameRelay204.MAX_PACKET)continue;
                try{server.receive((InetSocketAddress)packet.getSocketAddress(),Arrays.copyOf(buffer,n),now);}
                catch(GeneralSecurityException|IOException|IllegalArgumentException malformed){/* Independent datagrams may be malformed. */}
            }
        }
    }
}
