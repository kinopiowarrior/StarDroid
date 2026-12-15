package org.fogofwarlabs.sc4j.scr.data.format.casc;

import java.util.*;
import java.io.*;
import java.nio.file.*;

// Input-only adapter. The desktop peer still calculates flags, region connectivity,
// movement, orders and all checksums itself. Only original tables with the specified
// hashes can take a delta. Other inputs pass through without any changes.
final class TerrainInput {
    private static void word(byte[] data,int at,int v) {
        data[at]=(byte)v;
        data[at+1]=(byte)(v>>>8);
    }
    static byte[] read(String name,byte[] bytes) throws IOException {
        String file=System.getenv("SD_TERRAIN_TABLES");
        String key=name.replace('\\','/').toLowerCase(Locale.ROOT);
        boolean cv=key.endsWith(".cv5");
        if(file==null || !key.startsWith("tileset/") || !(cv || key.endsWith(".vf4")))return bytes;
        long hash=0xcbf29ce484222325L;
        for(byte b:bytes)hash=(hash^(b&255))*0x100000001b3L;
        try(var f=new DataInputStream(new BufferedInputStream(Files.newInputStream(Path.of(file))))) {
            for(int i=0;i<8;i++) {
                long c=f.readLong(), v=f.readLong();
                int old=f.readUnsignedShort(), next=f.readUnsignedShort(), base=f.readUnsignedShort();
                int ng=f.readUnsignedShort(), nm=f.readUnsignedShort();
                if(hash!=(cv?c:v) || bytes.length!=(cv?old*52:base*32)){
                    f.skipNBytes(36L*ng+32L*nm);
                    continue;
                }
                byte[] result=Arrays.copyOf(bytes,cv?next*52:(base+nm)*32);
                if(cv) {
                    for(int j=0;j<ng;j++) {
                        int off=f.readUnsignedShort()*52;
                        word(result,off+2,f.readUnsignedShort());
                        for(int k=0;k<16;k++)word(result,off+20+2*k,f.readUnsignedShort());
                    }
                } else {
                    f.skipNBytes(36L*ng);
                    for(int j=0;j<16*nm;j++)word(result,base*32+2*j,f.readUnsignedShort());
                }
                System.err.println("Terrain input "+key+" "+bytes.length+" -> "+result.length);
                return result;
            }
            throw new IOException("Unverified terrain input "+key);
        }
    }
}
