package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.zip.CRC32;

public class ScrMapTransfer201Test {
    static void check(boolean condition, String why) {
        if (!condition) throw new AssertionError(why);
    }
    static ByteBuffer packet(int opcode, int body) {
        return ByteBuffer.allocate(body + 5).order(ByteOrder.LITTLE_ENDIAN)
                .put((byte)0x4f).putShort((short)(body+2)).put((byte)opcode).put((byte)7);
    }
    static byte[] chunk(byte[] map, int offset, int length) {
        return packet(4,7+length).put((byte)0).putInt(offset).putShort((short)length).put(map,offset,length).array();
    }
    static int count(byte[] reply) {
        return ByteBuffer.wrap(reply).order(ByteOrder.LITTLE_ENDIAN).getInt(reply.length-4);
    }
    public static void main(String[] args) throws Exception {
        Path cache = Files.createTempDirectory("scr-map-check-");
        Path kept = cache.resolve("ready.scx");
        List<byte[]> replies = new ArrayList<>();
        ScrMapTransfer201.Sender reply=(peer,packet)->replies.add(packet);
        byte[] map = new byte[1749];
        new java.util.Random(201).nextBytes(map);
        CRC32 hash = new CRC32();
        hash.update(map);
        long crc = ~hash.getValue() & 0xffffffffL;
        StringBuilder md5 = new StringBuilder();
        for (byte b : MessageDigest.getInstance("MD5").digest(map)) md5.append(String.format("%02x", b & 255));
        byte[] offer = packet(1,10).putInt(map.length).putInt((int)crc).put((byte)'m').put((byte)0).array();
        ScrMapTransfer201.Installer install = (source, name) ->
                Files.move(source.toPath(), kept, StandardCopyOption.REPLACE_EXISTING).toFile();
        try {
            try (ScrMapTransfer201 transfer = new ScrMapTransfer201(map.length,crc,md5.toString(),"map.scm",null,cache.toFile(),install)) {
                transfer.receive(0,offer,reply);
                check(count(replies.get(0))==0,"missing map claimed ready");
                transfer.receive(0,chunk(map,512,128),reply);
                check(replies.get(1)[3]==6 && count(replies.get(2))==0,"out-of-order chunk did not request resume");
                byte[] bad=map.clone(); bad[4]^=1;
                for (int i=0;i<bad.length;i+=256) transfer.receive(0,chunk(bad,i,Math.min(256,bad.length-i)),reply);
                check(!Files.exists(kept) && transfer.percent()==0,"damaged map installed");
                for (int i=0;i<map.length;i+=256) transfer.receive(0,chunk(map,i,Math.min(256,map.length-i)),reply);
                check(count(replies.get(replies.size()-1))==map.length && transfer.percent()==100,"ready count");
                check(Arrays.equals(map,Files.readAllBytes(kept)),"download differs");
            }
            try (ScrMapTransfer201 transfer = new ScrMapTransfer201(map.length,crc,md5.toString(),"map.scm",kept.toFile(),cache.toFile(),install)) {
                transfer.verifyInstalled();transfer.receive(0,offer,reply);
                check(transfer.percent()==100 && transfer.file().equals(kept.toFile()),"installed map ignored");
                java.io.ByteArrayOutputStream shared=new java.io.ByteArrayOutputStream();
                transfer.receive(0,packet(2,5).put((byte)3).putInt(256).array(),(peer,wire)->{
                    check(peer==3 && wire[3]==4,"host-directed relay target");
                    shared.write(wire,12,wire.length-12);
                });
                check(Arrays.equals(shared.toByteArray(),Arrays.copyOfRange(map,256,map.length)),"partial peer transfer");
                transfer.receive(3,packet(5,5).put((byte)0).putInt(map.length).array(),reply);
            }
            byte[] corrupt=map.clone();corrupt[0]^=1;Files.write(kept,corrupt);
            try (ScrMapTransfer201 transfer = new ScrMapTransfer201(map.length,crc,md5.toString(),"map.scm",kept.toFile(),cache.toFile(),install)) {
                transfer.verifyInstalled();transfer.receive(0,offer,reply);
                check(transfer.file()==null && transfer.percent()==0,"changed import trusted");
                transfer.receive(0,chunk(map,0,256),reply);
                boolean canceled=false;
                try {transfer.receive(0,packet(3,0).array(),reply);}catch(IOException e){canceled=true;}
                check(canceled,"host cancellation ignored");
            }
            check(cache.toFile().listFiles().length==1,"partial map left behind");
            System.out.println("PASS missing, reordered, corrupt, retried, installed, changed and canceled PC maps");
        } finally {
            for (File file : cache.toFile().listFiles()) file.delete();
            Files.delete(cache);
        }
    }
}
