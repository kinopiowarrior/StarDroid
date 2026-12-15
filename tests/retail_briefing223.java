package org.openbw.androidtest;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;

// Exercise the same CHK parser, briefing timeline and standings as the game.
final class retail_briefing223 {
    static int checks;
    static void check(boolean result,String why){if(!result)throw new AssertionError(why);++checks;}

    static NativeCampaign scenario(String message){
        byte[] str=message.getBytes(StandardCharsets.UTF_8);
        int table=str.length+5;
        ByteBuffer b=ByteBuffer.allocate(16+table+2400).order(ByteOrder.LITTLE_ENDIAN);
        b.put(new byte[]{'S','T','R',' '}).putInt(table).putShort((short)1).putShort((short)4).put(str).put((byte)0);
        b.put(new byte[]{'M','B','R','F'}).putInt(2400);
        int t=b.position(),a=t+320;
        b.put(t+15,(byte)13).put(t+2372,(byte)1);
        b.put(a+26,(byte)1).putInt(a+12,5000);
        a+=32;b.put(a+26,(byte)4).putInt(a+4,1);
        a+=32;b.put(a+26,(byte)5).putShort(a+24,(short)0);
        a+=32;b.put(a+26,(byte)7).putInt(a+12,5000);
        a+=32;b.put(a+26,(byte)5).putShort(a+24,(short)1);
        a+=32;b.put(a+26,(byte)1).putInt(a+12,4000);
        return new NativeCampaign(b.array(),0);
    }
    public static void main(String[] args){
        String longName="abcdefghijklmnopqrstuvwxyz123456789.scx";
        NativeCampaign c=scenario(longName);
        check(c.objectives.isEmpty(),"Objective exposed at load");
        for(int play=0;play<2;++play){
            c.replay();c.tick(0);check(c.objectives.isEmpty(),"Objective exposed during first wait");
            c.tick(4999);check(c.objectives.isEmpty(),"Objective exposed one millisecond early");
            c.tick(1);check(c.objectives.equals(longName),"Authored objectives missing at end of wait");
            check(c.portraits[0]==1 && !c.briefingSpeaking140(0),"Replacement Ghost inherited Marine animation");
        }
        c.enterMission();NativeBridge.events="41\t1\t0\t0\t0\tr223\n41\t0\t0\t0\t0\tr223";
        c.poll();check(c.next.equals(longName.substring(0,31)),"Truncation or zero Set Next Scenario");
        NativeBridge.events="41\t1\t0\t0\t0";c.poll();check(c.next.equals(longName),"Legacy next-scenario string");
        NativeBridge.events="41\t1\t0\t0\t0\tr223\tn6c6976652e736378";c.poll();
        check(c.next.equals("live.scx"),"Lost live EUD next scenario string");
        NativeBridge.events="223\t0\t0\t7000\t0\tt5761726e696e67";c.poll();
        check(c.messages.contains("Warning"),"Missing localized placement message");
        for(int type:new int[]{33,34,35,36,37,40}){
            UmsLeaderboard b=UmsLeaderboard.parse(type+"\t2147483649\t100\tretail\n0\t0\t120");
            check(b!=null && b.countsDown() && b.displayValue(b.entries.get(0))==120,"Authored remaining count changed in Java");
            check(c.text(b.stringId).equals(longName),"Padded classic title missing");
        }
        System.out.println("PASS "+checks+" retail briefing and leaderboard checks");
    }
}
