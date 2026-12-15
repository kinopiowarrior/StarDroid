package org.openbw.androidtest;

import android.graphics.Bitmap;

/** JNI only. There is no JavaScript or WebView in the native application. */
final class NativeBridge {
  static {
    System.loadLibrary("openbw");
  }

  static native void open(int slot, String path);
  /** Local presentation overrides only; core MPQs and EUD data stay unchanged. */
  static native void setContentLanguages149(String generation,String[] textLocales,String[] mediaLocales,String[] preferredCoreUnitFiles);

  static native void setCampaignAudioBinding193(int binding);

  static native int[] hd2SpriteIds();
  static native int importRemasteredData(String installation, String output, RemasteredPack.Progress progress) throws java.io.IOException;

  // Both accept a private generation directory of flat HD2 main_NNN.anim files.
  static native int validateHd2Sprites(String directory);
  static native int setHd2Sprites(String directory, boolean enabled);
  static native int setHd2StructureSkin(String directory, boolean enabled, String structures, int styles);
  static native void setGraphicsMemoryProfile(int profile);
  static native void trimGraphicsMemory();
  /** Renderer-worker accounting snapshot; does not issue GL calls or readbacks. */
  static native long[] graphicsMemoryStats136();
  static native void setRemasteredBloom204(boolean enabled);
  static native void setRemasteredEffects(boolean enabled);

  static native void close();

  static native void endGame();

  static native void init(int width, int height, int mission, int race);

  static native long[] multiplayerInit(int width,int height,int slot,int firstRace,int secondRace,boolean expansion);
  static native long[] configuredInit(int slot,int[] races,int[] controllers,int difficulty,boolean expansion,boolean ffa,boolean network,int[] teams,boolean teamGame,boolean heroMode,boolean useMapSettings,int[] colors,byte[][] playerNames,int hostSlot,int eudTiming,int eudOptions,int matchOptions,boolean localObserver159);
  static native byte[] multiplayerSave();
  static native void multiplayerRestore(byte[] state);
  static native byte[] multiplayerCollect();
  static native void eudChat(byte[] utf8);
  static native int[] scrInit200(String mapPath,int localSlot,int[] races,long seed);
  static native byte[] scrLocalTurn200(int outgoingTurn,int topTileRow);
  static native void scrApplyTurn200(int providerTurn,byte[] host,byte[] joiner);
  static native int[] scrInit201(String mapPath,int localSlot,int[] peerSlots,int[] races,int[] controllers,
      int[] teams,int[] colors,int mode,int speed,int turnRate,long seed);
  static native void scrApplyTurn201(int providerTurn,byte[][] commands);
  static native void scrApplyTurn202(int providerTurn,byte[][] commands,int[] departedSlots,int[] reasons);
  static native long multiplayerHash();
  static native void multiplayerApply(byte[] first,byte[] second);
  static native void multiplayerApplyAll(byte[][] commands);
  static native void multiplayerStep();
  static native void multiplayerPeerLeft();

  static native void resize(int width, int height, double scale);

  static native void frame(Bitmap target, int steps, double milliseconds);

  /** Advance once without rendering so EUD pacing can change between frames. */
  static native void step();

  private static native byte[] rawText(int query);
  static String text(int query) { return GameLanguage.decode(rawText(query)); }
  static native byte[] archiveText(String archivePath);
  /** Isolated, bounded patch fingerprint probe; null means unreadable/unsupported. */
  static native byte[] patchData119(String archivePath);
  static native byte[] mapScenario(String archivePath);

  static native int value(int query, int argument);

  static native void command(int op, int a, int b, int c, int d);

  static native byte[] asset(int archive, String name);

  static native byte[] chk();

  static native byte[] replay();
  static native byte[] replayInfo(byte[] data);
  static native byte[] replayScenario(byte[] data);
  static native void replayOpen(byte[] data);
  static native void replaySeek(int frame);
  static native void replayCancelSeek();

  static native byte[] saveState();
  static native byte[] saveCaptionRows();
  static native void restoreCaptionRows(byte[] rows);

  static native void restoreState(byte[] snapshot);

  static native void seekSound(int channel, int milliseconds);

  static native int sound(byte[] wav, int channel, boolean loop);

  static native int campaignSound(int stringId);
  static native void campaignEffect(int stringId);

  static native void mix(short[] samples, int sampleRate);

  static native void music224(byte[] bytes,boolean loop,boolean fade,boolean fadePrevious);
  static native void soundOptions223(int flags,boolean mutedSpeech,boolean masterMute);
  static native boolean radioAvailable223();
  static native void audio(boolean paused, float effects, float music);

  static native boolean playing(int channel);
  static native double soundPosition(int channel);

  /** Original imported cursor artwork, with its hotspot at the bitmap centre. */
  static native boolean cursor(Bitmap target);

  /** Fixed-resolution HUD minimap, independent of the zoomed world framebuffer. */
  static native void minimap(Bitmap target);

  static native void wire(Bitmap target, int selectionIndex);

  static native void cargoWire(Bitmap target, int passengerIndex);

  static native int[] movieOpen(byte[] bytes, boolean audio);
  static native int[] movieOpenAsset(int slot, String path, boolean audio);

  static native void movieFrame(int id, double time, boolean loop, Bitmap target);

  static native void movieClose(int id);

  private NativeBridge() {}
}
