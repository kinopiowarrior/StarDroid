package org.openbw.androidtest;
import java.io.*;import java.nio.file.*;import java.util.*;
/** Executes production classification and persistent catalog; fixtures are not playable maps. */
public final class MapExpansion116Test {
 static int checks,fixtures;static byte[] unitData;static Path output;static List<String> manifest=new ArrayList<>();
 static void check(boolean b,String why){checks++;if(!b)throw new AssertionError(why);}
 static void w16(byte[] b,int p,int n){b[p]=(byte)n;b[p+1]=(byte)(n>>8);}
 static void w32(byte[] b,int p,int n){w16(b,p,n);w16(b,p+2,n>>16);}
 static byte[] join(byte[]... blocks)throws Exception{ByteArrayOutputStream out=new ByteArrayOutputStream();for(byte[] b:blocks)out.write(b);return out.toByteArray();}
 static byte[] section(String tag,byte[] b)throws Exception{byte[] h=new byte[8];System.arraycopy(tag.getBytes("US-ASCII"),0,h,0,4);w32(h,4,b.length);return join(h,b);}
 static byte[] word(int n){byte[] b=new byte[2];w16(b,0,n);return b;}
 static byte[] base(int version)throws Exception{return join(section("VER ",word(version)),section("DIM ",new byte[]{64,0,64,0}),section("ERA ",word(0)));}
 static byte[] unit(int type){byte[] u=new byte[36];w16(u,4,64);w16(u,6,64);w16(u,8,type);return u;}
 static byte[] trigger(int condition,int action,int unit){byte[] t=new byte[2400];t[2372]=1;t[15]=(byte)condition;w16(t,12,unit);t[346]=(byte)action;w16(t,344,unit);return t;}
 static void fixture(String name,byte[] b,int expected)throws Exception {
  int got=MapExpansion116.classify(b);check(got==expected,name+" expected="+expected+" actual="+got);
  String path=String.format(Locale.ROOT,"%04d-%s.chk",fixtures++,name);Files.write(output.resolve(path),b);manifest.add(expected+" "+path);
 }
 static void scenario(String name,String section,byte[] body,int expected)throws Exception{fixture(name,join(base(63),section(section,body)),expected);}
 static void scanners()throws Exception {
  for(int v:new int[]{59,63,64})fixture("version"+v,base(v),1);for(int v:new int[]{205,206})fixture("version"+v,base(v),2);
  fixture("unknown-version",base(123),0);fixture("missing-version",section("DIM ",new byte[]{64,0,64,0}),0);
  scenario("type-rawb","TYPE","RAWB".getBytes("US-ASCII"),2);scenario("type-raws","TYPE","RAWS".getBytes("US-ASCII"),1);
  for(int era=0;era<8;era++)scenario("era"+era,"ERA ",word(era),era>=5?2:1);
  fixture("version-last-wins-classic",join(base(205),section("VER ",word(63))),1);
  fixture("type-last-wins-classic",join(base(63),section("TYPE","RAWB".getBytes("US-ASCII")),section("TYPE","RAWS".getBytes("US-ASCII"))),1);
  fixture("era-last-wins-classic",join(base(63),section("ERA ",word(5)),section("ERA ",word(0))),1);
  check(unitData.length==19876,"Reference units.dat layout");
  Set<Integer> nontrainable=new HashSet<>(Arrays.asList(97,98,102,105));
  for(int type=0;type<228;type++)scenario("unit"+type,"UNIT",unit(type),unitData[unitData.length-684+type]!=0||nontrainable.contains(type)?2:1);
  byte[] outside=unit(63);w16(outside,4,65535);scenario("unit-outside-ignored","UNIT",outside,1);
  fixture("unit-sections-append",join(base(63),section("UNIT",unit(63)),section("UNIT",unit(0))),2);
  byte[] thing=new byte[10];w16(thing,0,63);w16(thing,2,64);w16(thing,4,64);scenario("thing-unit","THG2",thing,2);w16(thing,8,0x1000);scenario("thing-sprite-id-not-unit","THG2",thing,1);
  int[] actions={7,11,17,18,20,22,23,24,25,29,33,34,36,38,39,42,43,44,45,46,48,49,50,51,53};
  for(int action:actions){byte[] t=trigger(0,action,63);scenario("action"+action,"TRIG",t,2);t[348]=2;scenario("action-disabled"+action,"TRIG",t,1);}
  for(int action:new int[]{15,16,52})scenario("unrelated-action"+action,"TRIG",trigger(0,action,63),1);
  for(int condition:new int[]{2,3,5,6,7,8,15,16,17,18}){byte[] t=trigger(condition,0,63);scenario("condition"+condition,"TRIG",t,2);t[17]=2;scenario("condition-disabled"+condition,"TRIG",t,1);}
  byte[] t=trigger(15,45,63);w32(t,4,27);w32(t,336,27);scenario("memory-deaths-extended-player","TRIG",t,1);
  t=trigger(15,45,63);w16(t,18,0x4353);w16(t,350,0x4353);scenario("memory-deaths-mask","TRIG",t,1);
  t=trigger(2,11,63);t[2372]=0;scenario("unowned-trigger","TRIG",t,1);t[2372]=1;w32(t,2368,8);scenario("inactive-trigger","TRIG",t,1);
  t=trigger(0,5,63);scenario("briefing-show-portrait","MBRF",t,2);t[348]=2;scenario("briefing-disabled-portrait","MBRF",t,1);
  scenario("briefing-speech-slot-not-unit","MBRF",trigger(0,8,63),1);
  for(String tag:new String[]{"UNIx","TECx","UPGx"}){int n=tag.equals("UNIx")?228:tag.equals("TECx")?44:61,at=n==228?63:n==44?24:46;byte[] defaults=new byte[n];Arrays.fill(defaults,(byte)1);scenario(tag+"-defaults",tag,defaults,1);defaults[at]=0;scenario(tag+"-custom-bw",tag,defaults,2);}
  scenario("classic-unused-UNIS-slots","UNIS",new byte[228],1);
  byte[] availability=new byte[5700];Arrays.fill(availability,2736,2964,(byte)1);Arrays.fill(availability,2964,5700,(byte)1);scenario("default-unit-availability","PUNI",availability,1);availability[2964+63]=0;availability[63]=1;scenario("explicit-unit-availability","PUNI",availability,2);
  for(String tag:new String[]{"PTEx","PUPx"}){int n=tag.equals("PTEx")?44:61,at=n==44?24:46;byte[] b=new byte[38*n];Arrays.fill(b,24*n,25*n,(byte)1);Arrays.fill(b,26*n,38*n,(byte)1);scenario(tag+"-default-unresearched",tag,b,1);b[25*n+at]=1;scenario(tag+"-default-researched",tag,b,2);b[25*n+at]=0;b[26*n+at]=0;b[at]=1;scenario(tag+"-explicit-available",tag,b,2);}
  fixture("opaque-classic",join(base(63),new byte[]{1,2,3}),0);fixture("opaque-bw",join(base(205),new byte[]{1,2,3}),2);
  scenario("truncated-unit","UNIT",new byte[35],0);scenario("positive-unit-truncated-tail","UNIT",join(unit(63),new byte[1]),2);
  byte[] jump=new byte[8];w32(jump,4,-8);fixture("signed-cycle-classic",join(base(63),jump),0);fixture("signed-cycle-bw",join(base(205),jump),2);
  w32(jump,4,Integer.MAX_VALUE);fixture("oversized-section",join(base(63),jump),0);
  byte[] seed=join(base(63),section("UNIT",unit(63)),section("TRIG",trigger(15,45,63)));
  Random random=new Random(116);for(int i=0;i<200;i++){byte[] mutated=Arrays.copyOf(seed,random.nextInt(seed.length+1));for(int j=0;j<4&&mutated.length>0;j++)mutated[random.nextInt(mutated.length)]=(byte)random.nextInt(256);fixture("differential"+i,mutated,MapExpansion116.classify(mutated));}
 }
 static File install(File files,File cache,String name,byte[] bytes)throws Exception {
  List<NativeMaps.Staged> staged=NativeMaps.stage(new ByteArrayInputStream(bytes),name,cache);
  NativeMaps.Imported result=NativeMaps.importMaps(staged,files,NativeMapCatalog113.validator(map->Files.readAllBytes(map.toPath())),(d,t)->{});
  check(result.accepted==1&&result.rejected==0,"Fixture import failed "+result.failure);return result.first;
 }
 static void clearCache()throws Exception{java.lang.reflect.Field f=NativeMapCatalog113.class.getDeclaredField("cache");f.setAccessible(true);((Map<?,?>)f.get(null)).clear();}
 static void catalog(byte[] blood,byte[] poker,byte[] weave)throws Exception {
  fixture("actual-blood-bath",blood,1);fixture("actual-poker",poker,2);fixture("actual-weave",weave,2);
  Path temp=Files.createTempDirectory(output,"catalog-");File files=temp.resolve("files").toFile(),cache=temp.resolve("cache").toFile();files.mkdirs();cache.mkdirs();
  File classic=install(files,cache,"ClassicContent.scx",base(63)),bw=install(files,cache,"BWContent.scm",base(205));
  File actualBlood=install(files,cache,"Blood Bath.scm",blood),actualPoker=install(files,cache,"Poker.scx",poker),unknown=install(files,cache,"Unknown.scm",base(123));
  List<NativeMapCatalog113.Entry> entries=NativeMapCatalog113.entries(files);List<File> listed=NativeMapCatalog113.filter(entries,0,0,false);
  check(listed.size()==2&&listed.contains(classic)&&listed.contains(actualBlood),"Classic list must contain true Classic content only");
  check(!listed.contains(bw)&&!listed.contains(actualPoker)&&!listed.contains(unknown)&&!listed.contains(null),"Classic excludes BW, unknown and bundled Weave");
  check(NativeMapCatalog113.filter(entries,3,0,false).contains(actualBlood),"Blood Bath in Classic melee filter");
  check(NativeMapCatalog113.filter(entries,0,0,true).size()==6,"BW list includes all five imports and Weave");
  check(!NativeMapCatalog113.filter(entries,1,0,true).contains(actualPoker),"UMS excludes EUD Poker");
  check(NativeMapCatalog113.read(actualPoker).expansionRequirement116==2,"Metadata carries expansion classification");
  long added=NativeMapCatalog113.read(actualBlood).added;clearCache();check(NativeMapCatalog113.read(actualBlood).expansionRequirement116==1&&NativeMapCatalog113.read(actualBlood).added==added,"Process restart retains expansion/date");
  File sidecar=new File(classic.getParentFile(),classic.getName().replaceFirst("\\.scx$","")+".catalog113");
  try(DataOutputStream out=new DataOutputStream(new FileOutputStream(sidecar))){out.writeInt(0x4d433133);out.writeLong(classic.length());out.writeLong(classic.lastModified());out.writeLong(1234567);out.writeByte(43);out.writeInt(64);out.writeInt(64);out.writeInt(2);out.writeLong(114);}
  clearCache();check(!NativeMapCatalog113.read(classic).attempted&&NativeMapCatalog113.read(classic).added==1234567,"114 cache reindexes preserving added date");
  check(!NativeMapCatalog113.filter(NativeMapCatalog113.entries(files),0,0,false).contains(classic),"Unindexed legacy cache hidden from Classic until inspected");
  NativeMapCatalog113.index(NativeMapCatalog113.entries(files),map->Files.readAllBytes(map.toPath()),(d,n)->{});
  check(NativeMapCatalog113.read(classic).expansionRequirement116==1&&NativeMapCatalog113.read(classic).added==1234567,"Migrated cache is classified without date reset");
  MapExpansion116.require(1,false);MapExpansion116.require(2,true);MapExpansion116.require(0,true);
  for(int classification:new int[]{0,2})try{MapExpansion116.require(classification,false);throw new AssertionError("Classic admission accepted incompatible map");}catch(IOException expected){check(expected.getMessage().contains("Brood War"),"Actionable admission message");}
 }
 public static void main(String[] args)throws Exception {
  output=Paths.get(args[0]);Files.createDirectories(output);unitData=Files.readAllBytes(Paths.get(args[4]));scanners();catalog(Files.readAllBytes(Paths.get(args[1])),Files.readAllBytes(Paths.get(args[2])),Files.readAllBytes(Paths.get(args[3])));
  Files.write(output.resolve("manifest.txt"),manifest,java.nio.charset.StandardCharsets.UTF_8);
  System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"differentialFixtures\":"+fixtures+",\"bloodBathClassicListed\":true,\"pokerClassicHidden\":true,\"weaveClassicHidden\":true,\"broodWarIncludesAll\":true,\"cache114Migrated\":true}");
 }
}
