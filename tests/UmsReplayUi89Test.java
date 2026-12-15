package org.openbw.androidtest;

import java.io.File;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;

/** Uses production start/seek/reset methods with the real scenario presentation object. */
public final class UmsReplayUi89Test {
  static int checks;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  public static void main(String[] args)throws Exception {
    NativeBridge.replayChk=UmsPresentation89Test.section("STR ",UmsPresentation89Test.table("Replay objective",false,1,StandardCharsets.US_ASCII));
    UmsReplayUi89Harness h=new UmsReplayUi89Harness();h.replayPlayers.addAll(Arrays.asList(0,6));h.replayRaces.addAll(Arrays.asList(2,3));
    h.replayMapSettings=true;h.replayRecordedPlayer=6;h.replayExpansion=true;
    h.startReplay(new File("fixture.rep"));
    check(h.failure.isEmpty()&&h.campaign!=null&&h.replayGame&&h.activeGame,"UMS replay attaches real NativeCampaign presentation");
    check(h.missionRace==1&&h.hud.race==1,"recorded neutral player gets a valid Terran display fallback");
    check(h.campaign.objectives.isEmpty()&&h.campaign.talking==-1,"replay startup cannot inherit briefing objectives or portraits");
    NativeBridge.events="29\t0\t0\t4200\t16\n9\t1\t0\t6500\t0";NativeBridge.status="1";h.campaign.poll();
    check(h.campaign.portraitSpeaking&&!h.campaign.message.isEmpty()&&!h.campaign.objectives.isEmpty(),"replay events display before seek");
    NativeBridge.replayPaused100=true;NativeBridge.replayRate100=4;h.seekReplay(.5f);
    check(NativeBridge.seekTarget==500&&h.replaySeeking&&NativeBridge.replayPaused100&&NativeBridge.replayRate100==4,"seek preserves pause and replay rate");
    check(h.campaign.messages.isEmpty()&&h.campaign.pendingSpeech.isEmpty()&&h.campaign.objectives.isEmpty()&&h.campaign.talking==-1,"seek drops old subtitles/portrait/objective immediately");
    NativeBridge.frame=500;NativeBridge.seeking=false;h.seekReplay(.5f);
    check(!h.replaySeeking&&h.campaign.objectives.equals("Replay objective"),"same-frame seek refreshes native objectives while paused");
    h.replayMapSettings=false;h.replayRecordedPlayer=0;h.startReplay(new File("melee.rep"));
    check(h.failure.isEmpty()&&h.campaign==null&&h.missionRace==2,"ordinary replay stays free of UMS presentation state");
    h.replayMapSettings=true;h.replayRecordedPlayer=0;h.startReplay(new File("second-ums.rep"));
    check(h.campaign!=null&&h.missionRace==2&&h.hud.race==2,"recorded player metadata preserves the fixed race");
    System.out.println("PASS "+checks+" production UMS replay UI start/seek/state clearing checks");
  }
}
