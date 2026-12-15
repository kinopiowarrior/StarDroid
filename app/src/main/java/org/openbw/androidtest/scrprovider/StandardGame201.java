package org.openbw.androidtest.scrprovider;

import java.io.IOException;
import java.util.Arrays;

/** Standard SCR LAN game templates and timing. SDK discovery IDs differ from game-data IDs. */
public final class StandardGame201 {
    private static final int[] DURATION_MS = {167,111,83,67,56,48,42};
    private static final byte[] MELEE = {2,0,1,0,0,0,0,0,1,1,1,2,2,0,3,1,0,1,0,0,0,0,0,50,0,0,0,0,0,0,0,0};
    private static final byte[] FFA = {3,0,1,0,0,0,0,0,1,1,1,2,2,0,3,0,0,1,0,0,0,0,0,50,0,0,0,0,0,0,0,0};
    private static final byte[] TOP_BOTTOM = {15,0,1,0,1,0,0,0,1,1,1,2,2,0,1,1,0,1,0,0,0,0,0,50,0,0,0,0,0,0,0,0};
    private StandardGame201() {}
    public static String rejection(int sdk,int subtype,int speed,int rate) {
        if (sdk!=1 && sdk!=2 && sdk!=13) return "This PC game type is unsupported. Choose Melee, Free For All, or Top vs Bottom.";
        if (sdk==13 ? subtype<1 || subtype>7 : subtype<0 || subtype>1) return "This PC game subtype is unsupported.";
        if (speed<0 || speed>=DURATION_MS.length) return "This PC room did not report a valid game speed.";
        if (rate!=0 && rate!=8 && rate!=10 && rate!=12 && rate!=14 && rate!=16 && rate!=20 && rate!=24)
            return "This PC room did not report a supported turn rate.";
        return null;
    }
    public static int duration(int speed) { return DURATION_MS[speed]; }
    /** Original provider budget in thousandths of a game frame per exchanged turn. */
    public static int timeout(int speed,int rate) {
        int denominator=duration(speed)*(rate==0 ? 24 : rate);
        return Math.max(1000,(1000000+denominator/2)/denominator);
    }
    public static int verify(byte[] data,int sdk,int subtype) throws IOException {
        if (data.length!=32) throw new IOException("The PC host sent an invalid game template.");
        byte[] expected=(sdk==1 ? MELEE : sdk==2 ? FFA : TOP_BOTTOM).clone();
        if (sdk==13) {
            int split=data[4]&255;
            if (split<1 || split>7 || data[5]!=0 || data[6]!=0 || data[7]!=0)
                throw new IOException("The PC host sent an invalid Top vs Bottom split.");
            // The game subtype names the selected *.got template. Its DWORD is the number of top slots.
            expected[2]=data[2];expected[4]=(byte)split;
            if ((data[2]&255)<1 || (data[2]&255)>7) throw new IOException("Unsupported Top vs Bottom template.");
        }
        if (!Arrays.equals(expected,data)) throw new IOException("The PC host is using game rules outside the selected standard template.");
        return data[0]&255;
    }
}
