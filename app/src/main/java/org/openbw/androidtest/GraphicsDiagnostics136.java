package org.openbw.androidtest;

import java.util.Locale;

/** Pure formatting of worker-owned cache snapshots; never touches EGL or engine state. */
final class GraphicsDiagnostics136 {
  private static final long MIB = 1L << 20;
  private GraphicsDiagnostics136() {}

  static String mib(long value) {
    return String.format(Locale.ROOT, "%.2f MiB", value / (double)MIB);
  }
  private static void cache(StringBuilder out, String label, long used, long limit) {
    out.append(label).append(": ").append(mib(used)).append(" / ").append(mib(limit)).append('\n');
  }
  static String format(boolean remastered, boolean gpu, int applied, long[] nativeStats,
      long[] artwork, long[] movies, String policy) {
    StringBuilder out = new StringBuilder("Graphics cache diagnostics\n");
    out.append("Selected graphics: ").append(remastered ? "Remastered" : "Classic")
        .append("; renderer: ").append(gpu ? "GPU" : "CPU").append('\n');
    out.append("Applied cache profile: ").append(GraphicsMemory133.profileName(applied)).append('\n');
    out.append(policy).append('\n');
    if (nativeStats == null || nativeStats.length < 32 || nativeStats[0] != 136
        || artwork == null || artwork.length < 6 || movies == null || movies.length < 4) {
      return out.append("Cache snapshot unavailable; no cache health result.\n").toString();
    }
    long[] n = nativeStats;
    boolean hd = applied != GraphicsMemory133.CLASSIC;
    boolean large = applied == GraphicsMemory133.EXPANDED;
    long spriteLimit = !hd ? 0 : (large ? 256 : 128) * MIB;
    long terrainLimit = !hd ? 0 : (large ? 48 : 24) * MIB;
    long gpuLimit = !hd ? 0 : (large ? 256 : 96) * MIB;
    long artLimit = !hd ? 0 : (large ? 96 : 48) * MIB;
    long frameLimit = !hd ? 0 : (large ? 48 : 32) * MIB;
    long compressedLimit = !hd ? 0 : (large ? 96 : 64) * MIB;
    boolean matches = remastered == hd && n[1] == applied
        && n[4] == spriteLimit && n[13] == terrainLimit && n[19] == gpuLimit
        && n[16] == (hd ? 12 * MIB : 0) && artwork[1] == artLimit
        && movies[1] == frameLimit && movies[3] == compressedLimit;
    boolean nativeWithin = n[3] <= n[4] && n[12] <= n[13] && n[15] <= n[16]
        && n[31] <= n[19] && artwork[0] <= artwork[1];
    boolean movieWithin = movies[0] <= movies[1] && movies[2] <= movies[3];
    out.append("Budget check: ").append(matches ? "selected and applied limits match" : "MISMATCH: selected/applied limits differ")
        .append("; ").append(nativeWithin && movieWithin ? "tracked caches within limits" :
            nativeWithin ? "movie resources still draining or above limit" : "tracked cache exceeds its limit").append('\n');
    if (!remastered) {
      long retained = n[3]+n[6]+n[12]+n[14]+n[15]+n[17]+n[18]+n[22]+n[26]+n[27]
          +artwork[0]+movies[0]+movies[2];
      out.append("Classic HD cleanup: ").append(retained == 0 && n[2] == 0 ? "tracked HD resources cleared" :
          "HD resources remain/draining; refresh to check").append('\n');
    } else if (n[2] == 0) out.append("Sprite layer inactive: no active HD sprite pack.\n");
    cache(out,"Decoded sprites",n[3],n[4]);
    out.append("  Frames ").append(n[5]).append("; hits ").append(n[7]).append("; misses ").append(n[8])
        .append("; evictions ").append(n[9]).append("; decode failures ").append(n[10])
        .append("; allocation failures ").append(n[11]).append('\n');
    cache(out,"GPU cached textures" + (gpu ? "" : " (unused by CPU)"),n[31],n[19]);
    out.append("  Cached poses ").append(n[20]).append("; uploads ").append(n[24])
        .append("; uploaded ").append(mib(n[25])).append('\n');
    cache(out,"Terrain tiles",n[12],n[13]);
    cache(out,"Foliage",n[15],n[16]);
    cache(out,"Reusable interface art",artwork[0],artwork[1]);
    out.append("  Items ").append(artwork[2]).append("; hits ").append(artwork[3]).append("; misses ")
        .append(artwork[4]).append("; evictions ").append(artwork[5]).append('\n');
    cache(out,"Movie display/decode buffers",movies[0],movies[1]);
    cache(out,"Compressed movies",movies[2],movies[3]);
    out.append("Other tracked HD buffers: CPU composition ").append(mib(n[17]))
        .append("; lighting ").append(mib(n[27])).append("; ambient ").append(mib(n[14]))
        .append("; GPU transient ").append(mib(n[21])).append("; GPU staging ").append(mib(n[22]))
        .append("; GPU tables ").append(mib(n[26])).append('\n');
    out.append("GPU world targets (both styles): ").append(mib(n[23])).append('\n');
    out.append("Mapped sprite files: ").append(mib(n[6])).append(" in ").append(n[28])
        .append(" mappings (file address space, not resident RAM)\n");
    out.append("Native trims: ").append(n[29]).append("; profile changes: ").append(n[30]).append('\n');
    out.append("Limits allocate on demand. Counts exclude active screen copies, driver/codec overhead and other game memory.\n")
        .append("Counters are cumulative; a miss alone is normal. These checks do not measure visual correctness or total app RAM.\n");
    return out.toString();
  }
}
