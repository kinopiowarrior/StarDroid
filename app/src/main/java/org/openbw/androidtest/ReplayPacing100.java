package org.openbw.androidtest;

import java.util.Locale;

/** Local playback controls share native callback state; no simulation input. */
final class ReplayPacing100 {
  static double baseInterval(int speed) {
    if(speed<0||speed>6)throw new IllegalArgumentException("Invalid replay speed");
    return MatchSetup.FRAME_MS[speed];
  }
  static double rate(int speed,int multiplier) {
    baseInterval(speed);
    if(multiplier<1||multiplier>16||(multiplier&(multiplier-1))!=0)
      throw new IllegalArgumentException("Invalid replay multiplier");
    return speed==0?1.0/multiplier:multiplier;
  }
  static String label(int speed,int multiplier) {
    double relative=42.0/baseInterval(speed)*rate(speed,multiplier);
    return relative==Math.rint(relative)?((int)relative)+"x":String.format(Locale.ROOT,"%.2fx",relative);
  }
  private ReplayPacing100() {}
}
