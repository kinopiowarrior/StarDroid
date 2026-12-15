// Appended to the retained LobbyUi94Harness field/adapter prefix by the runner.
// Production methods below are extracted verbatim from NativeSurface.
 byte[] customMapScenario107;File inspectedMap107;MatchSetup eudOptionsSetup107;
 boolean eudOptionsRoom107;String eudOptionsReturn107="";NativeCampaign campaign;double hintUntil;
 MatchSetup matchOptionsSetup113;boolean matchOptionsRoom113;
 void resetDesktop(boolean value){}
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
  buttons.clear();menuCaptions.clear();menuBehindModal=!modal.isEmpty();glue.draw(c,1000);drawMatchOptionsButton113(c,page.equals("nearby")?nearby.setup:(multiplayerSetup?nearbySetup:customSetup),page.equals("nearby"),true);
  if(!modal.isEmpty()){flushMenuButtons();buttons.clear();menuBehindModal=false;check(drawMatchOptions113(c)||drawEudOptions107(c),"Unknown options modal");}
  flushMenuButtons();return image;
 }
 void capture(Path out,String name,int width,int height)throws Exception {
  Bitmap image=render(width,height);ImageIO.write(image.image,"png",out.resolve(name+".png").toFile());captures.add(name+".png");
 }
 static Button hit(OptionsUi114Harness h,float x,float y){for(Button b:h.buttons)if(b.rect.contains(x,y))return b;return null;}
 static void tap(OptionsUi114Harness h,float x,float y){Button b=hit(h,x,y);check(b!=null&&b.enabled,"Missing enabled control at "+x+","+y);b.action.run();}
 static void buttons(OptionsUi114Harness h,int expected) {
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
 static void plainControls(OptionsUi114Harness h,int expected) {
  buttons(h,expected);for(Button b:h.buttons)check(b.key==0,"Option still allocates a highlighted hotkey");
 }
 static void bodyFits(OptionsUi114Harness h,String label,int height) {
  String text=PortText.text(label);check((h.glue.small.lines(text,460).size()-1)*16+h.glue.small.height<=height,"Help clips for "+PortText.language+": "+label);
 }
 void backdrop() {
  Bitmap image=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);Canvas c=new Canvas(image);
  paint.setColor(0xff6080c0);c.drawRect(0,0,640,480,paint);check(drawMatchOptions113(c)||drawEudOptions107(c),"Options backdrop did not draw");flushMenuButtons();
  // Android/AWT alpha rounding may differ by one; compare identical drawing operations.
  Bitmap expected=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);Canvas other=new Canvas(expected);
  paint.setColor(0xff6080c0);other.drawRect(0,0,640,480,paint);
  paint.setColor(0x38000000);other.drawRect(0,0,640,480,paint);
  paint.setColor(0xd0000000);int top=modal.equals("match-options")?22:modal.equals("map-text-language")?100:62;
  other.drawRect(70,top,570,modal.equals("match-options")?458:modal.equals("map-text-language")?380:418,paint);
  check(image.getPixel(5,5)==expected.getPixel(5,5),"Backdrop exterior differs from thumbnail");
  check(image.getPixel(80,top+10)==expected.getPixel(80,top+10),"Backdrop panel differs from thumbnail");
  check((image.getPixel(80,top+10)&0xffffff)!=0,"Backdrop hides all underlying artwork");
 }
 public static void main(String[] args)throws Exception {
  NativeBridge.root=Paths.get(args[0]);Path out=Paths.get(args[1]);byte[] original=Files.readAllBytes(Paths.get(args[2]));PortText.load(Files.newInputStream(Paths.get(args[3])));PortText.select("en");
  GameLanguage.russianData=false;GameLanguage.selectMapText("western");OptionsUi114Harness h=new OptionsUi114Harness();h.art=new NativeArt();h.setGlue(false);h.setMap(original);
  for(boolean multiplayer:new boolean[]{false,true})for(int prior=0;prior<16;prior++)for(int preference=0;preference<16;preference++) {
   h.multiplayerSetup=multiplayer;h.prefs.putInt("custom-match-options113",preference);MatchSetup previous=new MatchSetup(multiplayer);previous.matchOptions113=prior;
   check(h.matchOptionsForMap114(previous,true)==0,"New UMS inherited melee modifiers");
   check(h.matchOptionsForMap114(previous,false)==prior,"Melee map change lost current choices");
   previous.useMapSettings=true;check(h.matchOptionsForMap114(previous,true)==0,"UMS map change inherited old saved modifiers");
   check(h.matchOptionsForMap114(previous,false)==preference,"Return to melee did not restore preference");
   check(previous.matchOptions113==prior,"Browser boundary mutated old/save setup");
  }
  for(int invalid:new int[]{-1,16,255,Integer.MAX_VALUE}) {h.prefs.putInt("custom-match-options113",invalid);MatchSetup previous=new MatchSetup(false);previous.useMapSettings=true;check(h.matchOptionsForMap114(previous,false)==0,"Invalid stored preset accepted");}
  h.multiplayerSetup=false;h.prefs.putInt("custom-match-options113",0);
  h.customSetup.setMapSettings(h.customMapInfo.owners,h.customMapInfo.races,h.customMapInfo.forces,false,-1);h.nearbySetup=h.customSetup.copy();h.nearbySetup.controllers[1]=1;
  check(h.customMapInfo.showEudOptions107()&&h.customMapInfo.usesEud,"Original Korean EUD map missing");check(hangul(h.customName),"EUD ignores forced Korean decoding");
  h.capture(out,"eud-entry-only",640,480);plainControls(h,1);h.openMatchOptions113(false);check(h.modal.isEmpty(),"UMS opened Match Options directly");
  tap(h,505,67);check(h.modal.equals("eud-options"),"EUD entry failed");h.capture(out,"eud-options",640,480);plainControls(h,6);h.backdrop();
  check(!h.mapTextLanguageAvailable107(),"EUD retains language access");String language=GameLanguage.mapTextCode();h.setMapTextLanguage107("ru");check(GameLanguage.mapTextCode().equals(language),"EUD changed language");
  tap(h,438,153);check(h.customSetup.eudTiming99==2,"Modern callback failed");h.render(640,480);tap(h,438,235);h.render(640,480);tap(h,320,273);check(h.customSetup.eudOptions109==3,"EUD option callbacks failed");h.closeEudOptions107();
  for(String lang:new String[]{"en","ru","de","es","fr"}) {
   PortText.select(lang);h.capture(out,"eud-entry-"+lang,640,480);plainControls(h,1);h.openEudOptions107(false);h.capture(out,"eud-options-"+lang,640,480);plainControls(h,6);h.closeEudOptions107();
  }
  PortText.select("en");
  // Pure UMS has no gameplay modifiers or EUD launcher.
  h.setMap(ordinary(false));h.customSetup.setMapSettings(h.customMapInfo.owners,h.customMapInfo.races,h.customMapInfo.forces,false,-1);h.capture(out,"pure-ums-no-match-options",640,480);plainControls(h,0);h.openMatchOptions113(false);check(h.modal.isEmpty(),"Pure UMS exposes Match Options");
  // Melee popup: explicit independent larva-selection choices and other toggles.
  h.customSetup=new MatchSetup(false);h.render(640,480);plainControls(h,1);tap(h,505,67);h.capture(out,"match-options-classic",640,480);plainControls(h,7);h.backdrop();
  check(hit(h,20,20)==null,"Outside tap reaches background");
  tap(h,320,83);check(h.customSetup.heroMode,"Hero toggle failed");
  h.render(640,480);tap(h,320,213);check(h.customSetup.matchOptions113==1,"Expanded choice failed");
  h.render(640,480);tap(h,320,213);check(h.customSetup.matchOptions113==1,"Selected choice toggled itself off");
  h.render(640,480);tap(h,320,179);check(h.customSetup.matchOptions113==0,"Classic choice failed");
  h.render(640,480);tap(h,320,213);
  for(int y:new int[]{251,285,319}){h.render(640,480);tap(h,320,y);}
  check(h.customSetup.matchOptions113==15&&h.prefs.getInt("custom-match-options113",-1)==15,"Match callbacks failed");
  check(h.newCustomSetup113(false).matchOptions113==15&&h.newCustomSetup113(true).matchOptions113==15,"New match defaults lost");
  h.capture(out,"match-options-expanded",640,480);
  for(String lang:new String[]{"en","ru","de","es","fr"}) {
   PortText.select(lang);h.capture(out,"match-options-"+lang,640,480);plainControls(h,7);
   bodyFits(h,"Choose larvae from one Hatchery or up to 12 across all your Hatcheries.",34);
   bodyFits(h,"SC2-style morphing uses one larva per press. Smart casting uses one eligible caster per cast. Only idle starting workers auto-harvest.",56);
   for(String label:new String[]{"Selected Hatchery (up to 3)","All Hatcheries (up to 12)"})check(h.glue.small.measure(PortText.text(label))+16<=460,"Choice caption clips: "+lang);
  }
  PortText.select("en");h.logicalWidth=960;h.capture(out,"match-options-wide",960,480);plainControls(h,7);h.logicalWidth=640;h.capture(out,"match-options-landscape",1536,709);h.capture(out,"match-options-portrait",720,1280);h.closeMatchOptions113();
  int roomCases=0;
  for(boolean host:new boolean[]{true,false})for(boolean ready:new boolean[]{true,false})for(boolean resuming:new boolean[]{true,false}) {
   h.setMap(original);h.room(host,ready,resuming);h.render(640,480);plainControls(h,1);h.openMatchOptions113(true);check(h.modal.isEmpty(),"UMS room allows match modifiers");
   h.openEudOptions107(true);h.render(640,480);plainControls(h,6);
   check(hit(h,438,153).enabled==(host&&!resuming)&&hit(h,438,235).enabled==(host&&!resuming),"EUD host/resume guard wrong");h.setEudOptions109(3);check(h.nearby.setup.eudOptions109==(host&&!resuming?3:0),"EUD callback bypassed guard");h.closeEudOptions107();
   h.nearby.setup=new MatchSetup(true);h.nearbySetup=h.nearby.setup;h.chatEditing=true;h.openMatchOptions113(true);check(!h.chatEditing,"Match popup leaves keyboard active");h.render(640,480);plainControls(h,7);
   check(hit(h,320,319).enabled==(host&&!resuming),"Match host/resume guard wrong");int old=h.nearby.setup.matchOptions113;h.toggleMatchOption113(8);
   check(h.nearby.setup.matchOptions113==(host&&!resuming?(old^8):old),"Match edit bypassed guard");check(h.nearby.matchChanges==(host&&!resuming?1:0),"Match callback count wrong");
   h.capture(out,"match-room-"+host+"-"+ready+"-"+resuming,640,480);h.closeMatchOptions113();roomCases++;
  }
  for(int lock=0;lock<3;lock++){h.room(true,true,false);h.nearby.setup=new MatchSetup(true);h.nearby.closed=lock==0;h.nearby.playing=lock==1;h.nearby.countdown=lock==2?5:0;h.openMatchOptions113(true);check(h.modal.isEmpty(),"Locked Match popup opened");h.openEudOptions107(true);check(h.modal.isEmpty(),"Locked EUD popup opened");}
  h.room(true,true,false);h.nearby.setup=new MatchSetup(true);h.openMatchOptions113(true);h.nearby.setup=h.nearby.setup.copy();h.render(640,480);check(h.modal.isEmpty(),"Stale Match popup active");
  h.page="custom";h.nearby=null;h.multiplayerSetup=false;h.setGlue(false);h.setMap(ordinary(false));h.customSetup=new MatchSetup(false);
  check(h.mapTextLanguageAvailable107(),"Ordinary map lost text language support");h.openMapTextLanguage107();h.capture(out,"ordinary-language",640,480);plainControls(h,5);h.backdrop();h.setMapTextLanguage107("ko");check(hangul(h.customName),"Ordinary Korean choice failed");h.closeEudOptions107();
  System.out.println("RESULT {\"testedBuild\":114,\"passed\":true,\"checks\":"+checks+",\"roomCases\":"+roomCases+",\"captures\":"+captures.size()+",\"umsModifiersHidden\":true,\"allOptionsWithoutMnemonics\":true}");
 }
}
