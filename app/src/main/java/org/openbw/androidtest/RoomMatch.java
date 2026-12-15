package org.openbw.androidtest;

import java.io.*;
import java.util.*;
import org.json.*;

/** Host-relayed eight-player lockstep. The host assigns slots; every device verifies the same world. */
final class RoomMatch {
  interface Engine {
    long[] prepare(byte[] map,MatchSetup settings,int slot,boolean expansion)throws Exception;
    default JSONObject coreData139()throws Exception {return null;}
    default void sessionIdentity(byte[][] playerNames,int hostSlot)throws Exception {}
    byte[] collect();long hash();void apply(byte[][] commands);void step();
    default void chat(String text) {}
    default void privateLine198(String text) {}
    default boolean nativeChat203(){return false;}
    default void gameChat203(int sender,String prefix,String name,String text) {}
    default int worldFrame198(){return 0;}
    default int frameMs(int speedIndex) {return 0;}
    default boolean gamePaused() {return false;}
    default int dropWaitSeconds() {return -1;}
    default long dropClock105() {return 0;}
    // Headless engines need no presentation; Android waits for the local Start button.
    default boolean briefing140() {return false;}
    default void briefingCancelled140() {}
    byte[] snapshot()throws Exception;void restore(byte[] state)throws Exception;
    void started();void stopped(String reason,boolean surrendered);void countdown(int seconds);void reloading();
  }
  interface Link {void send(int peer,byte[] packet);void drop(int peer);void close();}
  interface Saved {void complete(byte[] snapshot)throws Exception;}
  interface Clock {long now();}
  final boolean host;final String name;
  MatchSetup setup=new MatchSetup(true);
  // Transport membership is independent of the eight native simulation slots.
  private boolean allowObservers204,wantObserver204,localObserver204;
  private final LinkedHashMap<Integer,String> observers204=new LinkedHashMap<>();
  boolean observersAllowed204(){return allowObservers204;}
  private boolean observerPlace204(){return allowObservers204&&observers204.size()<RoomProtocol.MAX_OBSERVERS204;}
  boolean acceptingJoins204(){
    return host&&!closed&&!playing&&!briefing140&&countdown==0&&(joined()<humans()||observerPlace204());
  }
  boolean observing204(){return localObserver204;}
  boolean requestObserver204(boolean observe){
    if(host||connected||closed)return false;
    wantObserver204=observe;return true;
  }
  void allowObservers204(boolean allow)throws Exception{
    if(!host||closed||playing||briefing140||countdown!=0||allow==allowObservers204)return;
    if(!allow)for(Peer peer:new ArrayList<>(peers.values()))if(peer.observer204)
      dismissObserver204(peer,"The host closed observer places");
    allowObservers204=allow;
    publishObservers204();
  }
  boolean observerReady204(int id){Peer p=peers.get(id);return p!=null&&p.observer204&&p.ready;}
  String observerRoster204(){return String.join(", ",observers204.values());}
  int activeHumanPlayers204(){
    int n=0;
    for(int i=0;i<occupants.length;i++)
      if(occupants[i]>=0&&setup.controllers[i]==1&&turn<departed[i])n++;
    return n;
  }
  final int[] occupants=new int[8];final String[] names=new String[8];
  final ArrayList<String> chat=new ArrayList<String>();
  int localSlot,countdown;boolean connected,ready,playing,closed,expansion,resuming;
  boolean briefing140,briefingReady140;
  private int briefingRound140;
  String status="Connecting…",mapName="",peerName="Host";
  private final Engine engine;private final Link link;private final Clock clock;private final NearbyMatch.MapCache cache;
  private final LinkedHashMap<Integer,Peer> peers=new LinkedHashMap<Integer,Peer>();
  private final TreeMap<Integer,Input[]> inputs=new TreeMap<Integer,Input[]>();
  private final TreeMap<Integer,Long> hashes=new TreeMap<Integer,Long>();
  private final int[] departed=new int[8];
  private final int[] departureReason105=new int[8];
  private final TreeMap<Integer,Long> dropRecords105=new TreeMap<Integer,Long>();
  private long dropWindowAt105=-1;private int dropWindowSeconds105;
  private int epoch,turn,remaining,barrier=-1,pauseSequence,remotePauseSequence=-1;
  private boolean prepared,hello,localPaused,remotePaused,finished,blocked,resetElapsed;
  private boolean matchOptionsEditing135,matchOptionsPending135;
  private long initialHash,assetHash,countdownEnd,lastTick=-1,lastStep=-1,lastPing,sampleAt,framesDone,waitMs,waitingAt=-1;
  private long sampleFrames,sampleWait,activeMs,sampleActive,tx,rx,sampleTx,sampleRx,recoveries;
  private int maxSteps,recentMaxSteps,maxGap,recentMaxGap;
  private double accumulator;
  // A network exchange groups whole native provider turns. Saves, EUD clocks and replays keep their four-frame cadence.
  private static final byte[][] emptyNativeTurn198=new byte[8][0];
  private int turnFrames198=4,firstFrame198;
  private final ArrayDeque<String> hashHistory198=new ArrayDeque<>();
  private String desync198="";
  private String networkSummary="Measuring network…";
  private JSONObject localCoreData139;
  private String dataCheck139="";
  private Blob mapBlob,stateBlob;private byte[] map;private RoomSnapshot resume;private Saved savePending;
  private Receiver mapReceiver,stateReceiver;
  private static final class Input {final long hash;final byte[] bytes;Input(long h,byte[] b){hash=h;bytes=b;}}
  private static final class Peer {
    final int id;String name="Player";boolean supportsObservers204,observer204,hello,ready,paused,finished,briefingReady140;long seen,pingAt=-1;int highest=-1;
    long rejectionDeadline198=-1;
    int lastWhisper198;
    double controlCredit198=16;
    long controlTime198;
    boolean acceptControl198(int type,long now){
      int cost;
      switch(type){
        case RoomProtocol.RACE:case RoomProtocol.COLOR:cost=8;break;
        case RoomProtocol.CHAT:case RoomProtocol.WHISPER:cost=1;break;
        default:return true;
      }
      controlCredit198=Math.min(16,controlCredit198+Math.max(0L,now-controlTime198)/250.0);
      controlTime198=now;
      if(controlCredit198<cost)return false;
      controlCredit198-=cost;return true;
    }
    double roundTripMs=-1;long lastPong=-1;
    int mapOffset,mapSent,stateOffset,stateSent;boolean mapAck,stateAck,mapVerified;
    JSONObject coreData139;
    Peer(int i,long now){id=i;seen=now;}
    void reset(){ready=briefingReady140=false;highest=-1;mapOffset=mapSent=stateOffset=stateSent=0;mapAck=stateAck=mapVerified=false;}
  }
  private static final class Blob {
    final byte[] raw,wire;final String digest;final boolean compressed;
    Blob(byte[] b)throws Exception{raw=b;wire=NearbyMapCodec.encode(b);compressed=wire!=raw;digest=NearbyProtocol.digest(b);}
    JSONObject json()throws Exception{JSONObject j=new JSONObject();j.put("size",raw.length);j.put("wire",wire.length);j.put("digest",digest);j.put("zip",compressed);return j;}
  }
  private static final class Receiver {
    final int size;final String digest;final boolean compressed;final byte[] wire;int offset,ack;
    Receiver(JSONObject j,int limit)throws Exception{
      size=j.getInt("size");int n=j.getInt("wire");digest=j.getString("digest");compressed=j.getBoolean("zip");
      if(size<8||size>limit||n<1||n>limit||!digest.matches("[0-9a-f]{64}")||!compressed&&size!=n)throw new IOException("Invalid game transfer");wire=new byte[n];
    }
    boolean put(int at,byte[] data)throws Exception{
      if(at!=offset||data.length!=Math.min(RoomProtocol.MAX,wire.length-offset)||data.length==0)throw new IOException("Unexpected game transfer data");
      System.arraycopy(data,0,wire,offset,data.length);offset+=data.length;return offset==wire.length;
    }
    byte[] decode(int limit)throws Exception{byte[] b=NearbyMapCodec.decode(wire,size,compressed,limit);if(!digest.equals(NearbyProtocol.digest(b)))throw new IOException("Game transfer checksum differs");return b;}
  }
  RoomMatch(boolean h,int race,String n,Engine e,Link l,NearbyMatch.MapCache c,Clock t){
    host=h;name=NearbyProtocol.name(n);engine=e;link=l;cache=c;clock=t;Arrays.fill(occupants,-1);Arrays.fill(names,"");Arrays.fill(departed,Integer.MAX_VALUE);
    if(h){occupants[0]=0;names[0]=name;setup.races[0]=Math.max(0,Math.min(2,race));}sampleAt=t.now();
  }
  private JSONObject captureCoreData139() {
    try {localCoreData139=CoreDataDiagnostics139.read(engine.coreData139());}
    catch(Exception unavailable) {localCoreData139=null;}
    return localCoreData139;
  }
  private IOException coreMismatch139(JSONObject remote) {
    return new IOException(CoreDataDiagnostics139.mismatch(localCoreData139,remote));
  }
  private static String stateMismatch139(boolean restored) {
    return "Core game files match, but the "+(restored?"restored":"starting")+" game state differs. Open Diagnostics on both devices.";
  }
  private byte[] utf(String s)throws Exception{return s.getBytes("UTF-8");}
  private String str(byte[] b)throws Exception{return new String(b,"UTF-8");}
  private void send(int peer,int type,int number,long hash,byte[] b)throws Exception{byte[] packet=RoomProtocol.pack(type,epoch,number,hash,b);tx+=packet.length;link.send(peer,packet);}
  private void send(int peer,int type,int number,long hash)throws Exception{send(peer,type,number,hash,RoomProtocol.EMPTY);}
  private void broadcast(int type,int number,long hash,byte[] b)throws Exception{for(Peer p:peers.values())if(p.hello)send(p.id,type,number,hash,b);}
  private void broadcast(int type,int number,long hash)throws Exception{broadcast(type,number,hash,RoomProtocol.EMPTY);}
  int slotOf(int id){for(int i=0;i<8;i++)if(occupants[i]==id)return i;return -1;}
  int humans(){int n=0;for(int c:setup.controllers)if(c==1)n++;return n;}
  int joined(){int n=0;for(int id:occupants)if(id>=0)n++;return n;}
  private void log(String text){chat.add(text);while(chat.size()>80)chat.remove(0);}
  void hostSettings(MatchSetup value,byte[] saved)throws Exception{
    if(!host||playing||briefing140)throw new IOException("Cannot change a running game");
    MatchSetup checked=MatchSetup.read(value.json(),true);RoomSnapshot savedSnapshot=saved==null?null:RoomSnapshot.decode(saved);
    if(checked.useMapSettings&&checked.eudTiming99==0&&savedSnapshot==null)throw new IOException("Choose an EUD timing setting for the new game.");
    matchOptionsEditing135=matchOptionsPending135=false;
    setup=checked;resume=savedSnapshot;resuming=resume!=null;
    Arrays.fill(occupants,-1);Arrays.fill(names,"");localSlot=resume==null?0:resume.hostSlot;
    if(setup.controllers[localSlot]!=1){localSlot=0;while(localSlot<8&&setup.controllers[localSlot]!=1)localSlot++;}
    occupants[localSlot]=0;names[localSlot]=name;
  }
  void hostMap(byte[] data,String title,boolean bw)throws Exception{
    if(!host||data==null||data.length<8||data.length>NearbyProtocol.MAX_MAP)throw new IOException("Invalid multiplayer map");
    map=data;mapBlob=new Blob(data);mapName=NearbyProtocol.name(title);expansion=bw;reconfigure();
  }
  void connected(int id,String peer){
    if(closed)return;
    if(peers.containsKey(id)||host&&peers.size()>=RoomProtocol.MAX_GUESTS204||!host&&id!=0){link.drop(id);return;}
    Peer p=new Peer(id,clock.now());p.name=NearbyProtocol.name(peer);peers.put(id,p);connected=true;
    try{JSONObject j=new JSONObject();j.put("build",RoomProtocol.BUILD);j.put("name",name);j.put("observerCapability204",true);if(!host&&wantObserver204)j.put("observe204",true);JSONObject core=captureCoreData139();if(core!=null)j.put("coreData139",core);send(id,RoomProtocol.HELLO,0,0,utf(j.toString()));}catch(Exception e){fail(e.getMessage());}
  }
  private void resetRound(){
    if(briefing140){briefing140=briefingReady140=false;engine.briefingCancelled140();}
    briefingRound140=0;
    ready=playing=prepared=false;countdown=0;remaining=turn=0;barrier=-1;savePending=null;finished=false;localPaused=remotePaused=false;
    remotePauseSequence=-1;pauseSequence=0;inputs.clear();hashes.clear();hashHistory198.clear();desync198="";Arrays.fill(departed,Integer.MAX_VALUE);Arrays.fill(departureReason105,1);dropRecords105.clear();dropWindowAt105=-1;mapReceiver=stateReceiver=null;
    for(Peer p:peers.values()){p.reset();p.paused=p.finished=false;}resetTiming();
  }
  int hostSlot()throws IOException {
    int slot=slotOf(0);if(slot<0||setup.controllers[slot]!=1)throw new IOException("Missing shared host identity");
    return slot;
  }
  private void prepare()throws Exception{
    engine.sessionIdentity(PlayerNames96.encode(names),hostSlot());
    long[] info=engine.prepare(map,setup.copy(),localSlot,expansion);if(info==null||info.length!=2)throw new IOException("Could not initialize multiplayer");
    assetHash=info[0];initialHash=info[1];captureCoreData139();if(resume!=null){engine.restore(resume.state);initialHash=engine.hash();}prepared=true;
  }
  private void reconfigure()throws Exception{
    if(!host||map==null||playing)return;if(++epoch<=0)throw new IOException("Lobby revision limit reached");
    resetRound();
    // The options editor may change several settings in one visit. Invalidate
    // readiness immediately, but rebuild the map once after the editor closes.
    // No CONFIG is sent until our matching initial hash is ready.
    if(matchOptionsEditing135){matchOptionsPending135=true;status="Preparing game…";return;}
    matchOptionsPending135=false;finishReconfigure135();
  }
  private void finishReconfigure135()throws Exception{
    resuming=resume!=null;localSlot=slotOf(0);prepare();stateBlob=resume==null?null:new Blob(resume.encode());
    for(Peer p:peers.values())if(p.hello)config(p);updateReady();
  }
  void beginMatchOptions135(){
    if(host&&!closed&&!playing&&!briefing140&&!resuming&&countdown==0&&!setup.useMapSettings)
      matchOptionsEditing135=true;
  }
  void endMatchOptions135(){matchOptionsEditing135=false;}
  /** Called on the engine worker after presenting the editor's final frame. */
  void preparePending135(){
    if(!matchOptionsPending135||matchOptionsEditing135||!host||closed||playing||countdown>0)return;
    matchOptionsPending135=false;
    try{if(map!=null)finishReconfigure135();}catch(Exception e){fail(e.getMessage());}
  }
  int turnFrames198(){return turnFrames198;}
  void latency198(int frames)throws Exception{
    if(frames!=4&&frames!=8&&frames!=12)throw new IOException("Invalid turn length");
    if(!host||playing||briefing140||countdown!=0)return;
    if(turnFrames198!=frames){turnFrames198=frames;reconfigure();}
  }
  private void config(Peer p)throws Exception{
    JSONObject j=new JSONObject();j.put("setup",setup.json());j.put("slot",slotOf(p.id));j.put("turnFrames198",turnFrames198);j.put("ids",new JSONArray(occupants));j.put("names",new JSONArray(names));
    if(allowObservers204){
      j.put("allowObservers204",true);
      j.put("observers204",observerList204());
      if(p.observer204)j.put("observerId204",p.id);
    }
    j.put("map",mapBlob.json());j.put("name",mapName);j.put("bw",expansion);if(localCoreData139!=null)j.put("coreData139",localCoreData139);if(stateBlob!=null)j.put("state",stateBlob.json());
    send(p.id,RoomProtocol.CONFIG,0,0,utf(j.toString()));
  }
  private JSONArray observerList204()throws Exception{
    JSONArray viewers=new JSONArray();
    for(Map.Entry<Integer,String> v:observers204.entrySet())
      viewers.put(new JSONObject().put("id",v.getKey()).put("name",v.getValue()));
    return viewers;
  }
  private void readObservers204(JSONArray viewers)throws Exception{
    observers204.clear();
    if(viewers==null)return;
    if(viewers.length()>RoomProtocol.MAX_OBSERVERS204||viewers.length()>0&&!allowObservers204)throw new IOException("Invalid observer roster");
    for(int i=0;i<viewers.length();++i){
      JSONObject row=viewers.getJSONObject(i);int id=row.getInt("id");
      if(id<=0||slotOf(id)>=0||observers204.containsKey(id))throw new IOException("Invalid observer identity");
      observers204.put(id,NearbyProtocol.name(row.getString("name")));
    }
  }
  private void publishObservers204()throws Exception{
    byte[] message=utf(observerList204().toString());
    for(Peer p:peers.values())if(p.hello&&p.supportsObservers204)
      send(p.id,RoomProtocol.OBSERVERS204,0,allowObservers204?1:0,message);
  }
  private void dismissObserver204(Peer p,String reason)throws Exception{
    send(p.id,RoomProtocol.ERROR,0,0,utf(reason));disconnected105(p.id,1);
  }
  private void updateReady(){
    if(!host)return;ready=prepared;int players=0;
    for(int i=0;i<setup.starts;i++){if(setup.controllers[i]!=0)players++;if(setup.controllers[i]==1&&occupants[i]<0)ready=false;}
    for(Peer p:peers.values())if(p.hello&&!p.observer204&&!p.ready)ready=false;
    ready&=players>=2&&setup.hasOpponents();
    status=!setup.hasOpponents()?"Choose at least two opposing sides":ready?"All players ready":joined()<humans()?"Waiting for players: "+joined()+" / "+humans():"Preparing game…";
  }
  void setSlot(int slot,int controller)throws Exception{
    if(!host||playing||briefing140||resuming||countdown>0||slot<0||slot>=setup.starts||controller<0||controller>2||occupants[slot]>=0||!setup.controllerAllowed(slot,controller))return;
    setup.controllers[slot]=controller;reconfigure();
  }
  void move(int from,int to)throws Exception{
    if(!host||playing||briefing140||countdown>0||from<0||to<0||from>=setup.starts||to>=setup.starts||from==to)return;
    if(setup.useMapSettings){
      if(!setup.humanSlot(from)||!setup.humanSlot(to))return;
      if(resuming&&(setup.controllers[from]!=1||setup.controllers[to]!=1))return;
      int c=setup.controllers[from];setup.controllers[from]=setup.controllers[to];setup.controllers[to]=c;
    }
    else if(resuming){if(setup.controllers[from]!=1||setup.controllers[to]!=1)return;}
    else{int c=setup.controllers[from];setup.controllers[from]=setup.controllers[to];setup.controllers[to]=c;int r=setup.races[from];setup.races[from]=setup.races[to];setup.races[to]=r;int team=setup.teams[from];setup.teams[from]=setup.teams[to];setup.teams[to]=team;int color=setup.colors[from];setup.colors[from]=setup.colors[to];setup.colors[to]=color;}
    int id=occupants[from];occupants[from]=occupants[to];occupants[to]=id;String n=names[from];names[from]=names[to];names[to]=n;reconfigure();
  }
  void changeRace(int slot)throws Exception{
    if(playing||briefing140||resuming||countdown>0||slot<0||slot>=setup.starts||setup.controllers[slot]==0||!setup.raceSelectable(slot))return;
    if(host){setup.races[slot]=(setup.races[slot]+1)%3;reconfigure();}
    else if(slot==localSlot)send(0,RoomProtocol.RACE,slot,(setup.races[slot]+1)%3);
  }
  void changeColor(int slot,int color)throws Exception{
    if(closed||playing||briefing140||resuming||countdown>0||!setup.colorAvailable(slot,color)||setup.colors[slot]==color)return;
    if(host){if(setup.setColor(slot,color))reconfigure();}
    else if(slot==localSlot)send(0,RoomProtocol.COLOR,slot,color);
  }
  void changeEudTiming(int profile)throws Exception{
    if(!host||closed||playing||briefing140||resuming||countdown>0||!setup.useMapSettings)return;
    if(profile<1||profile>2)throw new IOException("Invalid EUD timing setting.");
    if(setup.eudTiming99==profile)return;
    setup.eudTiming99=profile;reconfigure();
  }
  void changeEudOptions109(int options)throws Exception{
    if(!host||closed||playing||briefing140||resuming||countdown>0||!setup.useMapSettings)return;
    if(options<0||options>3)throw new IOException("Invalid EUD options.");
    if(setup.eudOptions109==options)return;
    setup.eudOptions109=options;reconfigure();
  }
  void changeMatchOptions113(int options,boolean heroes)throws Exception{
    if(!host||closed||playing||briefing140||resuming||countdown>0)return;
    if(!MatchSetup.validMatchOptions113(options)||setup.useMapSettings&&heroes)throw new IOException("Invalid match options.");
    if(setup.matchOptions113==options&&setup.heroMode==heroes)return;
    setup.matchOptions113=options;setup.heroMode=heroes;reconfigure();
  }
  void changeDifficulty112(int difficulty)throws Exception{
    if(!host||closed||playing||briefing140||resuming||countdown>0||setup.useMapSettings)return;
    if(!MatchSetup.validDifficulty112(difficulty))throw new IOException("Invalid CPU difficulty.");
    if(setup.difficulty==difficulty)return;
    setup.difficulty=difficulty;reconfigure();
  }
  void settingsChanged()throws Exception{if(host&&!playing&&!briefing140&&!resuming&&countdown==0){
    MatchSetup checked=MatchSetup.read(setup.json(),true);
    if(checked.useMapSettings&&checked.eudTiming99==0)throw new IOException("Choose an EUD timing setting for the new game.");
    setup=checked;reconfigure();
  }}
  void reload(byte[] chk,String title,boolean bw,MatchSetup value,byte[] saved)throws Exception{
    if(!host||closed)throw new IOException("Only the host can load a match");
    MatchSetup checked=MatchSetup.read(value.json(),true);RoomSnapshot.decode(saved);
    int capacity=0;for(int c:checked.controllers)if(c==1)capacity++;int devices=1;for(Peer p:peers.values())if(p.hello&&!p.observer204)devices++;
    if(capacity<devices)throw new IOException("The saved game has fewer player slots than connected devices");
    if(chk==null||chk.length<8||chk.length>NearbyProtocol.MAX_MAP)throw new IOException("Invalid multiplayer map");
    int[] old=occupants.clone();playing=false;hostSettings(checked,saved);
    // Keep connected devices in their old human positions where possible, then fill remaining saved positions.
    for(Peer p:peers.values())if(p.hello&&!p.observer204){int slot=-1;for(int i=0;i<8;i++)if(old[i]==p.id&&setup.controllers[i]==1&&occupants[i]<0)slot=i;
      if(slot<0)for(int i=0;i<8;i++)if(setup.controllers[i]==1&&occupants[i]<0){slot=i;break;}
      if(slot<0)throw new IOException("The saved game has fewer player slots than connected devices");occupants[slot]=p.id;names[slot]=p.name;
    }
    engine.reloading();hostMap(chk,title,bw);
  }
  private static final class Whisper198 {
    final int from,to,sequence;final long expires;
    Whisper198(int from,int to,int seq,long now){this.from=from;this.to=to;sequence=seq;expires=now+15000;}
  }
  private final Map<Long,Whisper198> relayed198=new HashMap<>();
  private final Map<Integer,Whisper198> outgoing198=new HashMap<>();
  private final Map<Integer,Integer> receivedWhispers198=new HashMap<>();
  private int lastSender198=-1,nextWhisper198;
  private static long whisperKey198(int id,int n){return ((long)id<<32)|(n&0xffffffffL);}
  private void privateLine198(String text){log(text);engine.privateLine198(text);}
  private String display198(int id){int s=slotOf(id);return s<0?"Player":names[s];}
  private boolean online198(int id){
    int s=slotOf(id);return id>=0&&s>=0&&departed[s]==Integer.MAX_VALUE&&(!host||id==0||peers.containsKey(id));
  }
  static boolean privateCommand198(String text){
    String cmd=text.split(" ",2)[0];return cmd.equalsIgnoreCase("/w")||cmd.equalsIgnoreCase("/whisper")||cmd.equalsIgnoreCase("/r")||cmd.equalsIgnoreCase("/reply");
  }
  void whisper198(String command){
    if(closed||localObserver204)return;
    try{
      int sep=command.indexOf(' ');String cmd=sep<0?command:command.substring(0,sep);
      String text=sep<0?"":command.substring(sep+1).trim();int target=lastSender198;
      if(cmd.equalsIgnoreCase("/w")||cmd.equalsIgnoreCase("/whisper")){
        target=-1;
        if(text.matches("[1-8] .+")){target=occupants[text.charAt(0)-'1'];text=text.substring(2).trim();}
        else{
          int longest=-1;
          for(int s=0;s<8;s++)if(occupants[s]>=0){
            String prefix=names[s]+" ";
            if(text.regionMatches(true,0,prefix,0,prefix.length())&&prefix.length()>=longest){
              target=prefix.length()==longest?-1:occupants[s];longest=prefix.length();
            }
          }
          if(longest>=0)text=text.substring(longest).trim();
        }
      }
      int own=occupants[localSlot];
      if(!online198(target)||target==own){privateLine198("Whisper failed: player unavailable. Use /w <slot or name> <message>.");return;}
      if(text.isEmpty()||outgoing198.size()>=16||nextWhisper198==Integer.MAX_VALUE){privateLine198("Whisper failed: empty message or too many pending messages.");return;}
      int sequence=++nextWhisper198;outgoing198.put(sequence,new Whisper198(own,target,sequence,clock.now()));
      String destination=display198(target);
      if(playing){
        log("Whisper to "+destination+": "+text);
        engine.gameChat203(localSlot,"[Whisper to "+destination+"] ",display198(own),text);
      }else privateLine198("Whisper to "+destination+": "+text);
      if(host)relay198(own,target,sequence,text);else send(0,RoomProtocol.WHISPER,sequence,target,utf(text));
    }catch(Exception e){privateLine198("Whisper failed: connection unavailable.");}
  }
  private void relay198(int from,int to,int seq,String text)throws Exception{
    if(!online198(to)||from==to||relayed198.size()>=64){result198(from,seq,false);return;}
    if(to==0){incoming198(from,seq,text);result198(from,seq,true);return;}
    relayed198.put(whisperKey198(from,seq),new Whisper198(from,to,seq,clock.now()));
    send(to,RoomProtocol.WHISPER_DELIVER,seq,from,utf(text));
  }
  private void incoming198(int from,int seq,String text){
    if(seq<=receivedWhispers198.getOrDefault(from,0))return;
    // Roster ids are unique for the connection and can change when a peer rejoins.
    receivedWhispers198.keySet().removeIf(id->!online198(id));
    receivedWhispers198.put(from,seq);lastSender198=from;
    String sender=display198(from),line="Whisper from "+sender+": "+text;
    if(playing){log(line);engine.gameChat203(slotOf(from),"[Whisper] ",sender,text);}else privateLine198(line);
  }
  private void result198(int sender,int seq,boolean delivered)throws Exception{
    if(localObserver204)return;
    if(sender!=occupants[localSlot]){
      if(host&&online198(sender))send(sender,RoomProtocol.WHISPER_RESULT,seq,delivered?1:0);return;
    }
    Whisper198 w=outgoing198.remove(seq);
    if(w!=null)privateLine198(delivered?"Whisper delivered to "+display198(w.to)+".":"Whisper failed: player unavailable.");
  }
  private void expireWhispers198(int gone)throws Exception{
    for(Whisper198 w:new ArrayList<>(relayed198.values()))if(w.expires<=clock.now()||w.from==gone||w.to==gone){
      relayed198.remove(whisperKey198(w.from,w.sequence));if(w.from!=gone)result198(w.from,w.sequence,false);
    }
    for(Whisper198 w:new ArrayList<>(outgoing198.values()))if(w.expires<=clock.now()||w.to==gone)result198(w.from,w.sequence,false);
    if(gone>=0){receivedWhispers198.remove(gone);if(lastSender198==gone)lastSender198=-1;}
  }
  private void handleWhisper198(Peer peer,RoomProtocol.Message m)throws Exception{
    if(m.number<=0||m.hash<0||m.hash>Integer.MAX_VALUE||m.data.length>720)throw new IOException("Invalid whisper");
    int other=(int)m.hash;
    if(m.type==RoomProtocol.WHISPER){
      if(!host)throw new IOException("Invalid whisper route");
      if(m.number<=peer.lastWhisper198)return;
      peer.lastWhisper198=m.number;String text=RoomProtocol.chat(str(m.data));if(text.isEmpty())return;
      relay198(peer.id,other,m.number,text);
    }else if(m.type==RoomProtocol.WHISPER_DELIVER){
      if(host||!online198(other)||other==occupants[localSlot])return;
      incoming198(other,m.number,RoomProtocol.chat(str(m.data)));send(0,RoomProtocol.WHISPER_ACK,m.number,other);
    }else if(m.type==RoomProtocol.WHISPER_ACK){
      if(!host||m.data.length!=0)throw new IOException("Invalid whisper receipt");
      long key=whisperKey198(other,m.number);Whisper198 w=relayed198.get(key);
      if(w!=null&&w.to==peer.id){relayed198.remove(key);result198(other,m.number,true);}
    }else{
      if(host||other>1||m.data.length!=0)throw new IOException("Invalid delivery result");
      result198(occupants[localSlot],m.number,other==1);
    }
  }
  private void relayChat203(int slot,String sender,String text)throws Exception{
    String line=sender+": "+text;log(line);
    if(playing && !engine.nativeChat203())engine.gameChat203(slot,"",sender,text);
    broadcast(RoomProtocol.CHAT,playing?slot+1:0,0,utf(line));
  }
  private void receiveChat203(int marker,String line){
    log(line);
    if(!playing||engine.nativeChat203())return;
    int slot=marker-1;
    if(marker==0){
      // Older hosts send only the displayed text. Color only unambiguous roster matches.
      for(int i=0;i<names.length;i++)if(occupants[i]>=0&&names[i]!=null&&line.startsWith(names[i]+": ")){
        if(slot>=0){slot=-1;break;}slot=i;
      }
    }
    if(slot>=0&&slot<names.length&&occupants[slot]>=0&&names[slot]!=null&&line.startsWith(names[slot]+": "))
      engine.gameChat203(slot,"",names[slot],line.substring(names[slot].length()+2));
    else engine.gameChat203(-1,"","",line);
  }
  void say(String text){text=RoomProtocol.chat(text);if(text.isEmpty()||closed||playing&&localObserver204)return;if(privateCommand198(text)){whisper198(text);return;}try{
    // Only the sender queues map-visible chat. Relayed CHAT remains a UI log.
    if(playing&&setup.useMapSettings)engine.chat(text);
    if(host)relayChat203(localSlot,name,text);
    else send(0,RoomProtocol.CHAT,0,0,utf(text));
  }catch(Exception e){fail(e.getMessage());}}
  private void fill(Peer p,boolean state)throws Exception{
    Blob b=state?stateBlob:mapBlob;if(b==null)throw new IOException("Missing game transfer");
    int offset=state?p.stateOffset:p.mapOffset,sent=state?p.stateSent:p.mapSent,limit=Math.min(b.wire.length,offset+NearbyProtocol.MAP_WINDOW*RoomProtocol.MAX);
    while(sent<limit){int end=Math.min(limit,sent+RoomProtocol.MAX);send(p.id,state?RoomProtocol.STATE_CHUNK:RoomProtocol.MAP_CHUNK,sent,0,Arrays.copyOfRange(b.wire,sent,end));sent=end;}
    if(state)p.stateSent=sent;else p.mapSent=sent;
  }
  private void ack(Peer p,boolean state,int offset)throws Exception{
    Blob b=state?stateBlob:mapBlob;int sent=state?p.stateSent:p.mapSent,old=state?p.stateOffset:p.mapOffset;boolean begun=state?p.stateAck:p.mapAck;
    if(b==null||offset<0||offset>sent||offset!=b.wire.length&&offset%RoomProtocol.MAX!=0||!begun&&offset!=0)throw new IOException("Invalid game acknowledgement");
    if(begun&&offset<=old)return;
    if(state){p.stateAck=true;p.stateOffset=offset;}else{p.mapAck=true;p.mapOffset=offset;}fill(p,state);
  }
  private void mapReady()throws Exception{
    prepare();if(cache!=null)try{cache.write(mapReceiver.digest,map);}catch(Exception ignored){}
    ByteArrayOutputStream b=new ByteArrayOutputStream();DataOutputStream out=new DataOutputStream(b);out.writeLong(assetHash);out.writeLong(initialHash);
    send(0,RoomProtocol.MAP_READY,0,0,b.toByteArray());mapReceiver=null;
    if(stateReceiver!=null){send(0,RoomProtocol.STATE_ACK,0,0);status="Receiving saved game…";}
    else{ready=true;send(0,RoomProtocol.READY,0,initialHash);status="Ready — waiting for host";}
  }
  private void rejectJoin198(Peer peer,String why)throws Exception{
    // Keep the ordered transport alive until the guest sees the reason or the bounded grace period ends.
    peer.hello=false;peer.rejectionDeadline198=clock.now()+4000;
    send(peer.id,RoomProtocol.ADMISSION_REJECT,0,0,utf(CoreDataDiagnostics139.errorText(why)));
  }
  void receive(int id,byte[] packet){
    if(closed)return;Peer peer=peers.get(id);if(peer==null)return;
    try{
      if(host&&peer.rejectionDeadline198>=0){
        if(packet!=null&&packet.length==RoomProtocol.HEADER&&(packet[5]&255)==RoomProtocol.ADMISSION_ACK){
          try{RoomProtocol.Message ack=RoomProtocol.read(packet);if(ack.number==0&&ack.hash==0)disconnected(id);}
          catch(IOException ignored){/* An invalid receipt never promotes this pending connection. */}
        }
        return;
      }
      // Only optional guest requests consume this budget; game turns, receipts and bulk transfers remain ordered.
      if(host&&packet!=null&&packet.length>=RoomProtocol.HEADER&&!peer.acceptControl198(packet[5]&255,clock.now()))return;
      RoomProtocol.Message m=RoomProtocol.read(packet);peer.seen=clock.now();rx+=packet.length;
      if(m.type==RoomProtocol.ADMISSION_REJECT){
        if(host||playing||ready||m.data.length==0||m.data.length>4096)throw new IOException("Invalid admission response");
        String reason=CoreDataDiagnostics139.errorText(str(m.data));dataCheck139=reason;
        try{send(id,RoomProtocol.ADMISSION_ACK,0,0);}finally{stop(reason,false);}return;
      }
      if(m.type==RoomProtocol.HELLO){
        if(peer.hello)throw new IOException("Repeated connection handshake");JSONObject j=new JSONObject(str(m.data));
        if(j.getInt("build")!=RoomProtocol.BUILD)throw new IOException("Install the same StarDroid version on all devices");
        peer.supportsObservers204=j.optBoolean("observerCapability204",false);
        peer.name=NearbyProtocol.name(j.getString("name"));peer.coreData139=CoreDataDiagnostics139.read(j.optJSONObject("coreData139"));peer.hello=true;hello=true;
          if(host){
          if(playing||briefing140||countdown!=0){rejectJoin198(peer,"The game has already started");return;}
          if(j.optBoolean("observe204",false)){
            if(!observerPlace204()||!peer.supportsObservers204){rejectJoin198(peer,"No open observer place");return;}
            peer.observer204=true;observers204.put(id,peer.name);
            log(peer.name+" joined as an observer.");if(prepared)config(peer);publishObservers204();return;
          }
          int slot=-1;for(int i=0;i<setup.starts;i++)if(setup.controllers[i]==1&&occupants[i]<0){slot=i;break;}
          if(slot<0){rejectJoin198(peer,"No open player slot");return;}
          occupants[slot]=id;names[slot]=peer.name;log(peer.name+" joined.");reconfigure();
        }else peerName=peer.name;return;
      }
      if(!peer.hello)throw new IOException("Missing connection handshake");
      if(host&&peer.observer204&&!observerPacket204(m.type)){
        send(id,RoomProtocol.ERROR,0,0,utf("Observer connections are read-only"));disconnected(id);return;
      }
      if(m.type>=RoomProtocol.WHISPER&&m.type<=RoomProtocol.WHISPER_RESULT){if(!localObserver204)handleWhisper198(peer,m);return;}
      if(m.type==RoomProtocol.CONFIG){
        if(host||m.epoch<=epoch)return;JSONObject j=new JSONObject(str(m.data));epoch=m.epoch;resetRound();resume=null;
        setup=MatchSetup.read(j.getJSONObject("setup"),true);localSlot=j.getInt("slot");
        turnFrames198=j.optInt("turnFrames198",4);if(turnFrames198!=4&&turnFrames198!=8&&turnFrames198!=12)throw new IOException("Invalid turn length");
        if(j.has("coreData139"))peer.coreData139=CoreDataDiagnostics139.read(j.optJSONObject("coreData139"));
        localObserver204=localSlot==-1&&j.has("observerId204");
        if(localObserver204!=wantObserver204){
          throw new IOException(wantObserver204?"This host does not support observer participation":"Unexpected room role");
        }
        allowObservers204=j.optBoolean("allowObservers204",false);
        JSONArray ids=j.getJSONArray("ids"),ns=j.getJSONArray("names");
        if((!localObserver204&&(localSlot<0||localSlot>=setup.starts||setup.controllers[localSlot]!=1))||ids.length()!=8||ns.length()!=8)throw new IOException("Invalid player roster");
        HashSet<Integer> used=new HashSet<Integer>();boolean hasHost=false;
        for(int i=0;i<8;i++){occupants[i]=ids.getInt(i);String rosterName=ns.getString(i);names[i]=rosterName.isEmpty()?"":NearbyProtocol.name(rosterName);if(occupants[i]<-1||occupants[i]>=0&&(setup.controllers[i]!=1||!used.add(occupants[i])))throw new IOException("Invalid player assignment");hasHost|=occupants[i]==0;}
        readObservers204(j.optJSONArray("observers204"));
        if(!hasHost||(localObserver204?!observers204.containsKey(j.getInt("observerId204")):occupants[localSlot]<1))
          throw new IOException("Invalid local player assignment");
        mapName=NearbyProtocol.name(j.getString("name"));expansion=j.getBoolean("bw");mapReceiver=new Receiver(j.getJSONObject("map"),NearbyProtocol.MAX_MAP);
        stateReceiver=j.has("state")?new Receiver(j.getJSONObject("state"),RoomSnapshot.LIMIT):null;resuming=stateReceiver!=null;
        if(setup.useMapSettings&&setup.eudTiming99==0&&!resuming)throw new IOException("Choose an EUD timing setting for the new game.");
        map=null;engine.reloading();
        if(cache!=null)try{byte[] cached=cache.read(mapReceiver.digest,mapReceiver.size);if(cached!=null&&cached.length==mapReceiver.size&&NearbyProtocol.digest(cached).equals(mapReceiver.digest))map=cached;}catch(Exception ignored){}
        if(map!=null)mapReady();else{status="Receiving map…";send(0,RoomProtocol.MAP_ACK,0,0);}return;
      }
      // Chat and keepalive are session messages. Every simulation/transfer message is revision-scoped.
      if(m.type!=RoomProtocol.CHAT&&m.type!=RoomProtocol.PING&&m.type!=RoomProtocol.PONG&&m.type!=RoomProtocol.ERROR&&m.type!=RoomProtocol.LEAVE&&m.epoch!=epoch)return;
      switch(m.type){
        case RoomProtocol.OBSERVERS204:
          if(host||m.number!=0||(m.hash!=0&&m.hash!=1))throw new IOException("Invalid observer update");
          allowObservers204=m.hash==1;readObservers204(new JSONArray(str(m.data)));break;
        case RoomProtocol.MAP_ACK:if(!host||playing)throw new IOException("Unexpected map acknowledgement");ack(peer,false,m.number);break;
        case RoomProtocol.STATE_ACK:if(!host||playing||!peer.mapVerified)throw new IOException("Unexpected save acknowledgement");ack(peer,true,m.number);break;
        case RoomProtocol.MAP_CHUNK:case RoomProtocol.STATE_CHUNK:{
          if(host||playing)throw new IOException("Unexpected game transfer");boolean state=m.type==RoomProtocol.STATE_CHUNK;Receiver r=state?stateReceiver:mapReceiver;if(r==null)throw new IOException("Unrequested game transfer");
          boolean done=r.put(m.number,m.data);status=(state?"Receiving saved game: ":"Receiving map: ")+(r.offset*100L/r.wire.length)+"%";
          if(done||r.offset-r.ack>=NearbyProtocol.MAP_ACK_CHUNKS*RoomProtocol.MAX){r.ack=r.offset;send(0,state?RoomProtocol.STATE_ACK:RoomProtocol.MAP_ACK,r.offset,0);}
          if(done){if(state){resume=RoomSnapshot.decode(r.decode(RoomSnapshot.LIMIT));engine.restore(resume.state);initialHash=engine.hash();stateReceiver=null;ready=true;send(0,RoomProtocol.READY,0,initialHash);status="Saved game ready — waiting for host";}
            else{map=r.decode(NearbyProtocol.MAX_MAP);mapReady();}}break;
        }
        case RoomProtocol.MAP_READY:{
          if(!host||!prepared||m.data.length!=16)throw new IOException("Unexpected map readiness");DataInputStream in=new DataInputStream(new ByteArrayInputStream(m.data));
          long peerAssets=in.readLong(),peerInitial=in.readLong();
          if(peerAssets!=assetHash)throw coreMismatch139(peer.coreData139);
          if(resume==null&&peerInitial!=initialHash)throw new IOException(stateMismatch139(false));
          peer.mapVerified=true;break;
        }
        case RoomProtocol.READY:
          if(!host||!prepared||!peer.mapVerified||stateBlob!=null&&peer.stateOffset!=stateBlob.wire.length||m.data.length!=0)throw new IOException("Unexpected prepared game readiness");
          if(m.hash!=initialHash)throw new IOException(stateMismatch139(resume!=null));
          peer.ready=true;updateReady();break;
        case RoomProtocol.RACE:
          if(!host||playing||briefing140||resuming||countdown>0||m.number!=slotOf(id)||m.hash<0||m.hash>2||!setup.raceSelectable(m.number))throw new IOException("Invalid race change");setup.races[m.number]=(int)m.hash;reconfigure();break;
        case RoomProtocol.COLOR:
          if(!host||setup.useMapSettings||m.number!=slotOf(id)||m.hash<0||m.hash>=MatchSetup.COLOR_COUNT||m.data.length!=0)throw new IOException("Invalid color change");
          // An owner may send just before the host begins the countdown.
          // Lock that late request without disconnecting an otherwise valid room.
          if(playing||briefing140||resuming||countdown>0||setup.colors[m.number]==(int)m.hash)break;
          // A simultaneous choice may have become occupied before this request
          // reaches the host. Ignore that stale choice; never change its owner.
          if(setup.setColor(m.number,(int)m.hash))reconfigure();break;
        case RoomProtocol.BRIEFING:
          if(host||!ready||playing||resuming||!setup.useMapSettings||m.hash!=initialHash||m.data.length!=0||m.number<1)throw new IOException("Unexpected mission briefing");
          if(m.number<=briefingRound140)break;
          if(briefing140)throw new IOException("Repeated mission briefing");
          briefingRound140=m.number;enterBriefing140();break;
        case RoomProtocol.BRIEFING_READY:
          if(!host||resuming||!setup.useMapSettings||m.hash!=initialHash||m.data.length!=0||m.number<1||m.number>briefingRound140)throw new IOException("Unexpected briefing readiness");
          if(playing||m.number!=briefingRound140||!briefing140)break;
          peer.briefingReady140=true;updateBriefingReady140();break;
        case RoomProtocol.BRIEFING_CANCEL:
          if(resuming||!setup.useMapSettings||m.hash!=initialHash||m.data.length!=0||m.number<1||m.number>briefingRound140)throw new IOException("Unexpected briefing cancellation");
          // A click sent just before START may arrive after the host began.
          if(playing||m.number!=briefingRound140||!briefing140)break;
          if(host)broadcast(RoomProtocol.BRIEFING_CANCEL,briefingRound140,initialHash);
          endBriefing140();break;
        case RoomProtocol.COUNTDOWN:
          if(setup.useMapSettings&&!resuming&&(!briefing140||!briefingReady140))throw new IOException("Mission briefing is not ready");
          if(host||!ready||playing||m.number<0||m.number>5||m.hash!=initialHash)throw new IOException("Unexpected countdown");countdown=m.number;engine.countdown(countdown);status=countdown>0?"Starting in "+countdown+"…":"Ready — waiting for host";break;
        case RoomProtocol.START:
          if(setup.useMapSettings&&!resuming&&(!briefing140||!briefingReady140))throw new IOException("Mission briefing is not ready");
          if(host||!ready||playing||m.hash!=initialHash)throw new IOException("Unexpected start");begin();break;
        case RoomProtocol.INPUT:{
          if(!playing)break;int slot=m.number&7,n=m.number>>>3;
          if(host&&slot!=slotOf(id)||setup.controllers[slot]!=1||n<1)throw new IOException("Invalid player input");
          rejectProviderInput105(m.data);store(n,slot,m.hash,m.data);if(host){peer.highest=Math.max(peer.highest,n);for(Peer other:peers.values())if(other.hello&&other.id!=id)send(other.id,RoomProtocol.INPUT,m.number,m.hash,m.data);}break;
        }
        case RoomProtocol.PAUSE:
          if(m.hash<0||m.hash>1||m.number<0)throw new IOException("Invalid pause state");
          if(host){peer.paused=m.hash==1&&!peer.finished;publishPause();}
          else if(m.number>remotePauseSequence){remotePauseSequence=m.number;remotePaused=m.hash==1;resetTiming();}break;
        case RoomProtocol.PING:send(id,RoomProtocol.PONG,m.number,m.hash);break;
        case RoomProtocol.PONG:
          if(peer.pingAt>=0 && peer.pingAt==m.hash){
            peer.lastPong=clock.now();
            long sample=Math.max(0,peer.lastPong-peer.pingAt);
            peer.roundTripMs=peer.roundTripMs<0?sample:.75*peer.roundTripMs+.25*sample;
            peer.pingAt=-1;
          }
          break;
        case RoomProtocol.CHAT:{
          String text=host?RoomProtocol.chat(str(m.data)):RoomProtocol.chatLine(str(m.data));if(text.isEmpty())break;
          if(host){
            if(!playing||!peer.observer204)relayChat203(slotOf(id),peer.name,text);
          }else receiveChat203(m.number,text);break;
        }
        case RoomProtocol.DEPART:
          if(host||!playing||m.hash<0||m.hash>7||m.number<turn||m.number>turn+(localObserver204?65:3)||m.data.length!=1||(m.data[0]!=1&&m.data[0]!=6))throw new IOException("Invalid player departure");departed[(int)m.hash]=m.number;departureReason105[(int)m.hash]=m.data[0];log(names[(int)m.hash]+(m.data[0]==6?" dropped.":" left."));break;
        case RoomProtocol.DROP_CLOCK:
          if(host||!playing||m.number<turn||m.number>turn+(localObserver204?66:4)||m.hash<0||m.hash>0xffffffffffL||(m.hash&255)>45||m.data.length!=0)throw new IOException("Invalid drop-window record");dropRecords105.put(m.number,m.hash);break;
        case RoomProtocol.SAVE:
          if(host||!playing||m.number<-1||m.number>turn+(localObserver204?67:5))throw new IOException("Invalid save boundary");barrier=m.number;resetTiming();break;
        case RoomProtocol.FINISH:if(!playing)break;peer.finished=true;peer.paused=false;if(host)publishPause();break;
        case RoomProtocol.LEAVE:disconnected105(id,1);break;
        case RoomProtocol.ERROR:
          String peerError=CoreDataDiagnostics139.errorText(str(m.data));dataCheck139=peer.name+": "+peerError;
          if(host){log(dataCheck139);disconnected(id);break;}stop(peerError,false);break;
        default:throw new IOException("Unknown game message");
      }
    }catch(Exception e){String why=CoreDataDiagnostics139.errorText(e.getMessage());dataCheck139=peer.name+": "+why;if(host&&(peers.size()>1||peer.observer204)){log(dataCheck139);try{send(id,RoomProtocol.ERROR,0,0,utf(why));}catch(Exception ignored){}disconnected(id);}else fail(why);}
  }
  private boolean observerPacket204(int type){
    switch(type){
      case RoomProtocol.MAP_ACK:case RoomProtocol.STATE_ACK:case RoomProtocol.MAP_READY:
      case RoomProtocol.READY:case RoomProtocol.ERROR:case RoomProtocol.LEAVE:
      case RoomProtocol.PING:case RoomProtocol.PONG:return true;
      case RoomProtocol.CHAT:return !playing;
      default:return false;
    }
  }
  private void store(int n,int slot,long hash,byte[] bytes)throws Exception{
    if(n<turn||n>turn+(localObserver204?64:2)||bytes.length>RoomProtocol.MAX)throw new IOException("Unexpected multiplayer turn "+n+" at "+turn+" for slot "+slot);Input[] row=inputs.get(n);if(row==null){row=new Input[8];inputs.put(n,row);}Input old=row[slot];
    if(old!=null&&(old.hash!=hash||!Arrays.equals(old.bytes,bytes)))throw new IOException("Conflicting player input");row[slot]=new Input(hash,bytes);
    if(blocked&&complete(turn)){recoveries++;endWait();accumulator=Math.min(accumulator,frameMs());}
  }
  private boolean complete(int n){Input[] row=inputs.get(n);for(int i=0;i<8;i++)if(setup.controllers[i]==1&&n<departed[i]&&(row==null||row[i]==null))return false;return true;}
  private IOException desync198(int turn,int slot,Long local,long remote){
    long frame=firstFrame198+(long)(turn-1)*turnFrames198;
    String text="Games went out of sync at frame "+frame+", slot "+(slot+1)+" ("+names[slot]+"). Local "+
      (local==null?"missing":Long.toHexString(local))+", remote "+Long.toHexString(remote);
    desync198=text+". Recent frame/hash: "+String.join(", ",hashHistory198);return new IOException(desync198);
  }
  private byte[][] commands(int n,boolean verify)throws Exception{
    Input[] row=inputs.get(n);byte[][] all=new byte[8][];Long expected=n==0?initialHash:hashes.get(n-1);
    for(int i=0;i<8;i++){
      if(setup.controllers[i]!=1)all[i]=RoomProtocol.EMPTY;
      else if(n>=departed[i])all[i]=n==departed[i]?new byte[]{2,0,87,(byte)departureReason105[i]}:RoomProtocol.EMPTY;
      else {if(row==null||row[i]==null)throw new IOException("Missing player input");if(verify&&n>0&&(expected==null||row[i].hash!=expected))throw desync198(n,i,expected,row[i].hash);all[i]=row[i].bytes;}
    }
    Long drop=dropRecords105.get(n);if(drop!=null){int h=hostSlot();byte[] old=all[h],joined=Arrays.copyOf(old,old.length+8);joined[old.length]=6;joined[old.length+1]=0;joined[old.length+2]=(byte)215;long stamp=drop>>>8;for(int b=0;b<4;b++)joined[old.length+3+b]=(byte)(stamp>>>(8*b));joined[old.length+7]=drop.byteValue();all[h]=joined;}
    return all;
  }
  // Provider state arrives through DROP_CLOCK, never untrusted player INPUT.
  private static void rejectProviderInput105(byte[] bytes)throws IOException {
    for(int at=0;at<bytes.length;){if(bytes.length-at<3)return;int n=(bytes[at]&255)|((bytes[at+1]&255)<<8);if(n<1||n>bytes.length-at-2)return;if((bytes[at+2]&255)==215)throw new IOException("Player input contains a provider command");at+=n+2;}
  }
  // Report only the missing turn inputs. A guest sees the roster relayed by the
  // host, so a missing slot identifies the input, not necessarily a broken link.
  private String waitingFor(boolean full){
    Input[] row=inputs.get(turn);
    StringBuilder namesMissing=new StringBuilder();
    int missing=0;
    for(int slot=0;slot<occupants.length;slot++){
      if(slot==localSlot || setup.controllers[slot]!=1 || turn>=departed[slot] ||
          (row!=null && row[slot]!=null))continue;
      ++missing;
      if(!full && missing>1)continue;
      if(namesMissing.length()>0)namesMissing.append(", ");
      String player=names[slot];
      namesMissing.append(player.isEmpty()?"Player":player).append(" (P").append(slot+1).append(')');
    }
    if(missing==0)return "Waiting for players";
    if(!full && missing>1)namesMissing.append(" +").append(missing-1);
    return "Waiting for "+namesMissing;
  }
  private int missingPeers105(){Input[] row=inputs.get(turn);int count=0;for(Peer peer:peers.values()){int slot=slotOf(peer.id);if(slot>=0&&turn<departed[slot]&&(row==null||row[slot]==null))count++;}return count;}
  int dropSeconds105(){if(dropWindowAt105<0)return -1;return Math.max(0,dropWindowSeconds105-(int)Math.min(45,Math.max(0,clock.now()-dropWindowAt105)/1000));}
  boolean canDropWaiting105(){return host&&playing&&!closed&&remaining==0&&blocked&&!localPaused&&!remotePaused&&dropSeconds105()==0&&missingPeers105()>0;}
  private void updateDropWindow105(long now){
    if(!host||!blocked||localPaused||remotePaused||waitingAt<0||now-waitingAt<3000)return;
    if(dropWindowAt105<0){int seconds=engine.dropWaitSeconds();if(seconds<0)return;if(!dropRecords105.isEmpty()){long pending=dropRecords105.lastEntry().getValue();seconds=dropPolicy105(engine.dropClock105(),pending>>>8,(int)(pending&255));}dropWindowSeconds105=Math.min(45,seconds);dropWindowAt105=now;}
    int seconds=dropSeconds105();status=waitingFor(false)+(seconds==0?" — drop available":" — drop in "+seconds+"s");
  }
  private void closeDropWindow105(){
    if(dropWindowAt105<0)return;int left=dropSeconds105();dropWindowAt105=-1;
    if(!host||!playing||closed)return;
    try{int at=turn+2;long record=((engine.dropClock105()&0xffffffffL)<<8)|left;dropRecords105.put(at,record);broadcast(RoomProtocol.DROP_CLOCK,at,record);if(savePending!=null){barrier=saveBoundary();broadcast(RoomProtocol.SAVE,barrier,0);}}
    catch(Exception e){fail(e.getMessage());}
  }
  static int dropPolicy105(long now,long last,int remaining){return (now&0xffffffffL)>((last+120000)&0xffffffffL)?45:Math.max(0,Math.min(45,remaining-2));}
  void dropWaiting105(){
    if(!canDropWaiting105())return;ArrayList<Integer> ids=new ArrayList<Integer>();Input[] row=inputs.get(turn);
    for(Peer peer:peers.values()){int slot=slotOf(peer.id);if(slot>=0&&turn<departed[slot]&&(row==null||row[slot]==null))ids.add(peer.id);}
    closeDropWindow105();for(int id:ids)disconnected105(id,6);
  }
  private void countdown140()throws Exception {
    countdown=5;countdownEnd=clock.now()+5000;engine.countdown(5);
    broadcast(RoomProtocol.COUNTDOWN,5,initialHash);status="Starting in 5…";
  }
  private void enterBriefing140()throws Exception {
    briefing140=true;briefingReady140=false;countdown=0;
    for(Peer peer:peers.values())peer.briefingReady140=false;
    status="Mission briefing — press Start when ready";
    if(localObserver204){briefingReady140=true;status="Waiting for players to finish briefing";}
    else if(!engine.briefing140())finishBriefing140();
  }
  private void updateBriefingReady140()throws Exception {
    if(!host||!briefing140||playing||closed||countdown>0)return;
    int complete=briefingReady140?1:0,players=1;
    for(Peer peer:peers.values())if(peer.hello&&!peer.observer204){players++;if(peer.briefingReady140)complete++;}
    status="Briefing ready: "+complete+" / "+players;
    if(ready&&complete==players&&!localPaused&&!remotePaused)countdown140();
  }
  void finishBriefing140(){
    if(!briefing140||briefingReady140||playing||closed)return;
    try{briefingReady140=true;if(host)updateBriefingReady140();
      else{send(0,RoomProtocol.BRIEFING_READY,briefingRound140,initialHash);status="Ready — waiting for other players";}
    }catch(Exception e){fail(e.getMessage());}
  }
  private void endBriefing140(){
    if(!briefing140)return;
    briefing140=briefingReady140=false;countdown=0;
    for(Peer peer:peers.values())peer.briefingReady140=false;
    engine.briefingCancelled140();
    if(host)updateReady();else status="Ready — waiting for host";
  }
  void cancelBriefing140(){
    if(localObserver204||!briefing140||playing||closed)return;
    try{if(host){broadcast(RoomProtocol.BRIEFING_CANCEL,briefingRound140,initialHash);endBriefing140();}
      else send(0,RoomProtocol.BRIEFING_CANCEL,briefingRound140,initialHash);
    }catch(Exception e){fail(e.getMessage());}
  }
  void start(){
    if(!host||!ready||playing||closed||briefing140||countdown>0)return;
    try{
      for(Peer p:new ArrayList<>(peers.values()))if(p.observer204&&!observerReady204(p.id))
        dismissObserver204(p,"The host started before the observer finished loading");
      if(setup.useMapSettings&&!resuming){
        if(++briefingRound140<=0)throw new IOException("Briefing revision limit reached");
        broadcast(RoomProtocol.BRIEFING,briefingRound140,initialHash);enterBriefing140();
      }else countdown140();
    }catch(Exception e){fail(e.getMessage());}
  }
  private void begin()throws Exception{
    briefing140=briefingReady140=false;countdown=0;playing=true;firstFrame198=engine.worldFrame198();remaining=turn=0;Input[] first=new Input[8];for(int i=0;i<8;i++)if(setup.controllers[i]==1)first[i]=new Input(initialHash,resume==null?RoomProtocol.EMPTY:resume.commands[i]);inputs.put(0,first);
    resume=null;stateBlob=null;resetTiming();status="Connected";engine.started();
  }
  private void publishPause()throws Exception{boolean paused=localPaused;for(Peer p:peers.values())paused|=p.paused;remotePaused=paused;broadcast(RoomProtocol.PAUSE,++pauseSequence,paused?1:0);resetTiming();}
  void pulse(boolean paused){
    if(closed)return;try{
      paused&=!finished&&!localObserver204;if(localPaused!=paused){localPaused=paused;if(host)publishPause();else if(hello)send(0,RoomProtocol.PAUSE,++pauseSequence,paused?1:0);resetTiming();}
      long now=clock.now();if(host&&countdown>0){int next=localPaused||remotePaused?0:(int)Math.max(0,(countdownEnd-now+999)/1000);
        if(next==0&&!localPaused&&!remotePaused){broadcast(RoomProtocol.START,0,initialHash);begin();}
        else if(next!=countdown){countdown=next;engine.countdown(next);broadcast(RoomProtocol.COUNTDOWN,next,initialHash);if(next==0)updateReady();else status="Starting in "+next+"…";}}
      if(host&&briefing140&&countdown==0)updateBriefingReady140();
      if(now-lastPing>=2000){lastPing=now;expireWhispers198(-1);for(Peer p:new ArrayList<Peer>(peers.values())){if(p.rejectionDeadline198>=0){if(now>=p.rejectionDeadline198)disconnected(p.id);continue;}if(now-p.seen>60000){disconnected(p.id);continue;}if(p.pingAt>=0 && now-p.pingAt<6000)continue;p.pingAt=now;send(p.id,RoomProtocol.PING,0,now);}}
    }catch(Exception e){fail(e.getMessage());}
  }
  void save(Saved cb)throws Exception{
    if(!host||!playing||closed||finished||savePending!=null)throw new IOException("Only the host can save an active match");
    savePending=cb;barrier=saveBoundary();broadcast(RoomProtocol.SAVE,barrier,0);resetTiming();
  }
  private int saveBoundary(){int target=turn+(remaining>0?1:0);for(int at:departed)if(at!=Integer.MAX_VALUE)target=Math.max(target,at+1);if(!dropRecords105.isEmpty())target=Math.max(target,dropRecords105.lastKey()+1);return target;}
  MatchSetup savedSetup()throws Exception{MatchSetup value=setup.copy();for(int i=0;i<8;i++)if(departed[i]!=Integer.MAX_VALUE&&turn>departed[i])value.controllers[i]=0;return value;}
  boolean finished(){return finished;}
  boolean transportPaused203(){return playing && !closed && (localPaused||remotePaused) && barrier<0;}
  int frameMs(){int authored=engine.frameMs(setup.speed);return authored>0?authored:setup.frameMs();}
  void tick(double ms){
    if(!playing||closed)return;long now=clock.now(),elapsed=lastTick<0?0:Math.max(0,now-lastTick);lastTick=now;
    if(transportPaused203()){resetTiming();status="Paused";return;}
    if(!resetElapsed)activeMs+=elapsed;
    try{
      if(resetElapsed){accumulator=0;resetElapsed=false;}else if(blocked)accumulator=Math.min(accumulator,frameMs());else accumulator=Math.min(frameMs()*8.0,accumulator+Math.max(0,ms));
      if(barrier>=0||localObserver204&&!inputs.isEmpty()&&inputs.lastKey()>turn+1)
        accumulator=Math.max(accumulator,frameMs()*(double)turnFrames198);
      int steps=0;while(steps<8){
        if(remaining==0){
          if(!complete(turn)){blocked=accumulator>=frameMs();if(blocked){accumulator=frameMs();if(waitingAt<0)waitingAt=now;}status=blocked&&now-waitingAt>=750?waitingFor(false):"Connected";updateDropWindow105(now);break;}
          byte[][] all=commands(turn,true);
          if(barrier>=0&&turn>=barrier){
            if(host&&savePending!=null){byte[] saved=new RoomSnapshot(engine.snapshot(),all,localSlot).encode();Saved cb=savePending;savePending=null;barrier=-1;broadcast(RoomProtocol.SAVE,-1,0);cb.complete(saved);}resetTiming();return;
          }
          endWait();blocked=false;long checkpoint=turn==0?initialHash:engine.hash();hashes.put(turn,checkpoint);
          hashHistory198.addLast((firstFrame198+(long)turn*turnFrames198)+"/"+Long.toHexString(checkpoint));if(hashHistory198.size()>8)hashHistory198.removeFirst();
          if(!localObserver204){
            byte[] next=finished?RoomProtocol.EMPTY:engine.collect();store(turn+1,localSlot,checkpoint,next);
            if(host)broadcast(RoomProtocol.INPUT,((turn+1)<<3)|localSlot,checkpoint,next);
            else send(0,RoomProtocol.INPUT,((turn+1)<<3)|localSlot,checkpoint,next);
          }
          engine.apply(all);dropRecords105.remove(turn);inputs.remove(turn);if(turn>0)hashes.remove(turn-1);remaining=turnFrames198;status="Connected";
        }
        // Charge the interval that admitted this frame, then observe trigger
        // changes before deciding whether the next frame fits.
        int interval=frameMs();if(accumulator<interval)break;
        if(remaining<turnFrames198&&remaining%4==0)engine.apply(emptyNativeTurn198);
        engine.step();framesDone++;steps++;remaining--;accumulator-=interval;
        if(lastStep>=0)maxGap=Math.max(maxGap,(int)Math.min(Integer.MAX_VALUE,now-lastStep));lastStep=now;if(remaining==0)turn++;
      }
      maxSteps=Math.max(maxSteps,steps);sample(now);
      if(engine.gamePaused())status="Paused";
    }catch(Exception e){fail(e.getMessage());}
  }
  private void endWait(){closeDropWindow105();if(waitingAt>=0){waitMs+=Math.max(0,clock.now()-waitingAt);waitingAt=-1;}}
  private void resetTiming(){endWait();blocked=false;accumulator=0;lastTick=clock.now();lastStep=-1;resetElapsed=true;}
  private long totalWait(long now){return waitMs+(waitingAt<0?0:Math.max(0,now-waitingAt));}
  private void sample(long now){long wall=now-sampleAt;if(wall<1000)return;long active=activeMs-sampleActive,frames=framesDone-sampleFrames;double fps=active>0?frames*1000.0/active:0;
    double slowest=-1;
    for(Peer p:peers.values())if(p.lastPong>=0 && now-p.lastPong<=6000)slowest=Math.max(slowest,p.roundTripMs);
    networkSummary=String.format(Locale.ROOT,"%s %s | Game %.0f%% | Wait %.0f%%",peers.size()>1?"Max ping":"Ping",slowest<0?"—":Math.round(slowest)+" ms",fps*frameMs()/10,active>0?Math.min(100,(totalWait(now)-sampleWait)*100.0/active):0);
    sampleAt=now;sampleFrames=framesDone;sampleActive=activeMs;sampleWait=totalWait(now);sampleTx=tx;sampleRx=rx;recentMaxSteps=maxSteps;recentMaxGap=maxGap;maxSteps=maxGap=0;
  }
  String summary(){return networkSummary;}
  private String connectionStage(Peer p){
    if(!p.hello)return "Checking game version";
    if(playing)return "In game";
    if(briefing140)return "Mission briefing";
    if(countdown>0)return "Starting";
    if(host){
      if(!p.mapVerified)return "Checking or transferring map";
      if(!p.ready && resuming)return "Checking saved game";
      return p.ready?"Ready":"Waiting for readiness";
    }
    if(mapReceiver!=null)return "Checking or receiving map";
    if(stateReceiver!=null)return "Receiving saved game";
    return ready?"Ready":"Waiting for host setup";
  }
  private String peerDiagnostics(){
    StringBuilder result=new StringBuilder();
    long now=clock.now();
    for(Peer p:peers.values()){
      result.append("\n").append(p.name).append(" — ").append(connectionStage(p)).append(", ping ");
      if(p.lastPong>=0 && now-p.lastPong<=6000)result.append(Math.round(p.roundTripMs)).append(" ms");
      else result.append(p.lastPong<0?"awaiting reply":"no recent reply");
    }
    if(playing && blocked && !localPaused && !remotePaused)result.append("\n").append(waitingFor(true));
    return result.toString();
  }
  String diagnostics(){return "Network: "+networkSummary+peerDiagnostics()+"\nPlayers: "+joined()+" / "+humans()+"; local slot "+(localSlot+1)+"\nSimulation frames: "+framesDone+"; max steps/draw: "+recentMaxSteps+"; longest gap: "+recentMaxGap+" ms\nPacing recoveries: "+recoveries+"; network wait: "+totalWait(clock.now())+" ms\nTraffic: "+tx+" bytes sent, "+rx+" received"+(desync198.isEmpty()?"":"\n"+desync198)+(dataCheck139.isEmpty()?"":"\nLast connection check: "+dataCheck139);}
  long frames(){return framesDone;}
  void finish(){if(closed||finished)return;finished=true;if(localObserver204)return;try{if(host){localPaused=false;publishPause();}else send(0,RoomProtocol.FINISH,0,0);}catch(Exception e){fail(e.getMessage());}}
  void disconnected(int id){disconnected105(id,6);}
  private void disconnected105(int id,int reason){
    if(closed)return;Peer p=peers.remove(id);if(p==null)return;link.drop(id);connected=!peers.isEmpty();
    if(!host){stop("Host disconnected. The match has stopped",false);return;}
    if(p.observer204){
      observers204.remove(id);log(p.name+" left.");
      try{publishObservers204();}catch(Exception e){fail(e.getMessage());}
      return;
    }
    int slot=slotOf(id);if(slot<0)return;try{
      expireWhispers198(id);log(p.name+" left.");if(playing){int at=Math.max(turn+(remaining>0?1:0),p.highest+1);departed[slot]=at;departureReason105[slot]=reason;broadcast(RoomProtocol.DEPART,at,slot,new byte[]{(byte)reason});if(savePending!=null){barrier=saveBoundary();broadcast(RoomProtocol.SAVE,barrier,0);}publishPause();}
      else{occupants[slot]=-1;names[slot]="";reconfigure();}
    }catch(Exception e){fail(e.getMessage());}
  }
  void leave(){matchOptionsEditing135=matchOptionsPending135=false;if(closed)return;try{if(host)broadcast(RoomProtocol.LEAVE,0,0);else if(hello)send(0,RoomProtocol.LEAVE,0,0);}catch(Exception ignored){}closed=true;playing=false;link.close();}
  void fail(String reason){if(closed)return;String why=CoreDataDiagnostics139.errorText(reason);if(dataCheck139.isEmpty())dataCheck139=why;try{if(host)broadcast(RoomProtocol.ERROR,0,0,utf(why));else if(hello)send(0,RoomProtocol.ERROR,0,0,utf(why));}catch(Exception ignored){}stop(why,false);}
  private void stop(String why,boolean surrender){matchOptionsEditing135=matchOptionsPending135=false;if(closed)return;closed=true;playing=false;status=why;link.close();engine.stopped(why,surrender);}
}
