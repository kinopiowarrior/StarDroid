// Appended to the retained LobbyUi94Harness field/adapter prefix by the runner.
// Production methods below are extracted verbatim from NativeSurface.
 byte[] customMapScenario107;File inspectedMap107;MatchSetup eudOptionsSetup107;
 boolean eudOptionsRoom107;String eudOptionsReturn107="";NativeCampaign campaign;double hintUntil;
 final Preferences prefs=new Preferences();
 static final class Preferences {
  final HashMap<String,Object> values=new HashMap<>();int applied;
  int getInt(String key,int fallback){Object x=values.get(key);return x instanceof Integer?(Integer)x:fallback;}
  String getString(String key,String fallback){Object x=values.get(key);return x instanceof String?(String)x:fallback;}
  Preferences edit(){return this;}Preferences putInt(String key,int value){values.put(key,value);return this;}
  Preferences putString(String key,String value){values.put(key,value);return this;}void apply(){applied++;}
 }
 /* PRODUCTION_METHODS */
 static void section(ByteArrayOutputStream out,String tag,byte[] bytes)throws Exception {
  out.write(tag.getBytes(StandardCharsets.US_ASCII));out.write(ByteBuffer.allocate(4).order(ByteOrder.LITTLE_ENDIAN).putInt(bytes.length).array());out.write(bytes);
 }
 static byte[] ordinary(boolean utf8)throws Exception {
  ByteArrayOutputStream out=new ByteArrayOutputStream();section(out,"DIM ",new byte[]{64,0,64,0});section(out,"ERA ",new byte[2]);section(out,"VER ",new byte[]{(byte)205,0});
  byte[] owners=new byte[12],races=new byte[12];owners[0]=owners[1]=6;owners[6]=5;Arrays.fill(races,(byte)1);section(out,"OWNR",owners);section(out,"SIDE",races);
  Charset charset=utf8?StandardCharsets.UTF_8:GameLanguage.KOREAN;String[] text={"한국 지도","부대를 지키십시오.","한국 팀","두 번째 팀"};ArrayList<byte[]> encoded=new ArrayList<>();int size=2+2*text.length;
  for(String s:text){byte[] b=s.getBytes(charset);encoded.add(b);size+=b.length+1;}
  ByteBuffer strings=ByteBuffer.allocate(size).order(ByteOrder.LITTLE_ENDIAN);strings.putShort((short)text.length);int off=2+2*text.length;
  for(byte[] b:encoded){strings.putShort((short)off);off+=b.length+1;}for(byte[]b:encoded)strings.put(b).put((byte)0);
  section(out,"STR ",strings.array());section(out,"SPRP",new byte[]{1,0,2,0});byte[]force=new byte[20];for(int i=0;i<8;i++)force[i]=(byte)(i%2);force[8]=3;force[10]=4;section(out,"FORC",force);return out.toByteArray();
 }
 void setMap(byte[] chk)throws Exception {
  customMapScenario107=chk;NativeBridge.scenario=chk;customMapInfo=NativeMapInfo.parse(chk,GameLanguage.mapCharset());
  customMap=inspectedMap107=new File("Original test map.scx");customName=NativeArt.clean(customMapInfo.title);customDescription=NativeArt.clean(customMapInfo.description);
  customWidth=customMapInfo.width;customHeight=customMapInfo.height;customStarts=customMapInfo.starts;mapDetailsText=null;mapDetailsLines=Collections.emptyList();mapDetailsOffset=0;
 }
 void setGlue(boolean lobby) {
  if(glue!=null)glue.close();glue=new NativeGlue(art,lobby?"gluchat":"glucustm","palnl",false);glue.elapsed=1000;
  check(!glue.small.fallback&&!glue.dialogue.fallback&&!glue.large.fallback,"Original menu fonts were not loaded");
 }
 Bitmap render(int width,int height)throws Exception {
  Bitmap image=Bitmap.createBitmap(width,height,Bitmap.Config.ARGB_8888);Canvas c=new Canvas(image);paint.setColor(0xff000000);c.drawRect(0,0,width,height,paint);
  float scale=Math.min(width/(float)logicalWidth,height/480f);c.translate((width-logicalWidth*scale)/2,(height-480*scale)/2);c.scale(scale,scale);c.clipRect(0,0,logicalWidth,480);
  buttons.clear();menuCaptions.clear();menuBehindModal=!modal.isEmpty();glue.draw(c,1000);if(page.equals("nearby"))drawNearby(c);else drawCustom(c);
  if(!modal.isEmpty()){flushMenuButtons();buttons.clear();menuBehindModal=false;if(modal.equals("map-details"))drawMapDetails(c);else check(drawEudOptions107(c),"Unknown options modal");}
  flushMenuButtons();return image;
 }
 void capture(Path out,String name,int width,int height)throws Exception {
  Bitmap image=render(width,height);ImageIO.write(image.image,"png",out.resolve(name+".png").toFile());captures.add(name+".png");
 }
 static Button hit(EudOptions111Harness h,float x,float y){for(Button b:h.buttons)if(b.rect.contains(x,y))return b;return null;}
 static void tap(EudOptions111Harness h,float x,float y){Button b=hit(h,x,y);check(b!=null&&b.enabled,"Missing enabled control at "+x+","+y);b.action.run();}
 static void buttons(EudOptions111Harness h,int expected) {
  check(h.buttons.size()==expected,"Background controls leaked into popup: "+h.buttons.size());HashSet<Integer>keys=new HashSet<>();
  for(int i=0;i<h.buttons.size();i++){Button a=h.buttons.get(i);check(a.rect.left>=0&&a.rect.top>=0&&a.rect.right<=h.logicalWidth&&a.rect.bottom<=480,"Control exceeds viewport");check(h.modal.equals(a.modal),"Control uses wrong modal scope");if(a.key!=0)check(keys.add(a.key),"Duplicate popup hotkey");
   for(int j=i+1;j<h.buttons.size();j++){Button b=h.buttons.get(j);check(Math.min(a.rect.right,b.rect.right)<=Math.max(a.rect.left,b.rect.left)||Math.min(a.rect.bottom,b.rect.bottom)<=Math.max(a.rect.top,b.rect.top),"Popup controls overlap");}
  }
 }
 static int ink(Bitmap b,int l,int t,int r,int bottom) {int count=0;for(int y=t;y<bottom;y++)for(int x=l;x<r;x++){int v=b.getPixel(x,y);if(((v>>>16)&255)+((v>>>8)&255)+(v&255)>220)count++;}return count;}
 static boolean hangul(String s){for(char c:s.toCharArray())if(c>=0xac00&&c<=0xd7a3)return true;return false;}
 void room(boolean host,boolean ready,boolean resuming)throws Exception {
  page="nearby";nearbyStage="lobby";multiplayerSetup=true;nearby=new Room();nearby.host=host;nearby.ready=ready;nearby.resuming=resuming;nearby.localSlot=host?0:1;
  nearby.setup.setMapSettings(customMapInfo.owners,customMapInfo.races,customMapInfo.forces,true,-1);nearbySetup=nearby.setup;
  for(int i=0;i<8;i++){nearby.occupants[i]=i<2?i:-1;nearby.names[i]="Player "+(i+1);}setGlue(true);modal="";
 }
 public static void main(String[] args)throws Exception {
  NativeBridge.root=Paths.get(args[0]);Path out=Paths.get(args[1]);byte[] original=Files.readAllBytes(Paths.get(args[2]));PortText.load(Files.newInputStream(Paths.get(args[3])));PortText.select("en");
  GameLanguage.russianData=false;GameLanguage.selectMapText("auto");EudOptions111Harness h=new EudOptions111Harness();h.art=new NativeArt();h.setGlue(false);h.setMap(original);
  h.customSetup.setMapSettings(h.customMapInfo.owners,h.customMapInfo.races,h.customMapInfo.forces,false,-1);h.nearbySetup=h.customSetup.copy();h.nearbySetup.controllers[1]=1;
  check(h.customMapInfo.showEudOptions107(),"Original Korean EUD map was hidden");String originalWrong=h.customName;check(!hangul(originalWrong),"Western fixture unexpectedly decoded Korean");
  h.render(640,480);tap(h,505,67);check(h.modal.equals("eud-options"),"Thumbnail options entry did not open popup");h.capture(out,"eud-custom-classic",640,480);buttons(h,10);check(hit(h,20,20)==null,"Outside tap can activate background");
  String roster=h.customSetup.json().toString();Bitmap thumbnail=h.mapThumbnail;int applied=h.prefs.applied;
  tap(h,438,320);check(GameLanguage.mapTextCode().equals("ko")&&h.prefs.getString("custom-map-text-language","").equals("ko"),"Korean choice did not persist old preference");check(h.prefs.applied==applied+1,"Preference applied wrong number of times");
  check(hangul(h.customName)&&!h.customName.equals(originalWrong),"Original map title did not refresh immediately");check(h.customSetup.json().toString().equals(roster)&&h.mapThumbnail==thumbnail,"Language change reset roster or thumbnail");
  NativeMapInfo expected=NativeMapInfo.parse(original,GameLanguage.KOREAN);check(h.customDescription.equals(NativeArt.clean(expected.description))&&Arrays.equals(h.customMapInfo.forceNames,expected.forceNames),"Description/team names did not re-decode");
  NativeCampaign started=new NativeCampaign(original,0,true);check(started.textCharset.equals(GameLanguage.KOREAN),"New match presenter misses chosen language");
  h.render(640,480);tap(h,438,106);check(h.customSetup.eudTiming99==2&&h.preferredEudTiming(h.customMap)==2,"Modern choice did not persist profile");h.capture(out,"eud-custom-modern-korean",640,480);buttons(h,10);
  check(h.customSetup.eudOptions109==0&&h.preferredEudOptions109(h.customMap)==0,"Options did not default to strict/classic");
  int timing=h.customSetup.eudTiming99;String language=GameLanguage.mapTextCode();
  h.render(640,480);tap(h,438,188);check(h.customSetup.eudOptions109==2&&h.preferredEudOptions109(h.customMap)==2,"64-bit layout choice did not persist");
  h.render(640,480);tap(h,320,226);check(h.customSetup.eudOptions109==3&&h.preferredEudOptions109(h.customMap)==3,"Recovery switch clobbered layout");
  h.capture(out,"eud-options-both-enabled",640,480);buttons(h,10);
  Bitmap warnings=h.render(640,480);check(ink(warnings,90,245,550,277)>120,"Recovery warning is invisible");
  h.setEudOptions109(-1);h.setEudOptions109(4);check(h.customSetup.eudOptions109==3,"Invalid options admitted");
  int optionApplied=h.prefs.applied;h.setEudOptions109(3);check(h.prefs.applied==optionApplied,"Unchanged options rewrote preferences");
  h.render(640,480);tap(h,202,188);check(h.customSetup.eudOptions109==1,"Classic layout choice cleared recovery");
  h.render(640,480);tap(h,320,226);check(h.customSetup.eudOptions109==0,"Recovery cannot be disabled");
  check(h.customSetup.eudTiming99==timing&&GameLanguage.mapTextCode().equals(language),"Options altered timing or local language");
  File otherMap=new File("Unconfigured map.scx");check(h.preferredEudOptions109(otherMap)==0,"Options leaked to another map");
  h.prefs.putInt("custom-eud-options109:"+otherMap.getName(),4);check(h.preferredEudOptions109(otherMap)==0,"Invalid stored options were admitted");
  h.setEudOptions109(3);
  h.setEudProfile107(0);h.setEudProfile107(3);check(h.customSetup.eudTiming99==2,"Invalid profile was admitted");h.setMapTextLanguage107("invalid");check(GameLanguage.mapTextCode().equals("ko"),"Invalid language changed preference");
  int savedApplied=h.prefs.applied;h.setMapTextLanguage107("ko");check(h.prefs.applied==savedApplied,"Same language unnecessarily rewrote state");
  for(String lang:new String[]{"en","ru","de","es","fr"}){
   PortText.select(lang);Bitmap image=h.render(640,480);buttons(h,10);check(ink(image,90,31,550,59)>60,"Translated popup title invisible");
   String timingHelp=PortText.text("Match the map's timing. Modern is not faster.");
   String languageHelp=PortText.text("Korean supports English; other languages may need another setting.")+"\n"+PortText.text("UTF-8 text is detected automatically.");
   check((h.glue.small.lines(timingHelp,460).size()-1)*16+h.glue.small.height<=28,"Timing explanation clips: "+lang);
   check((h.glue.small.lines(languageHelp,460).size()-1)*16+h.glue.small.height<=34,"Language explanation clips: "+lang);
   check(h.glue.small.measure("Wireframe layout (must match map)")<=460,"Wireframe explanation clips: "+lang);
   h.capture(out,"eud-custom-"+lang,640,480);
  }
  PortText.select("en");h.logicalWidth=960;h.capture(out,"eud-wide-layout",960,480);buttons(h,10);h.logicalWidth=640;h.capture(out,"eud-phone-landscape",1280,720);h.capture(out,"eud-phone-portrait",720,1280);
  h.render(640,480);tap(h,320,435);check(h.modal.isEmpty()&&h.buttons.isEmpty(),"Close leaves popup input active");
  h.multiplayerSetup=true;h.render(640,480);tap(h,505,67);h.setEudProfile107(2);h.setEudOptions109(3);check(h.nearbySetup.eudTiming99==2&&h.nearbySetup.eudOptions109==3,"Multiplayer creation uses wrong setup");h.closeEudOptions107();h.multiplayerSetup=false;
  // Every prepared-room combination must refresh its captured presenter charset,
  // including the not-ready host and guest while map/save bytes are transferring.
  int roomCases=0;
  for(boolean host:new boolean[]{true,false})for(boolean ready:new boolean[]{true,false})for(boolean resuming:new boolean[]{true,false}) {
   GameLanguage.selectMapText("auto");h.setMap(original);h.room(host,ready,resuming);h.campaign=new NativeCampaign(original,h.nearby.localSlot,true);NativeCampaign previous=h.campaign;h.chatEditing=true;
   h.render(640,480);tap(h,505,67);check(!h.chatEditing,"Opening options leaves chat keyboard active");h.render(640,480);buttons(h,10);
   check(hit(h,202,106).enabled==(host&&!resuming)&&hit(h,438,106).enabled==(host&&!resuming),"Profile host/resume lock is wrong");
   int profile=h.nearby.setup.eudTiming99;h.setEudProfile107(2);check(h.nearby.setup.eudTiming99==(host&&!resuming?2:profile),"Guest/resuming profile changed");check(h.nearby.changes==(host&&!resuming?1:0),"Profile bypassed or duplicated room callback");
   check(hit(h,202,188).enabled==(host&&!resuming)&&hit(h,438,188).enabled==(host&&!resuming)&&hit(h,320,226).enabled==(host&&!resuming),"Option host/resume lock is wrong");
   int oldOptions=h.nearby.setup.eudOptions109;h.setEudOptions109(3);
   check(h.nearby.setup.eudOptions109==(host&&!resuming?3:oldOptions),"Guest/resuming options changed");
   check(h.nearby.optionChanges==(host&&!resuming?1:0),"Options bypassed or duplicated room callback");
   int optionCallbacks=h.nearby.optionChanges;
   int callbacks=h.nearby.changes;String roomSetup=h.nearby.setup.json().toString();tap(h,438,320);
   check(h.campaign!=previous&&h.campaign.textCharset.equals(GameLanguage.KOREAN),"Prepared room presenter retained stale charset: "+host+"/"+ready+"/"+resuming);
   check(h.nearby.changes==callbacks&&h.nearby.optionChanges==optionCallbacks&&h.nearby.setup.json().toString().equals(roomSetup),"Local language was broadcast as shared setup");
   if(ready&&!resuming)h.capture(out,host?"eud-lobby-host":"eud-lobby-guest",640,480);
   h.closeEudOptions107();roomCases++;
  }
  h.room(true,true,false);h.openEudOptions107(true);h.nearby.setup=h.nearby.setup.copy();h.render(640,480);check(h.modal.isEmpty(),"Stale lobby setup keeps popup active");
  for(int lock=0;lock<3;lock++){h.room(true,true,false);h.nearby.closed=lock==0;h.nearby.playing=lock==1;h.nearby.countdown=lock==2?5:0;h.openEudOptions107(true);check(h.modal.isEmpty(),"Options open in locked room");}
  // Confidently ordinary maps have no EUD entry but retain language access in
  // the thumbnail's Map Information popup, for UMS and non-UMS modes.
  for(boolean ums:new boolean[]{true,false}) {
   h.page="custom";h.multiplayerSetup=false;h.nearby=null;h.setGlue(false);h.modal="";GameLanguage.selectMapText("auto");h.setMap(ordinary(false));h.customSetup=new MatchSetup(false);h.customSetup.useMapSettings=ums;
   check(!h.customMapInfo.showEudOptions107(),"Ordinary fixture is falsely labeled EUD");h.render(640,480);if(ums)check(hit(h,505,67)==null,"Ordinary UMS still shows EUD button");
   tap(h,505,172);check(h.modal.equals("map-details"),"Ordinary thumbnail fails to open details");h.capture(out,ums?"ordinary-map-details":"melee-map-details",640,480);
   tap(h,160,420);check(h.modal.equals("map-text-language"),"Ordinary map has no text-language route");h.capture(out,ums?"ordinary-language":"melee-language",640,480);buttons(h,5);
   tap(h,438,191);check(h.customName.equals("한국 지도")&&h.customDescription.equals("부대를 지키십시오.")&&h.customMapInfo.forceNames[0].equals("한국 팀"),"Ordinary Korean metadata did not refresh");
   h.render(640,480);tap(h,320,350);check(h.modal.equals("map-details"),"Language Close does not return to map details");h.render(640,480);check(h.mapDetailsText.equals(h.customDescription),"Returned details retain stale description cache");h.closeMapDetails();
  }
  // An EUD map intentionally switched to Melee also needs the ordinary text route.
  h.setMap(original);h.customSetup.useMapSettings=false;h.modal="map-details";h.render(640,480);tap(h,160,420);check(h.modal.equals("map-text-language"),"EUD metadata in Melee loses text-language access");h.closeEudOptions107();h.closeMapDetails();
  h.setMap(ordinary(false));h.room(false,false,false);h.modal="map-details";h.nearby.countdown=3;h.render(640,480);check(!hit(h,160,420).enabled,"Countdown exposes enabled no-op language control");h.nearby.countdown=0;
  // Invalid replacement metadata must not leave partially selected language.
  h.page="custom";h.multiplayerSetup=false;h.nearby=null;h.modal="";h.setGlue(false);GameLanguage.selectMapText("auto");h.setMap(ordinary(false));h.customSetup.useMapSettings=true;h.openMapTextLanguage107();byte[] saved=h.customMapScenario107;String title=h.customName;
  h.customMapScenario107=new byte[]{1,2,3};String pref=h.prefs.getString("custom-map-text-language","");h.setMapTextLanguage107("ko");check(GameLanguage.mapTextCode().equals("auto")&&h.customName.equals(title)&&h.prefs.getString("custom-map-text-language","").equals(pref),"Failed decode left partially changed setting");check(h.hintUntil>h.clock,"Decode failure has no visible error deadline");h.customMapScenario107=saved;h.closeEudOptions107();
  // Valid UTF-8 retains precedence under every manual legacy setting.
  h.setMap(ordinary(true));h.openMapTextLanguage107();for(String code:new String[]{"ko","western","ru","auto"}){h.setMapTextLanguage107(code);check(h.customName.equals("한국 지도"),"Manual charset corrupts valid UTF-8");}h.closeEudOptions107();
  check(GameLanguage.charset().equals(GameLanguage.WESTERN),"Map-language choice changed archive charset");
  System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"preparedRoomCases\":"+roomCases+",\"captures\":"+captures.size()+",\"nativeScenarioReads\":"+NativeBridge.chkReads+"}");
 }
}
