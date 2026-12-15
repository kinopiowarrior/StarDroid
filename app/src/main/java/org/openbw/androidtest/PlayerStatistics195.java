package org.openbw.androidtest;

import java.util.*;
import org.json.*;

/** Local, per-Player-ID totals. Credited session ranges are never evicted. */
final class PlayerStatistics195 {
  static final String KEY="player-statistics-v1", SAVE_KEY="statistics195";
  static final int CAMPAIGN=0, CUSTOM=1, MULTIPLAYER=2;
  static final int GAMES=0, WINS=1, LOSSES=2, DRAWS=3, SECONDS=4, LONGEST=5,
      KILLED=6, LOST=7, RAZED=8, BUILDINGS_LOST=9, MINERALS=10, GAS=11, TOTALS=12;
  static final long MAX=9007199254740991L;
  private static final int MAX_RANGES=8192;
  private final LinkedHashMap<String,Entry> entries=new LinkedHashMap<>();
  static final class Session {
    final String owner; final long number; final int mode;
    Session(String owner,long number,int mode){this.owner=owner;this.number=number;this.mode=mode;}
    JSONObject json() throws JSONException {return new JSONObject().put("owner",owner).put("number",number).put("mode",mode);}
  }
  static final class Entry {
    long next;
    final long[] totals=new long[TOTALS], modes=new long[3];
    final long[][] races=new long[3][4];
    final TreeMap<Long,Long> credited=new TreeMap<>();
  }
  static boolean ownerValid(String owner){return owner!=null&&owner.matches("[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}");}
  private static long number(Object value) {
    if(!(value instanceof Number))throw new IllegalArgumentException("Invalid statistics number");
    Number n=(Number)value;long v=n.longValue();
    if(v<0||v>MAX||new java.math.BigDecimal(n.toString()).compareTo(java.math.BigDecimal.valueOf(v))!=0)throw new IllegalArgumentException("Invalid statistics number");
    return v;
  }
  private static long[] values(JSONArray array,int length) throws JSONException {
    if(array.length()!=length)throw new IllegalArgumentException("Invalid statistics totals");
    long[] out=new long[length];for(int i=0;i<length;i++)out[i]=number(array.get(i));return out;
  }
  private static long sum(long[] array,int start,int end){long v=0;for(int i=start;i<end;i++){if(v>MAX-array[i])throw new IllegalArgumentException("Statistics overflow");v+=array[i];}return v;}
  static PlayerStatistics195 read(String raw) throws JSONException {
    PlayerStatistics195 stats=new PlayerStatistics195();
    if(raw==null||raw.isEmpty())return stats;
    JSONObject root=new JSONObject(raw);
    if(number(root.get("version"))!=1)throw new IllegalArgumentException("Unsupported player statistics");
    JSONArray players=root.getJSONArray("players");
    if(players.length()>32)throw new IllegalArgumentException("Too many statistics profiles");
    for(int i=0;i<players.length();i++) {
      JSONObject p=players.getJSONObject(i);String id=p.getString("id");
      if(!ownerValid(id)||stats.entries.containsKey(id))throw new IllegalArgumentException("Invalid statistics Player ID");
      Entry e=new Entry();e.next=number(p.get("next"));
      System.arraycopy(values(p.getJSONArray("totals"),TOTALS),0,e.totals,0,TOTALS);
      System.arraycopy(values(p.getJSONArray("modes"),3),0,e.modes,0,3);
      JSONArray races=p.getJSONArray("races");if(races.length()!=3)throw new IllegalArgumentException("Invalid statistics races");
      long raceGames=0;
      for(int r=0;r<3;r++) {e.races[r]=values(races.getJSONArray(r),4);if(sum(e.races[r],1,4)!=e.races[r][0])throw new IllegalArgumentException("Invalid race results");raceGames+=e.races[r][0];}
      if(sum(e.totals,WINS,DRAWS+1)!=e.totals[GAMES]||sum(e.modes,0,3)!=e.totals[GAMES]||raceGames!=e.totals[GAMES]
          ||e.totals[LONGEST]>e.totals[SECONDS]||e.totals[GAMES]>e.next)throw new IllegalArgumentException("Inconsistent statistics totals");
      for(int outcome=1;outcome<=3;outcome++)if(e.races[0][outcome]+e.races[1][outcome]+e.races[2][outcome]!=e.totals[outcome])
        throw new IllegalArgumentException("Inconsistent race outcomes");
      if(e.totals[GAMES]==0)for(long value:e.totals)if(value!=0)throw new IllegalArgumentException("Totals without completed games");
      JSONArray ranges=p.getJSONArray("credited");if(stats.rangeCount()+ranges.length()>MAX_RANGES)throw new IllegalArgumentException("Statistics ledger is full");
      long last=0,creditedCount=0;
      for(int n=0;n<ranges.length();n++) {
        long[] pair=values(ranges.getJSONArray(n),2);long from=pair[0],to=pair[1];
        if(from<=last||from<1||to<from||to>e.next||(last>0&&from==last+1))throw new IllegalArgumentException("Invalid statistics ledger");
        e.credited.put(from,to);creditedCount+=to-from+1;last=to;
      }
      if(creditedCount!=e.totals[GAMES])throw new IllegalArgumentException("Statistics ledger mismatch");
      stats.entries.put(id,e);
    }
    return stats;
  }
  private int rangeCount(){int count=0;for(Entry e:entries.values())count+=e.credited.size();return count;}
  void retain(Set<String> owners){entries.keySet().retainAll(owners);}
  static Set<String> owners(CampaignProgress progress,List<String> names) {
    Set<String> ids=new HashSet<>();for(String name:names)ids.add(progress.playerId(name));return ids;
  }
  Entry entry(String owner){Entry e=entries.get(owner);return e==null?new Entry():e;}
  Session begin(String owner,int mode) {
    if(!ownerValid(owner)||mode<0||mode>2)throw new IllegalArgumentException("Invalid statistics session");
    Entry e=entries.get(owner);
    if(e==null){if(entries.size()>=32)throw new IllegalArgumentException("Too many statistics profiles");e=new Entry();entries.put(owner,e);}
    if(e.next>=MAX)throw new IllegalArgumentException("Statistics ledger is full");
    return new Session(owner,++e.next,mode);
  }
  /** Old saves have no identity and must not be guessed into lifetime totals. */
  Session resume(JSONObject metadata,String owner) {
    try {
      JSONObject saved=metadata.optJSONObject(SAVE_KEY);if(saved==null)return null;
      String id=saved.getString("owner");long n=number(saved.get("number")),savedMode=number(saved.get("mode"));
      if(savedMode>1)return null;int mode=(int)savedMode;
      Entry e=entries.get(id);
      if(!id.equals(owner)||e==null||n<1||n>e.next||mode<0||mode>1)return null;
      return new Session(id,n,mode);
    }catch(Exception invalid){return null;}
  }
  private static boolean credited(Entry e,long number) {
    Map.Entry<Long,Long> before=e.credited.floorEntry(number);return before!=null&&before.getValue()>=number;
  }
  private static void credit(Entry e,long n) {
    long start=n,end=n;
    Map.Entry<Long,Long> left=e.credited.floorEntry(n),right=e.credited.ceilingEntry(n);
    if(left!=null&&left.getValue()==n-1){start=left.getKey();e.credited.remove(left.getKey());}
    if(right!=null&&right.getKey()==n+1){end=right.getValue();e.credited.remove(right.getKey());}
    e.credited.put(start,end);
  }
  // One display clock for replay positions, saved games, results and new profile entries.
  // This is the existing 42 ms match clock. Trigger time advances separately.
  static int displaySeconds243(long frames) {
    return (int)(Math.max(0L,frames)*42L/1000L);
  }
  private static long scoreField243(String text,int field) {
    // Score dwords can wrap. The two resource balances can legitimately be
    // negative after a refund or grant. None of these fields feed career totals.
    if((field==7||field>=12&&field<=15)&&text.matches("-[0-9]{1,10}"))return Integer.parseInt(text);
    return wireNumber(text);
  }
  private static long wireNumber(String text) {
    if(text==null||!text.matches("[0-9]{1,10}"))throw new IllegalArgumentException("Invalid score value");
    long value=Long.parseLong(text);if(value>Integer.MAX_VALUE)throw new IllegalArgumentException("Invalid score value");return value;
  }
  static final class Score {
    final long seconds;final long[] row;
    Score(long seconds,long[] row){this.seconds=seconds;this.row=row;}
  }
  static Score score(String raw,int outcome) {
    try {
      if(raw==null||outcome<1||outcome>3)return null;
      String[] lines=raw.split("\n",-1),header=lines[0].split("\t",-1);
      if(header.length<2||wireNumber(header[0])!=outcome)return null;
      long seconds=displaySeconds243(wireNumber(header[1]));long[] local=null;
      for(int i=1;i<lines.length;i++) {
        if(lines[i].isEmpty()&&i==lines.length-1)continue;
        String[] f=lines[i].split("\t",-1);if(f.length<19)return null;
        long[] row=new long[19];for(int n=0;n<row.length;n++)row[n]=scoreField243(f[n],n);
        if(row[0]>1||row[16]>7)return null;
        if(row[0]==1){if(local!=null||row[1]>2)return null;local=row;}
      }
      return local==null?null:new Score(seconds,local);
    }catch(RuntimeException invalid){return null;}
  }
  boolean finish(Session session,int outcome,String raw) {
    if(session==null)return false;
    Entry e=entries.get(session.owner);
    if(e==null||session.number<1||session.number>e.next||session.mode<0||session.mode>2||credited(e,session.number))return false;
    Score score=score(raw,outcome);if(score==null)return false;
    long[] add=new long[TOTALS];add[GAMES]=1;add[outcome]=1;add[SECONDS]=score.seconds;
    add[KILLED]=score.row[8];add[LOST]=score.row[9];add[RAZED]=score.row[10];add[BUILDINGS_LOST]=score.row[11];
    add[MINERALS]=score.row[5];add[GAS]=score.row[6];
    for(int i=0;i<TOTALS;i++)if(e.totals[i]>MAX-add[i])return false;
    Map.Entry<Long,Long> left=e.credited.floorEntry(session.number),right=e.credited.ceilingEntry(session.number);
    if(rangeCount()>=MAX_RANGES&&(left==null||left.getValue()!=session.number-1)&&(right==null||right.getKey()!=session.number+1))return false;
    for(int i=0;i<TOTALS;i++)e.totals[i]+=add[i];
    e.totals[LONGEST]=Math.max(e.totals[LONGEST],score.seconds);e.modes[session.mode]++;
    e.races[(int)score.row[1]][0]++;e.races[(int)score.row[1]][outcome]++;
    credit(e,session.number);return true;
  }
  String serialize() throws JSONException {
    JSONArray players=new JSONArray();
    for(Map.Entry<String,Entry> item:entries.entrySet()) {
      Entry e=item.getValue();JSONArray races=new JSONArray(),ranges=new JSONArray();
      for(long[] race:e.races)races.put(array(race));
      for(Map.Entry<Long,Long> range:e.credited.entrySet())ranges.put(new JSONArray().put(range.getKey()).put(range.getValue()));
      players.put(new JSONObject().put("id",item.getKey()).put("next",e.next).put("totals",array(e.totals))
          .put("modes",array(e.modes)).put("races",races).put("credited",ranges));
    }
    return new JSONObject().put("version",1).put("players",players).toString();
  }
  private static JSONArray array(long[] values){JSONArray array=new JSONArray();for(long n:values)array.put(n);return array;}
  /** Old archives did not include statistics. Keep only matching immutable owners. */
  static String restored(JSONObject profile,String existing) throws JSONException {
    JSONArray names=profile.getJSONArray("profiles");ArrayList<String> list=new ArrayList<>();
    for(int i=0;i<names.length();i++)list.add(names.getString(i));
    CampaignProgress campaign=new CampaignProgress(profile.getJSONObject("campaign").toString(),list);
    Set<String> ids=owners(campaign,list);
    PlayerStatistics195 stats;
    if(profile.has("statistics")) {
      validateBackup(profile.getJSONObject("statistics"),ids);
      stats=read(profile.getJSONObject("statistics").toString());
    } else {stats=read(existing);stats.retain(ids);}
    return stats.serialize();
  }
  static void validateBackup(JSONObject json,Set<String> owners) throws JSONException {
    PlayerStatistics195 stats=read(json.toString());
    if(!owners.containsAll(stats.entries.keySet()))throw new IllegalArgumentException("Statistics profile mismatch");
  }
}
