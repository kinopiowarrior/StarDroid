package org.openbw.androidtest;
public final class ReplayPresent198Test {
  public static void main(String[] args) {
    ReplayPresent198 pacing = new ReplayPresent198();
    int draws=0, steps=0;
    for(int tick=0;tick<60;tick++) {
      steps+=4;
      if(pacing.due(true,false,tick*1000.0/60))draws++;
    }
    if(draws!=30||steps!=240||!pacing.due(true,true,990)||!pacing.due(false,false,991)
        ||!pacing.due(true,false,10))throw new AssertionError("Replay presentation timing");
    System.out.println("PASS 60 ticks, 240 simulation steps, 30 presents; interaction, normal speed, clock reset");
  }
}
