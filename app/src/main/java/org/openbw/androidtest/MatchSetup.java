package org.openbw.androidtest;

import java.io.IOException;
import java.util.Arrays;
import org.json.*;

/** Shared, validated setup for custom games and all network players. */
final class MatchSetup {
  static final int COLOR_COUNT=12;
  static final int EXPANDED_LARVA_SELECTION113=1, SINGLE_LARVA_MORPH113=2,
      AUTO_HARVEST113=4, SMART_CAST113=8, MATCH_OPTIONS_MASK113=15;
  int matchOptions113=0; // Immutable match rules, never campaign/device controls.
  static boolean validMatchOptions113(int options){return options>=0&&(options&~MATCH_OPTIONS_MASK113)==0;}
  boolean matchOption113(int option){return (matchOptions113&option)!=0;}
  static int migrateLarvaPreferences113(boolean originalSelection,boolean singleMorph){
    return (originalSelection?0:EXPANDED_LARVA_SELECTION113)|(singleMorph?SINGLE_LARVA_MORPH113:0);
  }
  static final String[] DIFFICULTIES112={"Easy","Normal","Hard","Original"};
  static boolean validDifficulty112(int value){return value>=0&&value<DIFFICULTIES112.length;}
  String difficultyLabel112(){return DIFFICULTIES112[difficulty];}
  void cycleDifficulty112(){if(!useMapSettings)difficulty=(difficulty+1)%DIFFICULTIES112.length;}
  static final String[] RACES={"Zerg","Terran","Protoss"};
  static final String[] SPEEDS={"Slowest","Slower","Slow","Normal","Fast","Faster","Fastest"};
  static final int[] FRAME_MS={167,111,83,67,56,48,42};
  final int[] controllers=new int[8],races=new int[8],teams=new int[8],colors=new int[8]; // closed, human, computer
  // Keep scenario player indexes intact. P2/P7 may be the only human positions.
  final int[] mapOwners=new int[8],mapRaces=new int[8],mapForces=new int[8];
  int speed=6,difficulty=2,starts=4;
  // Zero is retained only when loading a pre99 save. New UMS games choose an
  // explicit timing ABI; the transport packet size is a separate setting.
  int eudTiming99=1;
  int eudOptions109=1; // bit0 recovery defaults on; bit1 expanded wireframes
  boolean freeForAll,teamGame,heroMode,useMapSettings;
  // Observer is a presentation row, never an engine race or combatant. These
  // transient lobby fields are deliberately absent from saved match metadata.
  boolean localObserver159;
  private int observerReservedSlot160=-1;
  int localSlot159(){return localObserver159?0:firstHumanSlot();}
  void setLocalObserver159(boolean enabled) {
    if(useMapSettings)throw new IllegalStateException("Observer requires a non-UMS skirmish.");
    if(enabled==localObserver159){if(enabled)prepareObserverLobby160();return;}
    localObserver159=enabled;
    if(enabled){
      // Becoming an observer removes the human, not the existing computers.
      // Only fill vacant combat positions when fewer than two bots remain.
      controllers[0]=0;
      int active=0;for(int i=0;i<starts;i++)if(controllers[i]==2)active++;
      for(int i=0;i<starts&&active<2;i++)if(controllers[i]==0){controllers[i]=2;active++;}
      prepareObserverLobby160();
    }
    else {
      // A bot occupying the human position can move into a free map position.
      // Preserve its complete identity; only a full map forces its removal.
      if(controllers[0]==2)for(int i=1;i<starts;i++)if(controllers[i]==0){
        controllers[i]=2;
        int value=races[i];races[i]=races[0];races[0]=value;
        value=teams[i];teams[i]=teams[0];teams[0]=value;
        value=colors[i];colors[i]=colors[0];colors[0]=value;
        break;
      }
      controllers[0]=1;
      observerReservedSlot160=-1;
    }
  }
  void prepareObserverLobby160() {
    if(!localObserver159||useMapSettings)return;
    if(starts<8){
      observerReservedSlot160=-1;
    }else if(observerReservedSlot160<0||controllers[observerReservedSlot160]!=0){
      observerReservedSlot160=-1;
      for(int i=0;i<starts;i++)if(controllers[i]==0){observerReservedSlot160=i;break;}
      if(observerReservedSlot160<0){observerReservedSlot160=0;controllers[0]=0;}
    }
  }
  int localRosterRows160(){return localObserver159?Math.min(8,starts+1):starts;}
  int localRosterSlot160(int row){
    if(row<0||row>=localRosterRows160())return -2;
    if(!localObserver159)return row;
    if(row==0)return -1;
    for(int slot=0;slot<starts;slot++)if(slot!=observerReservedSlot160&&--row==0)return slot;
    return -2;
  }
  void toggleLocalComputer160(int slot){
    if(useMapSettings||slot<0||slot>=starts||slot==observerReservedSlot160||!localObserver159&&slot==0)return;
    controllers[slot]=controllers[slot]==2?0:2;
  }
  void validateRestoredObserver159(boolean observer)throws IOException {
    if(observer!=localObserver159)throw new IOException("Saved observer role disagrees with the match setup.");
  }
  MatchSetup(boolean multiplayer) {
    for(int i=0;i<colors.length;i++)colors[i]=i;
    Arrays.fill(teams,2);teams[0]=1;Arrays.fill(races,1);controllers[0]=1;controllers[1]=multiplayer?1:2;
  }
  boolean colorAvailable(int slot,int color){
    if(useMapSettings||slot<0||slot>=starts||controllers[slot]==0||color<0||color>=COLOR_COUNT)return false;
    for(int i=0;i<starts;i++)if(i!=slot&&controllers[i]!=0&&colors[i]==color)return false;
    return true;
  }
  boolean setColor(int slot,int color){
    if(!colorAvailable(slot,color))return false;
    int old=colors[slot];
    // Closed slots do not reserve colors. Keep their assignments unique so a
    // later slot opening cannot silently duplicate an active player's color.
    for(int i=0;i<8;i++)if(i!=slot&&colors[i]==color)colors[i]=old;
    colors[slot]=color;return true;
  }
  int frameMs(){return FRAME_MS[speed];}
  int nativeEudTiming(){return useMapSettings?eudTiming99:0;}
  int nativeEudOptions109(){return useMapSettings?eudOptions109:0;}
  void validateRestoredEudOptions109(int actual)throws IOException {
    if(actual!=nativeEudOptions109())throw new IOException("Saved EUD options disagree with the match setup.");
  }
  String eudTimingLabel(){return eudTiming99==2?"EUD: Modern":eudTiming99==1?"EUD: Classic 1.16.1":"EUD: Legacy StarDroid";}
  String mode(){return useMapSettings?"Use Map Settings":teamGame?"Teams":freeForAll?"Free for All":"Melee";}
  // Enter/leave UMS through setMapSettings or a new melee setup: toggling the
  // flag alone would lose the scenario's immutable player-slot constraints.
  void cycleMode(){if(useMapSettings)return;if(teamGame){teamGame=false;freeForAll=false;}else if(freeForAll){freeForAll=false;teamGame=true;}else freeForAll=true;}
  boolean hasOpponents(){if(useMapSettings)return true;int side=-1;for(int i=0;i<starts;i++)if(controllers[i]!=0){if(side<0)side=teams[i];else if(!teamGame||teams[i]!=side)return true;}return false;}
  void limit(int n){if(useMapSettings)return;starts=Math.max(1,Math.min(8,n));for(int i=starts;i<8;i++)controllers[i]=0;if(localObserver159)prepareObserverLobby160();}
  boolean humanSlot(int slot){return slot>=0&&slot<8&&(!useMapSettings||mapOwners[slot]==2||mapOwners[slot]==6);}
  boolean computerSlot(int slot){return slot>=0&&slot<8&&useMapSettings&&(mapOwners[slot]==1||mapOwners[slot]==5);}
  boolean raceSelectable(int slot){return slot>=0&&slot<8&&(!useMapSettings||humanSlot(slot)&&mapRaces[slot]==5);}
  boolean controllerAllowed(int slot,int controller){return slot>=0&&slot<starts&&controller>=0&&controller<=2&&(!useMapSettings||(humanSlot(slot)?controller<=1:computerSlot(slot)?controller==2:controller==0));}
  int firstHumanSlot(){for(int i=0;i<8;i++)if(controllers[i]==1)return i;return -1;}
  int humanSlots(){int n=0;for(int i=0;i<8;i++)if(useMapSettings?humanSlot(i):controllers[i]==1)n++;return n;}
  String raceLabel(int slot){return useMapSettings&&mapRaces[slot]==6?"Random":RACES[races[slot]];}
  void selectSoloSlot(int slot){
    if(!useMapSettings||!humanSlot(slot))return;
    for(int i=0;i<8;i++)if(humanSlot(i))controllers[i]=i==slot?1:0;
  }
  void setMapSettings(int[] owners,int[] side,int[] forces,boolean multiplayer,int preferredHuman)throws IOException {
    if(owners==null||side==null||forces==null||owners.length<8||side.length<8||forces.length<8)throw new IOException("Missing map player settings.");
    System.arraycopy(owners,0,mapOwners,0,8);System.arraycopy(side,0,mapRaces,0,8);System.arraycopy(forces,0,mapForces,0,8);
    useMapSettings=true;freeForAll=teamGame=heroMode=localObserver159=false;observerReservedSlot160=-1;starts=8;
    java.util.Random random=new java.util.Random();
    for(int i=0;i<8;i++) {
      if(mapOwners[i]<0||mapOwners[i]>8||mapRaces[i]<0||mapRaces[i]>7||mapForces[i]<-1||mapForces[i]>3)throw new IOException("Unsupported map player settings.");
      controllers[i]=computerSlot(i)?2:humanSlot(i)?1:0;teams[i]=Math.max(1,mapForces[i]+1);
      races[i]=mapRaces[i]<=2?mapRaces[i]:mapRaces[i]==6?random.nextInt(3):1;
    }
    if(firstHumanSlot()<0)throw new IOException("This map has no human player slots.");
    if(!multiplayer)selectSoloSlot(humanSlot(preferredHuman)?preferredHuman:firstHumanSlot());
  }
  void checkMapSettings(int[] owners,int[] side,int[] forces)throws IOException {
    if(!useMapSettings)return;
    for(int i=0;i<8;i++)if(owners[i]!=mapOwners[i]||side[i]!=mapRaces[i]||forces[i]!=mapForces[i])throw new IOException("Player settings differ from the selected map.");
  }
  // In older rooms the existing Hero Mode bit selected exactly revision 1.
  // The optional manifest gives a new peer an explicit compatibility check.
  private static final int RULE_API=1, HERO_RULE_ID=1, HERO_RULE_REVISION=1;
  private static JSONObject heroRulesManifest() throws JSONException {
    return new JSONObject().put("api",RULE_API).put("active",new JSONArray()
        .put(new JSONArray().put(HERO_RULE_ID).put(HERO_RULE_REVISION)));
  }

