package org.openbw.androidtest;

import java.io.IOException;

/** Offline RAR decoder, independent of the game engine. Writes only to a fresh private stage. */
final class NativeArchive {
    static { System.loadLibrary("stardroid_archive"); }
    interface Callback {
        /** Select output files; all archive entries are still checked for safety and integrity. */
        boolean accept(String relativeName, long size) throws IOException;
        /** Expanded bytes including ignored entries. Total is -1 until the stream finishes. */
        boolean progress(long done, long total) throws IOException;
    }
    static native int extract(String[] volumePaths, String target, long maxExpanded,
                              long maxFile, int maxEntries, Callback callback) throws IOException;
    private NativeArchive() {}
}
