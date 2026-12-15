package org.openbw.androidtest;

import java.text.NumberFormat;
import java.util.Locale;

/** Plain selectable Android-dialog text, with no game-renderer dependency. */
final class PlayerStatisticsText195 {
  private static String count(long n){return NumberFormat.getIntegerInstance(locale()).format(n);}
  private static Locale locale(){return Locale.forLanguageTag(PortText.language);}
  private static String duration(long seconds){return String.format(locale(),"%d:%02d:%02d",seconds/3600,(seconds/60)%60,seconds%60);}
  private static void heading(StringBuilder text,String title){if(text.length()>0)text.append("\n\n");text.append(PortText.text(title)).append('\n');}
  private static void line(StringBuilder text,String label,String value){text.append(PortText.text(label)).append(": ").append(value).append('\n');}
  private static void line(StringBuilder text,String label,long value){line(text,label,count(value));}
  static String format(PlayerStatistics195.Entry e,CampaignProgress campaign,String profile) {
    long[] t=e.totals;StringBuilder text=new StringBuilder();
    // Older backups can contain mission victories but no corresponding match records.
    // Count only victories that cannot already fit in the recorded campaign/race totals.
    int[] completions = new int[3];
    for (String key : CampaignProgress.CAMPAIGNS) {
      int race = key.endsWith("zerg") ? 0 : key.endsWith("terran") ? 1 : 2;
      completions[race] += campaign.completedStageCount195(profile, key);
    }
    long[] extraByRace = new long[3];
    long extra = 0;
    int stages = 0;
    for (int race=0; race<3; race++) {
      stages += completions[race];
      long recorded = Math.min(e.races[race][PlayerStatistics195.WINS], e.modes[PlayerStatistics195.CAMPAIGN]);
      extraByRace[race] = Math.max(0, completions[race] - recorded);
      extra += extraByRace[race];
    }
    long missing = Math.max(extra, stages - e.modes[PlayerStatistics195.CAMPAIGN]);
    long games = t[PlayerStatistics195.GAMES] + missing;
    long wins = t[PlayerStatistics195.WINS] + missing;
    heading(text,"Results");
    line(text,"Completed games",games);line(text,"Wins",wins);
    line(text,"Losses",t[PlayerStatistics195.LOSSES]);line(text,"Draws",t[PlayerStatistics195.DRAWS]);
    NumberFormat rate=NumberFormat.getPercentInstance(locale());rate.setMaximumFractionDigits(1);
    line(text,"Win rate",games==0?"—":rate.format((double)wins/games));
    line(text,"Campaign games",e.modes[0]+missing);line(text,"Custom games",e.modes[1]);line(text,"Local multiplayer games",e.modes[2]);
    heading(text,"By race");
    for(int race:new int[]{1,0,2}) {
      String name=new String[]{"Zerg","Terran","Protoss"}[race];long[] r=e.races[race];
      line(text,name,count(r[0]+extraByRace[race])+" · "+PortText.text("Wins")+": "+count(r[1]+extraByRace[race])+", "+PortText.text("Losses")+": "+count(r[2])+", "+PortText.text("Draws")+": "+count(r[3]));
    }
    if (missing>extra) line(text,"Unassigned campaign wins",missing-extra);
    heading(text,"Game time");
    line(text,"Completed-game time",duration(t[4]));line(text,"Average game length",duration(t[0]==0?0:t[4]/t[0]));line(text,"Longest game",duration(t[5]));
    heading(text,"Combat");
    line(text,"Units killed",t[6]);line(text,"Units lost",t[7]);line(text,"Buildings destroyed",t[8]);line(text,"Buildings lost",t[9]);
    heading(text,"Resources gathered");line(text,"Minerals gathered",t[10]);line(text,"Gas gathered",t[11]);
    heading(text,"Campaign progress");
    int done=0,total=0;
    for(String key:CampaignProgress.CAMPAIGNS){done+=campaign.completedStageCount195(profile,key);total+=CampaignProgress.stageCount195(key);}
    line(text,"Campaign stages completed",count(done)+" / "+count(total));
    for(String key:CampaignProgress.CAMPAIGNS)
      line(text,CampaignProgress.campaignTitle(key),count(campaign.completedStageCount195(profile,key))+" / "+count(CampaignProgress.stageCount195(key)));
    text.append('\n');
    if(missing>0)line(text,"Wins recovered from campaign progress",missing);
    if(games==0)text.append(PortText.text("No completed games recorded yet.")).append('\n');
    text.append(PortText.text("Match statistics are recorded for games started in 1.9.5 or later.")).append('\n')
        .append(PortText.text("Replays, observers, old saved games and resumed multiplayer games are not counted.")).append('\n')
        .append(PortText.text("Existing campaign progress is included."));
    return text.toString();
  }
}