  private static void checkRulesManifest(JSONObject packet,boolean heroes) throws Exception {
    if(!packet.has("customRules"))return;
    JSONObject manifest=packet.optJSONObject("customRules");
    if(manifest==null || !Integer.valueOf(RULE_API).equals(manifest.opt("api")))
      throw new IOException("Unsupported custom-rule hook API.");
    JSONArray active=manifest.optJSONArray("active");
    if(active==null || active.length()!=(heroes?1:0))
      throw new IOException("Custom rules disagree with the game settings.");
    if(heroes) {
      JSONArray entry=active.optJSONArray(0);
      if(entry==null || entry.length()!=2 || !Integer.valueOf(HERO_RULE_ID).equals(entry.opt(0))
          || !Integer.valueOf(HERO_RULE_REVISION).equals(entry.opt(1)))
        throw new IOException("Unknown custom rule or revision.");
    }
  }

  JSONObject json() throws JSONException {
    JSONObject j=new JSONObject();j.put("races",new JSONArray(races));j.put("controllers",new JSONArray(controllers));
    if(localObserver159)j.put("localObserver159",true);
    if(heroMode)j.put("customRules",heroRulesManifest());
    j.put("matchOptions113",matchOptions113);j.put("speed",speed);j.put("difficulty",difficulty);j.put("starts",starts);j.put("ffa",freeForAll);j.put("teams",new JSONArray(teams));j.put("teamGame",teamGame);j.put("heroMode",heroMode);j.put("ums",useMapSettings);if(!useMapSettings)j.put("colors",new JSONArray(colors));
    if(useMapSettings){j.put("eudOptions",eudOptions109);j.put("eudTiming",eudTiming99);j.put("mapOwners",new JSONArray(mapOwners));j.put("mapRaces",new JSONArray(mapRaces));j.put("mapForces",new JSONArray(mapForces));}return j;
  }
  static MatchSetup read(JSONObject j,boolean multiplayer) throws Exception {
    MatchSetup s=new MatchSetup(multiplayer);
    s.speed=j.getInt("speed");Object rawDifficulty=j.get("difficulty");
    if(!(rawDifficulty instanceof Number))throw new IOException("Invalid CPU difficulty.");
    double difficultyValue=((Number)rawDifficulty).doubleValue();
    if(!Double.isFinite(difficultyValue)||difficultyValue!=Math.floor(difficultyValue)||difficultyValue<0||difficultyValue>=DIFFICULTIES112.length)throw new IOException("Invalid CPU difficulty.");
    s.difficulty=(int)difficultyValue;s.starts=j.getInt("starts");s.freeForAll=j.getBoolean("ffa");
    if(s.speed<0||s.speed>6||!validDifficulty112(s.difficulty)||s.starts<(multiplayer?2:1)||s.starts>8)throw new IOException("Invalid game settings");
    if(j.has("matchOptions113")) {
      Object raw=j.get("matchOptions113");
      if(!(raw instanceof Number))throw new IOException("Invalid match options.");
      double value=((Number)raw).doubleValue();
      if(!Double.isFinite(value)||value!=Math.floor(value)||value<0||value>MATCH_OPTIONS_MASK113)throw new IOException("Invalid match options.");
      s.matchOptions113=(int)value;
    }
    s.teamGame=j.optBoolean("teamGame",false);s.heroMode=j.optBoolean("heroMode",false);s.useMapSettings=j.optBoolean("ums",false);
    checkRulesManifest(j,s.heroMode);
    if(j.has("localObserver159")) {
      Object raw=j.get("localObserver159");
      if(!(raw instanceof Boolean))throw new IOException("Invalid observer role.");
      s.localObserver159=(Boolean)raw;
    }
    if(s.localObserver159&&(multiplayer||s.useMapSettings))throw new IOException("Observer is available in local non-UMS skirmishes only.");
    if(s.useMapSettings) {
      if(s.starts!=8||s.teamGame||s.freeForAll||s.heroMode)throw new IOException("Use Map Settings keeps the map's game rules.");
      s.eudTiming99=0;
      s.eudOptions109=0; // Older saved setups omitted the field and used strict errors.
      if(j.has("eudTiming")) {
        Object raw=j.get("eudTiming");
        if(!(raw instanceof Number))throw new IOException("Invalid EUD timing setting.");
        double value=((Number)raw).doubleValue();
        if(value<0||value>2||value!=Math.floor(value))throw new IOException("Invalid EUD timing setting.");
        s.eudTiming99=(int)value;
      }
      if(j.has("eudOptions")) {
        Object raw=j.get("eudOptions");
        if(!(raw instanceof Number))throw new IOException("Invalid EUD options.");
        double value=((Number)raw).doubleValue();
        if(!Double.isFinite(value)||value<0||value>3||value!=Math.floor(value))throw new IOException("Invalid EUD options.");
        s.eudOptions109=(int)value;
      }
      JSONArray owners=j.getJSONArray("mapOwners"),side=j.getJSONArray("mapRaces"),forces=j.getJSONArray("mapForces");
      if(owners.length()!=8||side.length()!=8||forces.length()!=8)throw new IOException("Invalid map player settings");
      for(int i=0;i<8;i++) {
        s.mapOwners[i]=owners.getInt(i);s.mapRaces[i]=side.getInt(i);s.mapForces[i]=forces.getInt(i);
        if(s.mapOwners[i]<0||s.mapOwners[i]>8||s.mapRaces[i]<0||s.mapRaces[i]>7||s.mapForces[i]<-1||s.mapForces[i]>3)throw new IOException("Invalid map player settings");
      }
    }else if(j.has("eudTiming")||j.has("eudOptions"))throw new IOException("EUD options require Use Map Settings.");
    if(s.teamGame&&s.freeForAll)throw new IOException("Choose Teams or Free for All");
    JSONArray team=j.optJSONArray("teams");if(team!=null){if(team.length()!=8)throw new IOException("Invalid teams");for(int i=0;i<8;i++){s.teams[i]=team.getInt(i);if(s.teams[i]<1||s.teams[i]>8)throw new IOException("Invalid team number");}}
    JSONArray colors=j.optJSONArray("colors");
    if(!s.useMapSettings&&colors!=null){
      if(colors.length()!=8)throw new IOException("Invalid player colors");
      boolean[] used=new boolean[COLOR_COUNT];
      for(int i=0;i<8;i++){
        int color=colors.getInt(i);
        if(color<0||color>=COLOR_COUNT||used[color])throw new IOException("Invalid player colors");
        s.colors[i]=color;used[color]=true;
      }
    }
    JSONArray r=j.getJSONArray("races"),c=j.getJSONArray("controllers");
    if(r.length()!=8||c.length()!=8)throw new IOException("Invalid player slots");
    for(int i=0;i<8;i++) {
      s.races[i]=r.getInt(i);s.controllers[i]=c.getInt(i);
      if(s.races[i]<0||s.races[i]>2||s.controllers[i]<0||s.controllers[i]>2||i>=s.starts&&s.controllers[i]!=0 ||
        !s.useMapSettings&&!multiplayer&&(s.localObserver159?s.controllers[i]==1:(i==0?s.controllers[i]!=1:s.controllers[i]==1)))throw new IOException("Invalid player slot");
      if(s.useMapSettings&&(!s.controllerAllowed(i,s.controllers[i])||s.mapRaces[i]<=2&&s.races[i]!=s.mapRaces[i]||s.teams[i]!=Math.max(1,s.mapForces[i]+1)))throw new IOException("Player settings differ from the map.");
    }
    int humans=0;for(int c0:s.controllers)if(c0==1)humans++;
    if(s.localObserver159) {
      if(humans!=0)throw new IOException("Observers do not occupy player slots.");
      if(!s.hasOpponents())throw new IOException(s.teamGame?"Choose at least two opposing computer teams.":"Choose at least two computers to observe.");
    } else if(humans==0)throw new IOException("A game needs a human player");
    if(s.useMapSettings&&!multiplayer&&humans!=1)throw new IOException("Choose one player slot for single player.");
    return s;
  }
  MatchSetup copy() throws Exception{MatchSetup s=new MatchSetup(false);System.arraycopy(controllers,0,s.controllers,0,8);System.arraycopy(races,0,s.races,0,8);s.speed=speed;s.difficulty=difficulty;s.matchOptions113=matchOptions113;s.starts=starts;s.freeForAll=freeForAll;s.teamGame=teamGame;s.heroMode=heroMode;s.useMapSettings=useMapSettings;s.localObserver159=localObserver159;s.observerReservedSlot160=observerReservedSlot160;s.eudTiming99=eudTiming99;s.eudOptions109=eudOptions109;System.arraycopy(teams,0,s.teams,0,8);System.arraycopy(colors,0,s.colors,0,8);System.arraycopy(mapOwners,0,s.mapOwners,0,8);System.arraycopy(mapRaces,0,s.mapRaces,0,8);System.arraycopy(mapForces,0,s.mapForces,0,8);return s;}
}
