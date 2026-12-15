package org.openbw.androidtest;

import java.util.*;
import org.json.*;

/** Campaign completion and access belong to an immutable Player ID. */
final class CampaignProgress {
  static final String KEY = "campaign-progress-v1";
  private final LinkedHashMap<String, Entry> players = new LinkedHashMap<String, Entry>();
  private final HashSet<String> retiredNames = new HashSet<String>();

  private static final class Entry {
    final String id;
    final LinkedHashSet<String> completed = new LinkedHashSet<String>();
    final LinkedHashSet<String> unlocked = new LinkedHashSet<String>();
    final LinkedHashSet<String> startedCampaigns = new LinkedHashSet<String>();
    boolean unlockAll;
    Entry(String value) { id = value; }
  }

  CampaignProgress(String json, List<String> registered) {
    try {
      JSONObject saved = new JSONObject(json);
      if (saved.optInt("version") == 1) {
        JSONArray list = saved.optJSONArray("players");
        HashSet<String> ids = new HashSet<String>();
        if (list != null) for (int i=0; i<Math.min(32,list.length()); i++) {
          JSONObject player = list.optJSONObject(i);
          if (player == null) continue;
          String name=player.optString("name"), id=player.optString("id");
          if (name.isEmpty() || !id.matches("[0-9a-f-]{36}") || !ids.add(id)) continue;
          Entry entry = new Entry(id);
          JSONArray complete=player.optJSONArray("completed");
          if (complete!=null) for (int n=0; n<complete.length(); n++) {
            String mission=complete.optString(n);
            if (CampaignCatalog.supported(mission)) entry.completed.add(mission);
          }
          entry.unlockAll=player.optBoolean("unlockAll",false);
          JSONArray unlocked=player.optJSONArray("unlocked");
          if(unlocked!=null)for(int n=0;n<unlocked.length();n++) {
            String mission=unlocked.optString(n);
            if(CampaignCatalog.supported(mission))entry.unlocked.add(mission);
          }
          JSONArray started=player.optJSONArray("startedCampaigns");
          if(started!=null)for(int n=0;n<started.length();n++) {
            String key=started.optString(n);
            if(campaignIndex(key)>=0)entry.startedCampaigns.add(key);
          }
          players.put(name,entry);
        }
        JSONArray retired=saved.optJSONArray("retiredNames");
        if (retired!=null) for (int i=0;i<retired.length();i++) retiredNames.add(retired.optString(i));
      }
    } catch (Exception ignored) {
      // Old builds did not record completion. Never infer wins from unlocked maps.
    }
    synchronize(registered);
  }

  void synchronize(List<String> registered) {
    Iterator<Map.Entry<String,Entry>> iterator=players.entrySet().iterator();
    while(iterator.hasNext()) {
      Map.Entry<String,Entry> item=iterator.next();
      if(!registered.contains(item.getKey())) {
        retiredNames.add(item.getKey().toLowerCase(Locale.ROOT));
        iterator.remove();
      }
    }
    for(String name:registered) if(!name.isEmpty()&&!players.containsKey(name))
      players.put(name,new Entry(UUID.randomUUID().toString()));
  }

  String playerId(String name) {
    Entry entry=players.get(name);
    return entry==null?"":entry.id;
  }

  String playerName(String id) {
    for(Map.Entry<String,Entry> item:players.entrySet()) if(item.getValue().id.equals(id))return item.getKey();
    return "";
  }

  private Entry find(String id) {
    for(Entry entry:players.values()) if(entry.id.equals(id))return entry;
    return null;
  }

  /** New saves carry an immutable owner. Legacy saves carry only the old name. */
  String savedOwner(JSONObject save) {
    if(save.has("campaignProfile")) {
      String id=save.optString("campaignProfile");
      return find(id)==null?"":id;
    }
    String name=save.optString("profile");
    if(retiredNames.contains(name.toLowerCase(Locale.ROOT)))return "";
    for(String registered:players.keySet()) if(registered.equalsIgnoreCase(name))return playerId(registered);
    return "";
  }

  boolean completed(String name,String mission) {
    Entry entry=players.get(name);
    return entry!=null && entry.completed.contains(mission);
  }

