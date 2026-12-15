// Appended to the retained LobbyUi94Harness field/adapter prefix by the runner.
// Every production method below is extracted verbatim from NativeSurface.
 File gameFiles;List<NativeMapCatalog113.Entry> mapCatalog113=Collections.emptyList();
 int mapFilter113,mapSort113;boolean mapCatalogBusy113;String mapCatalogStatus113="";
 NativeMapCatalog113.DeleteRequest mapDelete113;
 final Preferences prefs=new Preferences();
 static final class Preferences {
  final HashMap<String,Object> values=new HashMap<>();int applied;
  int getInt(String key,int fallback){Object x=values.get(key);return x instanceof Integer?(Integer)x:fallback;}
  Preferences edit(){return this;}Preferences putInt(String key,int value){values.put(key,value);return this;}void apply(){applied++;}
 }
 void pickMapImport(){}
 boolean mapTextLanguageAvailable107(){return false;}void openMapTextLanguage107(){}
 /* PRODUCTION_METHODS */
 Bitmap render(int width,int height)throws Exception {
  Bitmap image=Bitmap.createBitmap(width,height,Bitmap.Config.ARGB_8888);Canvas c=new Canvas(image);paint.setColor(0xff000000);c.drawRect(0,0,width,height,paint);
  float scale=Math.min(width/(float)logicalWidth,height/480f);c.translate((width-logicalWidth*scale)/2,(height-480*scale)/2);c.scale(scale,scale);c.clipRect(0,0,logicalWidth,480);
  buttons.clear();menuCaptions.clear();menuBehindModal=!modal.isEmpty();glue.draw(c,1000);customLabel(c,6,"Maps",glue.large,0);drawMapBrowser(c);
  if(!modal.isEmpty()){flushMenuButtons();buttons.clear();menuBehindModal=false;check(drawMapOptions113(c)||drawMapDetails(c),"Unknown map popup");}
  flushMenuButtons();return image;
 }
 void capture(Path out,String name,int width,int height)throws Exception {Bitmap image=render(width,height);ImageIO.write(image.image,"png",out.resolve(name+".png").toFile());captures.add(name+".png");}
 static Button hit(ListOptions114Harness h,float x,float y){for(Button b:h.buttons)if(b.rect.contains(x,y))return b;return null;}
 static void tap(ListOptions114Harness h,float x,float y){Button b=hit(h,x,y);check(b!=null&&b.enabled,"Missing enabled control at "+x+","+y);b.action.run();}
 static void controls(ListOptions114Harness h,int expected) {
  check(h.buttons.size()==expected,"Background controls leaked into popup: "+h.buttons.size());HashSet<Integer>keys=new HashSet<>();
  for(int i=0;i<h.buttons.size();i++){Button a=h.buttons.get(i);check(a.rect.left>=0&&a.rect.top>=0&&a.rect.right<=h.logicalWidth&&a.rect.bottom<=480,"Control exceeds viewport");check(h.modal.equals(a.modal),"Control uses wrong modal scope");check(a.key==0,"List submenu still allocates a highlighted hotkey");
   for(int j=i+1;j<h.buttons.size();j++){Button b=h.buttons.get(j);check(Math.min(a.rect.right,b.rect.right)<=Math.max(a.rect.left,b.rect.left)||Math.min(a.rect.bottom,b.rect.bottom)<=Math.max(a.rect.top,b.rect.top),"Popup controls overlap");}
  }
 }
 void waitForWorker()throws Exception {
  long until=System.currentTimeMillis()+15000;
  while(mapCatalogBusy113||GameDataOperation.busy()||!pending.isEmpty()) {drain();if(System.currentTimeMillis()>until)throw new AssertionError("Map worker did not finish");Thread.sleep(2);}
 }
 void backdrop() {
  Bitmap image=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);Canvas c=new Canvas(image);
  paint.setColor(0xff6080c0);c.drawRect(0,0,640,480,paint);check(drawMapOptions113(c),"List backdrop did not draw");flushMenuButtons();
  Bitmap expected=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);Canvas other=new Canvas(expected);
  paint.setColor(0xff6080c0);other.drawRect(0,0,640,480,paint);
  paint.setColor(0x38000000);other.drawRect(0,0,640,480,paint);
  paint.setColor(0xd0000000);other.drawRect(70,58,570,422,paint);
  check(image.getPixel(5,5)==expected.getPixel(5,5),"List backdrop exterior differs from thumbnail");
  check(image.getPixel(80,68)==expected.getPixel(80,68),"List backdrop panel differs from thumbnail");
  check((image.getPixel(80,68)&0xffffff)!=0,"List backdrop hides underlying artwork");
 }
 public static void main(String[] args)throws Exception {
  NativeBridge.root=Paths.get(args[0]);Path out=Paths.get(args[1]);PortText.load(Files.newInputStream(Paths.get(args[3])));PortText.select("en");
  File root=Files.createTempDirectory("map-options113-ui-").toFile(),files=new File(root,"files"),cache=new File(root,"cache");files.mkdirs();cache.mkdirs();
  try {
   ListOptions114Harness h=new ListOptions114Harness();h.gameFiles=files;h.art=new NativeArt();h.glue=new NativeGlue(h.art,"glucustm","palnl",false);h.glue.elapsed=1000;
   check(!h.glue.small.fallback&&!h.glue.large.fallback,"Original menu fonts missing");
   File melee=MapCatalog114Test.install(files,cache,"Alpha.scx",MapCatalog114Test.scenario(1,4,false,false),true);
   File ums=MapCatalog114Test.install(files,cache,"Bravo.scx",MapCatalog114Test.scenario(2,2,true,false),true);
   File eud=MapCatalog114Test.install(files,cache,"Charlie.scx",MapCatalog114Test.scenario(3,8,true,true),true);
   h.refreshMapBrowser113();h.capture(out,"map-browser-options-entry",640,480);
   for(String lang:new String[]{"en","ru","de","es","fr"}) {
    PortText.select(lang);h.capture(out,"map-browser-entry-"+lang,640,480);
    String listCaption=PortText.text("List options");NativeArt.Font labelFont=h.glue.dialogue.measure(listCaption)>116?h.glue.small:h.glue.dialogue;
    check(labelFont.measure(listCaption)<=116,"List options launcher clips: "+lang+" width "+labelFont.measure(listCaption));
    String importCaption=PortText.text("Import");NativeArt.Font importFont=h.glue.dialogue.measure(importCaption)>86?h.glue.small:h.glue.dialogue;check(importFont.measure(importCaption)<=86,"Import launcher clips: "+lang);
    check(hit(h,155,110).key==0,"List options launcher allocates hotkey: "+lang);
   }
   PortText.select("en");h.render(640,480);
   Button option=hit(h,155,110),imp=hit(h,280,110);check(option!=null&&imp!=null&&option.rect.right<imp.rect.left,"Options missing between Maps and Import");
   check(option.key==0,"List options launcher has highlighted key");tap(h,155,110);check(h.modal.equals("map-options113"),"Options entry does not open popup");h.capture(out,"map-options-all",640,480);controls(h,5);h.backdrop();h.render(640,480);
   check(!hit(h,180,296).enabled,"Built-in Weave can be deleted");check(hit(h,60,150)==null,"Popup allows background map selection");
   tap(h,375,132);check(h.mapFilter113==1&&h.customMaps.equals(Arrays.asList(ums))&&h.customMap.equals(ums),"UMS filter fails to select visible map");
   h.render(640,480);tap(h,375,132);check(h.mapFilter113==2&&h.customMaps.equals(Arrays.asList(eud))&&h.customMap.equals(eud),"EUD filter leaves a hidden selection");
   h.capture(out,"map-options-eud",640,480);tap(h,375,172);check(h.mapSort113==1&&h.prefs.getInt("map-sort113",-1)==1,"Sort control does not save selection");
   h.mapFilter113=4;h.refreshMapBrowser113();check(h.customMaps.isEmpty()&&h.customMapInfo==null,"Empty filter keeps old preview");
   h.render(640,480);check(!hit(h,180,296).enabled,"Empty filter offers hidden-map deletion");
   try{h.validateCustomSetup(h.customSetup,false);throw new AssertionError("Empty filtered list launches stale map");}catch(IOException expected){checks++;}
   h.closeMapOptions113();h.capture(out,"map-browser-no-results",640,480);h.openMapOptions113();
   h.mapFilter113=2;h.refreshMapBrowser113();h.render(640,480);tap(h,180,296);
   check(h.modal.equals("map-delete113")&&h.mapDelete113.count()==1&&eud.exists(),"Delete selection did not request confirmation");h.capture(out,"map-delete-selected",640,480);controls(h,2);
   tap(h,430,325);check(h.modal.equals("map-options113")&&eud.exists(),"Cancel selected delete removed map");
   h.render(640,480);tap(h,180,296);h.render(640,480);tap(h,180,325);h.waitForWorker();
   check(!eud.exists()&&ums.exists()&&melee.exists()&&h.customMaps.isEmpty(),"Single-confirmation delete affected wrong map");
   h.mapFilter113=3;h.refreshMapBrowser113();h.selectCustomMap(melee);h.render(640,480);tap(h,435,296);
   check(h.mapDelete113.count()==2&&!h.mapDelete113.finalStep(),"All deletion omits maps hidden by current filter");h.capture(out,"map-delete-all-first",640,480);controls(h,2);
   tap(h,180,325);check(h.mapDelete113.finalStep()&&melee.exists()&&ums.exists(),"First all-map confirmation already deleted maps");h.capture(out,"map-delete-all-final",640,480);controls(h,2);
   tap(h,430,325);check(melee.exists()&&ums.exists()&&h.mapDelete113==null,"Cancel final stage deleted maps");
   h.render(640,480);tap(h,435,296);h.render(640,480);tap(h,180,325);h.render(640,480);tap(h,180,325);h.waitForWorker();
   check(!melee.exists()&&!ums.exists()&&NativeMaps.list(files).size()==1,"Second all-map confirmation failed");
   // Legacy collection indexes off the UI thread and updates the current filtered view.
   File legacy=MapCatalog114Test.install(files,cache,"Legacy.scx",MapCatalog114Test.scenario(4,2,true,true),false);
   h.mapFilter113=2;h.refreshMapBrowser113();check(h.customMaps.isEmpty(),"Legacy fixture unexpectedly indexed");h.indexMapCatalog113();h.waitForWorker();
   check(h.customMaps.equals(Arrays.asList(legacy))&&h.customMap.equals(legacy),"Background classification did not refresh visible list");
   GameDataOperation.Lease lease=GameDataOperation.begin("Importing fixture");h.render(640,480);check(!hit(h,180,296).enabled&&!hit(h,435,296).enabled,"Deletion enabled during another file operation");h.requestMapDelete113(true);check(h.mapDelete113==null,"Busy guard bypassed");GameDataOperation.finish(lease,"");
   h.mapCatalogStatus113="";
   for(String lang:new String[]{"en","ru","de","es","fr"}){PortText.select(lang);h.capture(out,"map-options-"+lang,640,480);controls(h,5);}
   PortText.select("en");h.logicalWidth=960;h.capture(out,"map-options-wide",960,480);controls(h,5);h.logicalWidth=640;h.capture(out,"map-options-landscape",1536,709);h.capture(out,"map-options-portrait",720,1280);
   h.closeMapOptions113();h.customMapInfo=NativeMapInfo.parse(MapCatalog114Test.scenario(6,4,true,false));
   h.customWidth=h.customMapInfo.width;h.customHeight=h.customMapInfo.height;h.customStarts=h.customMapInfo.starts;h.customSetup.useMapSettings=true;
   h.customName="Raynor - 레이너의 임무";h.customTileset="Badlands";
   StringBuilder description=new StringBuilder("Raynor: This first line must remain readable. 레이너: 첫 번째 줄이 보여야 합니다.\n");
   for(int i=0;i<80;i++)description.append("Mission ").append(i+1).append(": Protect the workers and rebuild the command center. 부대를 지키고 본부를 재건하십시오.\n");
   description.append("Last instruction: Victory awaits. 마지막 지시: 승리를 향하여.");
   h.customDescription=description.toString();h.mapDetailsText=null;h.openMapDetails();h.capture(out,"map-details-long-korean-top",1536,709);
   MapDetailsLayout layout=new MapDetailsLayout(h.logicalWidth);String joined=String.join("",h.mapDetailsLines).replaceAll("\\s+","");
   check(joined.contains(h.customDescription.replaceAll("\\s+","")),"Wrapped description loses English/Korean words");
   for(String line:h.mapDetailsLines)check(h.glue.small.measure(line)<=layout.description.width(),"Description line exceeds text box");
   check(h.mapDetailsOffset==0&&h.mapDetailsLines.get(0).startsWith("Raynor:"),"Speaker/first description line missing");
   h.scrollMapDetails(Float.MAX_VALUE);check(h.mapDetailsOffset==h.mapDetailsMaxOffset(),"Description cannot reach bottom");
   h.capture(out,"map-details-long-korean-bottom",1536,709);
   check(h.mapDetailsLines.get(h.mapDetailsLines.size()-1).contains("승리를"),"Final Korean description words missing");
   check(h.mapDetailsLines.size()*h.mapDetailsLineHeight-h.mapDetailsOffset<=layout.description.height()+1,"Last description line extends past viewport");
   h.scrollMapDetails(-Float.MAX_VALUE);check(h.mapDetailsOffset==0,"Description cannot return to top");
   h.logicalWidth=960;h.capture(out,"map-details-long-wide",960,480);h.logicalWidth=640;h.capture(out,"map-details-long-portrait",720,1280);
   byte[] original=Files.readAllBytes(Paths.get(args[2]));h.customMapInfo=NativeMapInfo.parse(original);h.customWidth=h.customMapInfo.width;h.customHeight=h.customMapInfo.height;h.customStarts=h.customMapInfo.starts;
   h.customName=NativeArt.clean(h.customMapInfo.title);h.customDescription=NativeArt.clean(h.customMapInfo.description);h.mapThumbnail=new NativeMapPreview().create(original);h.mapDetailsText=null;h.openMapDetails();h.capture(out,"map-details-original-korean",1536,709);
   check(h.customName.codePoints().anyMatch(cp->cp>=0xac00&&cp<=0xd7a3),"Real EUD map title is not decoded as Korean");
   h.closeMapDetails();
   h.closeMapOptions113();h.page="nearby";h.openMapOptions113();check(h.modal.isEmpty(),"Active lobby exposes map deletion");
   System.out.println("RESULT {\"testedBuild\":114,\"passed\":true,\"checks\":"+checks+",\"captures\":"+captures.size()+",\"actualPopupCallbacks\":true,\"backgroundIndexingExecuted\":true,\"backgroundDeletionExecuted\":true}");
  }finally{try(java.util.stream.Stream<Path> paths=Files.walk(root.toPath())){paths.sorted(Comparator.reverseOrder()).forEach(p->{try{Files.delete(p);}catch(IOException ignored){}});}}
 }
}
