package org.openbw.androidtest;

import java.net.InetAddress;
import java.nio.file.*;
import java.util.Arrays;
import org.openbw.androidtest.scrprovider.StandardGame201;

public final class RoomAcceptance201 {
    private static RemasteredMdns200.Room read(Path file) throws Exception {
        byte[] wire=Files.readAllBytes(file);RemasteredMdns200 mdns=new RemasteredMdns200();
        mdns.receive(wire,wire.length,InetAddress.getByName("192.168.2.10"),0);
        if(mdns.rooms(0).size()!=1)throw new AssertionError("Missing room: "+file.getFileName());
        return mdns.rooms(0).values().iterator().next();
    }
    public static void main(String[] args)throws Exception{
        Path work=Paths.get(args[0]);int cases=0;
        for(String line:Files.readAllLines(work.resolve("cases.tsv"))){
            String[] columns=line.split("\t",-1);
            String reason=ScrRoomMap200.rejection(read(work.resolve(columns[0]+".dns")));
            if(columns[1].isEmpty()?reason!=null:reason==null||!reason.contains(columns[1]))
                throw new AssertionError(columns[0]+" got "+reason);
            cases++;
        }
        int timings=0;
        for(int sdk:new int[]{1,2,13})for(int speed=0;speed<=6;speed++)for(int rate:new int[]{0,8,10,12,14,16,20,24}){
            if(StandardGame201.rejection(sdk,1,speed,rate)!=null)throw new AssertionError("A standard profile was rejected");
            int timeout=StandardGame201.timeout(speed,rate);
            if(timeout<1000 || timeout>3000)throw new AssertionError("Unexpected turn budget");
            timings++;
        }
        if(StandardGame201.timeout(6,12)!=1984 || StandardGame201.timeout(6,24)!=1000)throw new AssertionError("Fastest turn budget");
        for(int i=1;i<args.length;i++){
            RemasteredMdns200.Room actual=read(Paths.get(args[i]));
            if(actual.limit!=4 || actual.players!=1 || !actual.map.contains("Opposing City States")
                    || ScrRoomMap200.rejection(actual)!=null)throw new AssertionError("Live upstream record rejected");
        }
        System.out.println("PASS "+cases+" mDNS eligibility/reason cases, "+timings+" mode/speed/rate combinations, "+(args.length-1)+" independently recorded 1/4 rooms");
    }
}
