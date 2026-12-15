package org.openbw.androidtest;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import org.json.JSONObject;

// The executable reference is PC 1.16.1 MBRF handlers 00427DA0/004280E0
// and Display Text 004C5770. Audio is stubbed by PausedTransmission219Test.
final class retail_briefing222 {
    static int checks;
    static long now;

    static void check(boolean value,String why) {
        if (!value) throw new AssertionError(why);
        checks++;
    }

    static NativeCampaign mission(int condition,boolean disabledGap,int modifier,int adjustment) {
        String text="Briefing";
        byte[] bytes=text.getBytes(StandardCharsets.UTF_8);
        int table=4+bytes.length+1;
        ByteBuffer chk=ByteBuffer.allocate(16+table+2400).order(ByteOrder.LITTLE_ENDIAN);
        chk.put(new byte[]{'S','T','R',' '}).putInt(table).putShort((short)1).putShort((short)4).put(bytes).put((byte)0);
        chk.put(new byte[]{'M','B','R','F'}).putInt(2400);
        int t=chk.position();
        chk.put(t+15,(byte)condition).put(t+2372,(byte)1);
        int a=t+320;
        if (disabledGap) {chk.put(a+28,(byte)2);a+=32;}
        chk.putInt(a+4,1).putInt(a+8,2).putInt(a+12,5000).putInt(a+16,2)
            .putInt(a+20,adjustment).put(a+26,(byte)8).put(a+27,(byte)modifier);
        chk.put(a+32+26,(byte)9);
        NativeCampaign c=new NativeCampaign(chk.array(),0);
        c.textClock=()->now;
        return c;
    }

    static void briefing() {
        for(int bad:new int[]{0,22}) check(mission(bad,true,7,1000).actions.isEmpty(),"Invalid MBRF condition played");
        for(int[] timing:new int[][]{{7,1000,1000},{9,1200,3800},{8,1200,6200},{9,9000,0}}) {
            NativeCampaign c=mission(13,true,timing[0],timing[1]);
            check(c.actions.size()==2,"Disabled empty slot terminated block");
            c.replay();c.tick(0);
            check(c.remaining==timing[2] && c.messageDuration==5000 && c.textRemaining==5000,"Incorrect authored text / hold");
            check(!c.skipTutorial && c.portraits.length==4,"Action 9 fired before its turn");
            NativeBridge.position=0;
            c.tick(timing[2]);
            check(c.skipTutorial && !c.briefingSpeaking140(2),"Mixer position blocked script or talking portrait");
            check((timing[2]<5000) == !c.message.isEmpty(),"Text timing inherited portrait wait");
            if (timing[2]<5000) {c.tick(5000-timing[2]);check(c.message.isEmpty(),"Text outlived its deadline");}
            c.replay();check(!c.skipTutorial,"Replay retained prior action state");
        }
    }

    static void encodedDuration() throws Exception {
        StringBuilder text=new StringBuilder();
        for(int i=0;i<32;i++)text.append("界");
        byte[] encoded=text.toString().getBytes(StandardCharsets.UTF_8);
        ByteBuffer chk=ByteBuffer.allocate(13+encoded.length).order(ByteOrder.LITTLE_ENDIAN);
        chk.put(new byte[]{'S','T','R',' '}).putInt(5+encoded.length).putShort((short)1)
            .putShort((short)4).put(encoded).put((byte)0);
        NativeCampaign c=new NativeCampaign(chk.array(),0);
        check(c.strings.displayDuration(1)==4800,"UTF-8 duration counted decoded characters");
        check(c.strings.displayDuration(0xffff0001)==4800,"Padded classic string ID lost byte duration");
    }

    static void subtitles() throws Exception {
        now=100;
        NativeCampaign c=mission(13,false,7,1000);
        c.enterMission();
        NativeBridge.frame=2;NativeBridge.events="9\t1\t0\t0\t0\th\n7\t1\t2\t1000\t16\th";
        c.poll();
        check(c.messages.isEmpty() && NativeBridge.voice==2 && c.talking==0,"Hidden text silenced voice/portrait");
        NativeBridge.finishVoice();
        NativeBridge.events="9\t1\t0\t0\t0";c.poll();
        now=4099;NativeBridge.frame=9999;c.poll();
        check(c.message.equals("Briefing"),"Simulation speed shortened real deadline");
        JSONObject saved=c.save();
        now=150000;c.restore(saved);c.poll();check(!c.message.isEmpty(),"Loading consumed saved reading time");
        now++;c.poll();check(c.message.isEmpty(),"Message did not expire at its real deadline");
        NativeBridge.frame=100;NativeBridge.events="9\t1\t0\t0\t0";c.poll();
        now+=4000;c.poll();check(c.message.isEmpty(),"Slow sim lengthened real deadline");
        NativeBridge.events="7\t1\t2\t1000\t16\n7\t1\t2\t1000\t16\th";c.poll();
        check(c.pendingSpeech.size()==1,"Queued hidden speech lost");saved=c.save();
        c.restore(saved);check(c.pendingSpeech.getFirst().hideCaption,"Queued subtitle preference lost on restore");
        saved.remove("textRemainingMs");saved.getJSONArray("messageEnds").put(0,110);
        c.restore(saved);now+=419;c.poll();check(!c.message.isEmpty(),"Build 221 deadline migrated early");
        NativeBridge.finishVoice();now++;c.poll();
        check(c.message.isEmpty(),"Build 221 deadline migrated late");
    }

    public static void main(String[] args) throws Exception {
        briefing();subtitles();encodedDuration();
        System.out.println("PASS "+checks+" briefing, subtitle and time checks");
    }
}