  // Explicit stage order: original Terran numbering skips 7/10, and the
  // expansion contains parallel scenarios rather than extra campaign stages.
  static final String[] CAMPAIGNS={"terran","zerg","protoss","expprotoss","expterran","expzerg"};
  private static final String[][] STAGES={
    {"terran01","terran02","terran03","terran04","terran05","terran06","terran08","terran09","terran11","terran12"},
    {"zerg01","zerg02","zerg03","zerg04","zerg05","zerg06","zerg07","zerg08","zerg09","zerg10"},
    {"protoss01","protoss02","protoss03","protoss04","protoss05","protoss06","protoss07","protoss08","protoss09","protoss10"},
    {"expprotoss01","expprotoss02","expprotoss03","expprotoss04","expprotoss05","expprotoss06","expprotoss07","expprotoss08"},
    {"expterran01","expterran02","expterran03","expterran04","expterran05a|expterran05b","expterran06","expterran07","expterran08"},
    {"expzerg01","expzerg02","expzerg03","expzerg04a|expzerg04b|expzerg04c|expzerg04d|expzerg04e|expzerg04f","expzerg05","expzerg06","expzerg07","expzerg08","expzerg09","expzerg10"}
  };

  private static int campaignIndex(String key) {
    for(int i=0;i<CAMPAIGNS.length;i++)if(CAMPAIGNS[i].equals(key))return i;
    return -1;
  }
  static String campaignKey(String mission) {
    if("terrantutorial".equals(mission))return "terran";
    if("expbonus".equals(mission))return "expzerg";
    for(int c=0;c<STAGES.length;c++)if(stage(c,mission)>=0)return CAMPAIGNS[c];
    return "";
  }
  private static int stage(int campaign,String mission) {
    for(int i=0;i<STAGES[campaign].length;i++)
      for(String variant:STAGES[campaign][i].split("\\|"))if(variant.equals(mission))return i;
    return -1;
  }
  /** The stock scripts use SET NEXT SCENARIO to choose another variant of
   * the next stage, and to unlock Dark Origin after The Reckoning. */
  static boolean nextVariant(String current,String canonical,String candidate) {
    if (candidate.equals(canonical)) return true;
    if (current.equals("expzerg09") && candidate.equals("expbonus")) return true;
    int c=campaignIndex(campaignKey(canonical));
    return c>=0 && stage(c,canonical)>=0 && stage(c,candidate)==stage(c,canonical);
  }

