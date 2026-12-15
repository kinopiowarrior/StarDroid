package org.openbw.androidtest;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;

final class retail_briefing224 {
    static final int RECORD_SIZE=2400;
    static void record(ByteBuffer map,int start) {
        map.put(start+15,(byte)13);
        map.put(start+2372,(byte)1);
    }
    static void action(ByteBuffer map,int record,int index,int type,int string,int duration) {
        int offset=record+320+32*index;
        map.put(offset+26,(byte)type);
        map.putInt(offset+4,string);
        map.putInt(offset+12,duration);
    }
    static void check(boolean pass,String why){if(!pass)throw new AssertionError(why);}
    public static void main(String[] args) {
        byte[] strings={2,0,6,0,8,0,'A',0,'B',0};
        ByteBuffer map=ByteBuffer.allocate(16+strings.length+3*RECORD_SIZE).order(ByteOrder.LITTLE_ENDIAN);
        map.put(new byte[]{'S','T','R',' '}).putInt(strings.length).put(strings);
        map.put(new byte[]{'M','B','R','F'}).putInt(3*RECORD_SIZE);
        int first=map.position(),second=first+RECORD_SIZE,third=second+RECORD_SIZE;
        record(map,first);record(map,second);record(map,third);
        action(map,first,0,4,1,0);
        action(map,first,1,3,1,5000);
        action(map,first,2,1,0,1);
        action(map,first,3,3,0,0);
        action(map,third,0,4,1,0);
        action(map,third,1,4,2,0);
        NativeCampaign mission=new NativeCampaign(map.array(),0);
        for(int playback=0;playback<2;playback++) {
            mission.replay();mission.tick(0);
            check(mission.objectives.equals("A")&&mission.message.equals("A"),"first record");
            mission.tick(1);
            check(mission.message.equals("A")&&mission.objectives.equals("A"),"#228 null caption must keep active text");
            mission.tick(0);
            check(mission.objectives.equals("A"),"#229 empty record gets an update");
            mission.tick(0);
            check(mission.objectives.equals("B"),"#229 next record and within-record dispatch");
            mission.tick(4998);
            check(mission.message.equals("A"),"#228 caption deadline retained");
            mission.tick(1);
            check(mission.message.isEmpty(),"caption expiry");
        }
        System.out.println("PASS #228 and #229 MBRF caption, deadline, record dispatch and replay");
    }
}
