package org.openbw.androidtest;

import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;

/** Defaults for exact, tested scenarios; never changes saved games or map bytes. */
final class EudMapProfile171 {
    static final int DEFAULT = 0;
    static final int POKER_DEFENSE_714 = 1;
    static final int POKER_DEFENSE_717 = 2;
    private static final int POKER_714_BYTES = 24406592;
    private static final int POKER_717_BYTES = 34931216;
    private static final String POKER_714_SHA256 =
        "4f47dd8a6ce3f500f17b6c9df5dc0a3463c877608e32c2a5a095c45de2cfea90";
    private static final String POKER_717_SHA256 =
        "9587e8f448cdcb064d3af3adb1f0d0c3c1d0b6c19a66a8e21265be34a53371ca";

    private EudMapProfile171() {}

    static int identify(byte[] scenario) {
        // Most maps need no hashing. Names and archive filenames are not trusted.
        if (scenario == null || (scenario.length != POKER_714_BYTES
                && scenario.length != POKER_717_BYTES)) return DEFAULT;
        try {
            byte[] digest = MessageDigest.getInstance("SHA-256").digest(scenario);
            StringBuilder hex = new StringBuilder(64);
            for (byte value : digest) {
                hex.append(Character.forDigit((value & 255) >>> 4, 16));
                hex.append(Character.forDigit(value & 15, 16));
            }
            String hash = hex.toString();
            if (scenario.length == POKER_714_BYTES && POKER_714_SHA256.equals(hash)) return POKER_DEFENSE_714;
            if (scenario.length == POKER_717_BYTES && POKER_717_SHA256.equals(hash)) return POKER_DEFENSE_717;
            return DEFAULT;
        } catch (NoSuchAlgorithmException unavailable) {
            return DEFAULT;
        }
    }

    static int timing(int profile) {
        return profile == POKER_DEFENSE_714 || profile == POKER_DEFENSE_717 ? 2 : 1;
    }

    static int options(int profile) {
        // Expanded wireframes, strict errors. Recovery must not hide missing support.
        return profile == POKER_DEFENSE_714 || profile == POKER_DEFENSE_717 ? 2 : 1;
    }
}
