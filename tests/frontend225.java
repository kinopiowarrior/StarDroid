package org.openbw.androidtest;
import java.util.*;
import java.nio.*;
public final class frontend225 {
    private static void need(boolean ok,String why){if(!ok)throw new AssertionError(why);}
    static NativeCampaign cue(boolean spoken){
        byte[] strings={2,0,6,0,8,0,'A',0,'B',0};
        ByteBuffer b=ByteBuffer.allocate(16+strings.length+2400).order(ByteOrder.LITTLE_ENDIAN);
        b.put(new byte[]{'S','T','R',' '}).putInt(strings.length).put(strings);
        b.put(new byte[]{'M','B','R','F'}).putInt(2400);
        int at=b.position();retail_briefing224.record(b,at);
        if(spoken) {
            retail_briefing224.action(b,at,0,7,0,1000);
            retail_briefing224.action(b,at,1,8,1,720);
        } else {
            retail_briefing224.action(b,at,0,3,1,0);
            retail_briefing224.action(b,at,1,1,0,50000);
        }
        NativeCampaign c=new NativeCampaign(b.array(),0);c.replay();c.tick(0);return c;
    }
    public static void main(String[] args) {
        NativeCampaign c=cue(false);c.tick(1);need(c.message.isEmpty(),"331 zero text");
        c=cue(true);c.tick(719);need(c.briefingSpeaking140(0),"337 voice ended early");
        c.tick(1);need(!c.briefingSpeaking140(0),"337 stale speaker");
        List<String> lines=Arrays.asList("a","bb","ccc","ddd","ee","f");
        need(BriefingText.scroll(lines,4000,8000,76)==0 && BriefingText.scroll(lines,4052,8000,76)==1 &&
            BriefingText.scroll(lines,4500,8000,76)==9 && BriefingText.scroll(lines,26,2000,76)==1,"332 scroll");
        int[] a=new int[19], b=new int[19];b[16]=1;a[12]=50;b[12]=100;a[13]=200;b[13]=2;
        need(ResultTally224.compare225(a,b,1)>0 && ResultTally224.compare225(a,b,2)<0 &&
            ResultTally224.compare225(a,b,3)<0,"333 scores and ties");
        a[14]=-60;a[15]=90;
        need(ResultTally224.values(a,3)[2]==30,"334 combined net spend");
        a[14]=-130;need(ResultTally224.values(a,3)[2]==0,"334 negative net");
        need("11:10".equals(ResultTally224.clock225(10000*67/1000)) &&
            "1:02:03".equals(ResultTally224.clock225(3723)) &&
            "02:05".equals(ResultTally224.clock225(125)),"335-336 result time");
        System.out.println("PASS #331-337 briefing and score presentation");
    }
}