  static String previousCampaign(String key) {
    int i=campaignIndex(key);return i<=0||i==3?"":CAMPAIGNS[i-1];
  }
  static String campaignTitle(String key) {
    if("terran".equals(key))return "Terran";
    if("zerg".equals(key))return "Zerg";
    if("protoss".equals(key))return "Protoss";
    if("expprotoss".equals(key))return "Brood War Protoss";
    if("expterran".equals(key))return "Brood War Terran";
    if("expzerg".equals(key))return "Brood War Zerg";
    return "";
  }
  boolean unlockAll(String profile) {
    Entry entry=players.get(profile);return entry!=null&&entry.unlockAll;
  }
  boolean setUnlockAll(String profile,boolean enabled) {
    Entry entry=players.get(profile);
    if(entry==null||entry.unlockAll==enabled)return false;
    entry.unlockAll=enabled;return true;
  }
  boolean missionUnlocked(String profile,String mission) {
    Entry entry=players.get(profile);
    if(entry==null||!CampaignCatalog.supported(mission))return false;
    if(entry.unlockAll||entry.completed.contains(mission)||entry.unlocked.contains(mission))return true;
    if("terrantutorial".equals(mission))return true;
    // Dark Origin is earned by the authored victory chain, not merely by
    // finishing mission 9. Hidden resource variants are retained by exact ID.
    if("expbonus".equals(mission)||mission.matches("expzerg04[b-f]"))return false;
    int c=campaignIndex(campaignKey(mission));if(c<0)return false;
    int requested=stage(c,mission),reached=0;
    for(String done:entry.completed) {
      int n=stage(c,done);if(n>=0)reached=Math.max(reached,n+1);
    }
    for(String open:entry.unlocked) {
      int n=stage(c,open);if(n>=0)reached=Math.max(reached,n);
    }
    if(c==5&&entry.completed.contains("expbonus"))reached=9;
    return requested>=0&&requested<=reached;
  }
  boolean campaignComplete(String profile,String key) {
    Entry entry=players.get(profile);int c=campaignIndex(key);
    return entry!=null&&c>=0&&entry.completed.contains(STAGES[c][STAGES[c].length-1]);
  }
  /** Playing a campaign dismisses its order advice without granting progress. */
  boolean campaignStarted(String profile,String key) {
    Entry entry=players.get(profile);if(entry==null||campaignIndex(key)<0)return false;
    if(entry.startedCampaigns.contains(key))return true;
    // Earlier builds recorded wins, but not starts. A win proves play; an
    // unlocked mission alone does not (it may only have reached its briefing).
    for(String mission:entry.completed)if(campaignKey(mission).equals(key))return true;
    return false;
  }
  boolean recordStarted(String owner,String mission,boolean campaign,boolean replay,boolean multiplayer) {
    if(!campaign||replay||multiplayer||!CampaignCatalog.supported(mission))return false;
    Entry entry=find(owner);String key=campaignKey(mission);
    return entry!=null&&!key.isEmpty()&&entry.startedCampaigns.add(key);
  }
  String incompletePreviousCampaign(String profile,String key) {
    int last=campaignIndex(key);if(last<0)return "";
    for(int i=last<3?0:3;i<last;i++)if(!campaignComplete(profile,CAMPAIGNS[i]))return CAMPAIGNS[i];
    return "";
  }
  boolean previousCampaignUnfinished(String profile,String key) {
    String previous=previousCampaign(key);
    return !previous.isEmpty()&&!campaignComplete(profile,previous);
  }
  /** Preserve the scenario selected by a victory trigger or a resumed save. */
  boolean unlockScenario(String owner,String mission) {
    Entry entry=find(owner);
    return entry!=null&&CampaignCatalog.supported(mission)&&entry.unlocked.add(mission);
  }
  boolean completedStage(String profile,String mission) {
    if(!"expzerg04a".equals(mission))return completed(profile,mission);
    for(char variant='a';variant<='f';variant++)if(completed(profile,"expzerg04"+variant))return true;
    return false;
  }
  String missionVariant(String profile,String mission) {
    if(!"expzerg04a".equals(mission))return mission;
    Entry entry=players.get(profile);if(entry==null||entry.unlockAll)return mission;
    String selected=mission;
    for(String id:entry.completed)if(id.matches("expzerg04[a-f]"))selected=id;
    for(String id:entry.unlocked)if(id.matches("expzerg04[a-f]"))selected=id;
    return selected;
  }

  boolean record(String id,String mission,int outcome,boolean campaign,boolean replay,boolean multiplayer) {
    if(outcome!=1 || !campaign || replay || multiplayer || !CampaignCatalog.supported(mission))return false;
    Entry entry=find(id);
    return entry!=null && entry.completed.add(mission);
  }

  static int stageCount195(String key) {
    int c=campaignIndex(key);return c<0?0:STAGES[c].length;
  }
  int completedStageCount195(String profile,String key) {
    Entry entry=players.get(profile);int c=campaignIndex(key),count=0;
    if(entry==null||c<0)return 0;
    for(String stage:STAGES[c])for(String variant:stage.split("\\|"))
      if(entry.completed.contains(variant)){count++;break;}
    return count;
  }

  String serialize() {
    try {
      JSONArray list=new JSONArray();
      for(Map.Entry<String,Entry> item:players.entrySet()) {
        Entry entry=item.getValue();
        list.put(new JSONObject().put("name",item.getKey()).put("id",entry.id)
            .put("completed",new JSONArray(entry.completed))
            .put("unlocked",new JSONArray(entry.unlocked)).put("unlockAll",entry.unlockAll)
            .put("startedCampaigns",new JSONArray(entry.startedCampaigns)));
      }
      return new JSONObject().put("version",1).put("players",list)
          .put("retiredNames",new JSONArray(retiredNames)).toString();
    } catch(JSONException impossible) {throw new IllegalStateException(impossible);}
  }
}
