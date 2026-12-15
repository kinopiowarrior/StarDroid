package org.openbw.androidtest;

/** Wall-clock scheduling only; triggers, input and replay still use whole frames. */
final class GamePacing97 {
  interface Engine {int frameMs(int speedIndex);void step();}
  static int speedIndex(double interval) {
    for(int i=0;i<MatchSetup.FRAME_MS.length;i++)if(interval==MatchSetup.FRAME_MS[i])return i;
    return 6;
  }
  static double advance(double available,double baseInterval,double playbackRate,Engine engine) {
    int index=speedIndex(baseInterval);
    for(int steps=0;steps<32;steps++) {
      int authored=engine.frameMs(index);
      // The extra 2x–16x speeds accelerate the map's fastest interval too.
      double interval=(authored>0?authored*(baseInterval<42?baseInterval/42:1):baseInterval)/playbackRate;
      if(available<interval)break;
      engine.step();available-=interval;
    }
    return available;
  }
  private GamePacing97() {}
}
