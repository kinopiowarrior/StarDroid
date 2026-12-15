package org.openbw.androidtest;

import java.util.Arrays;

final class CapturedSound197Test {
    public static void main(String[] args) {
        for (String invalid : new String[]{"", "x41", "s4", "szz", "s" + zeros(520)}) {
            if (NativeCampaign.capturedSoundPath197(invalid) != null)
                throw new AssertionError("Malformed captured path accepted");
        }
        byte[] expected = {(byte)0x93, (byte)0xfa, 47, 97};
        if (!Arrays.equals(NativeCampaign.capturedSoundPath197("s93fa2f61"), expected) ||
            NativeCampaign.capturedSoundPath197("s").length != 0 ||
            NativeCampaign.capturedSoundPath197("s" + zeros(518)).length != 259)
            throw new AssertionError("Captured path bytes changed");
        System.out.println("PASS 43 Java event decoder preserves non-ASCII filenames and native length bound");
    }

    private static String zeros(int size) {
        char[] data = new char[size];
        Arrays.fill(data, '0');
        return new String(data);
    }
}
