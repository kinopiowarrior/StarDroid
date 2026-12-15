package org.openbw.androidtest;

import java.util.ArrayList;
import java.util.List;

/** Campaign order is advice; mission progress alone controls the history list. */
final class CampaignPresentation153 {
  private static final String[] RACES = {"Zerg", "Terran", "Protoss"};
  private static final String[][] ORDER = {{"terran", "zerg", "protoss"},
      {"expprotoss", "expterran", "expzerg"}};

  static final class Advice {
    final int race;
    final String warning, recommendation, question;
    Advice(int race, String warning, String recommendation, String question) {
      this.race=race;this.warning=warning;this.recommendation=recommendation;this.question=question;
    }
  }

  private static String raceName(String key) {
    return key.endsWith("protoss")?"Protoss":key.endsWith("terran")?"Terran":"Zerg";
  }

  static Advice advice(CampaignProgress progress, String profile, boolean expansion, int race) {
    if(race<0||race>=RACES.length)return null;
    String target=(expansion?"exp":"")+RACES[race].toLowerCase(java.util.Locale.ROOT);
    if(progress.campaignStarted(profile,target))return null;
    List<String> incomplete=new ArrayList<>();
    for(String key:ORDER[expansion?1:0]) {
      if(key.equals(target))break;
      if(!progress.campaignComplete(profile,key))incomplete.add(raceName(key));
    }
    if(incomplete.isEmpty())return null;
    String names=incomplete.get(0)+(incomplete.size()==2?" and "+incomplete.get(1):"");
    return new Advice(race,incomplete.get(0)+" Campaign\nincomplete",
        "We recommend that you complete the "+names+(incomplete.size()==1?" Campaign":" Campaigns")
            +" before playing this campaign.",
        "Do you wish to play the "+RACES[race]+" Campaign anyway?");
  }

  /** Authored character caption is the anchor. Pointer position is deliberately absent. */
  static float warningTop(float captionTop) {
    return Math.max(120,Math.min(300,captionTop-112));
  }

  private CampaignPresentation153() {}
}
