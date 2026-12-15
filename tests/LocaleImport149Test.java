package org.openbw.androidtest;
import java.io.*;import java.nio.file.*;import java.nio.charset.StandardCharsets;import java.util.*;import java.util.zip.*;import org.json.*;
public final class LocaleImport149Test {
 static {System.loadLibrary("localeimport149");}
 static native byte[] asset(String archive,String name)throws IOException;
 static int checks=0;
 static void need(boolean v,String why){checks++;if(!v)throw new AssertionError(why);}
 static byte[] bytes(File f)throws IOException{return Files.readAllBytes(f.toPath());}
 static Map<String,byte[]> sections(byte[] b)throws IOException{Map<String,byte[]> result=new LinkedHashMap<>();for(int p=0;p<b.length;){need(p+8<=b.length,"section header");int n=(int)NativeData.u32(b,p+4);need(n>=0&&n<=b.length-p-8,"section length");result.put(new String(b,p,4,StandardCharsets.ISO_8859_1),Arrays.copyOfRange(b,p+8,p+8+n));p+=8+n;}return result;}
 static void preserved(byte[] base,byte[] result)throws Exception{Map<String,byte[]> a=sections(base),b=sections(result);for(String tag:a.keySet())if(!Arrays.asList("STR ","STRx","MBRF","ENCD").contains(tag))need(Arrays.equals(a.get(tag),b.get(tag)),"Gameplay changed "+tag);}
 static String sha(File f)throws Exception{java.security.MessageDigest d=java.security.MessageDigest.getInstance("SHA-256");try(InputStream in=new FileInputStream(f)){byte[] b=new byte[65536];for(int n;(n=in.read(b))!=-1;)d.update(b,0,n);}StringBuilder s=new StringBuilder();for(byte x:d.digest())s.append(String.format(Locale.ROOT,"%02x",x&255));return s.toString();}
 static void duplicate(File from,File to)throws IOException{if(from.isDirectory()){to.mkdirs();for(File f:Objects.requireNonNull(from.listFiles()))duplicate(f,new File(to,f.getName()));}else{to.getParentFile().mkdirs();if(from.getName().endsWith(".bin"))Files.copy(from.toPath(),to.toPath());else Files.createLink(to.toPath(),from.toPath());}}
 static void originalBundles(File sc,File bw,File game,GameContent.Names names)throws Exception{game.mkdirs();for(Object[] r:CampaignCatalog.ALL){int code=(Integer)r[0];String id=CampaignCatalog.id(code);List<String> paths=names.forMission(id);try(FileInputStream in=new FileInputStream(CampaignCatalog.expansion(code)?bw:sc);FileOutputStream out=new FileOutputStream(new File(game,CampaignData.filename(id)))){MissionBundle.export(in.getChannel(),paths,paths.get(0),out,s->{});}need(id.equals(CampaignData.validate(new File(game,CampaignData.filename(id)))),"Original campaign export");}}
 static byte[] translated(byte[] base,String text)throws Exception{
  Map<String,byte[]> parts=sections(base);byte[] str=parts.get("STR ");need(str!=null,"legacy text fixture");int count=(str[0]&255)|((str[1]&255)<<8);int index=(parts.get("SPRP")[0]&255)|((parts.get("SPRP")[1]&255)<<8);List<byte[]> values=new ArrayList<>();int length=4+count*4;
  for(int i=1;i<=count;i++){int at=(str[i*2]&255)|((str[i*2+1]&255)<<8),end=at;while(end<str.length&&str[end]!=0)end++;byte[] value=i==index?text.getBytes(StandardCharsets.UTF_8):Arrays.copyOfRange(str,at,end);values.add(value);length+=value.length+1;}
  byte[] wide=new byte[length];put(wide,0,count);int offset=4+count*4;for(int i=0;i<count;i++){put(wide,4+i*4,offset);System.arraycopy(values.get(i),0,wide,offset,values.get(i).length);offset+=values.get(i).length+1;}
  parts.remove("STR ");parts.put("STRx",wide);return join(parts);
 }
 static void put(byte[] b,int at,int v){for(int k=0;k<4;k++)b[at+k]=(byte)(v>>>(8*k));}
 static byte[] join(Map<String,byte[]> parts)throws IOException{ByteArrayOutputStream out=new ByteArrayOutputStream();for(Map.Entry<String,byte[]> e:parts.entrySet()){out.write(e.getKey().getBytes(StandardCharsets.ISO_8859_1));byte[] size=new byte[4];put(size,0,e.getValue().length);out.write(size);out.write(e.getValue());}return out.toByteArray();}
 static byte[] wav(){byte[] b=new byte[48];System.arraycopy("RIFF".getBytes(StandardCharsets.US_ASCII),0,b,0,4);put(b,4,40);System.arraycopy("WAVEfmt ".getBytes(StandardCharsets.US_ASCII),0,b,8,8);put(b,16,16);b[20]=1;b[22]=1;put(b,24,22050);put(b,28,44100);b[32]=2;b[34]=16;System.arraycopy("data".getBytes(StandardCharsets.US_ASCII),0,b,36,4);put(b,40,4);b[44]=42;b[46]=64;return b;}
 static void write(File root,String path,byte[] b)throws IOException{File f=new File(root,path);f.getParentFile().mkdirs();Files.write(f.toPath(),b);}
 static int localeBundles(File generation,File baseGame,File cache,GameContent.Names names,File baselineSource)throws Exception{
  int count=0;for(Object[] row:CampaignCatalog.ALL){int code=(Integer)row[0];String id=CampaignCatalog.id(code),file=CampaignData.filename(id);File local=new File(generation,"locales/enus/game/"+file);need(local.isFile(),"Missing localized campaign "+id);File base=new File(baselineSource,"classic/"+names.forMission(id).get(0).replace('\\','/'));byte[] original=bytes(base),translated=asset(NativeData.prepare(local,cache,"local").getPath(),names.forMission(id).get(0));preserved(original,translated);Map<String,byte[]> actualText=sections(translated),expectedText=sections(bytes(new File(generation,"locales/enus/assets/"+names.forMission(id).get(0).replace('\\','/'))));for(String textTag:new String[]{"STR ","STRx","MBRF","ENCD"})need(Arrays.equals(actualText.get(textTag),expectedText.get(textTag)),"Localized section not selected "+id+" "+textTag);need(new String(bytes(new File(local.getPath()+".text-language149")),StandardCharsets.US_ASCII).trim().equals("enus"),"Actual locale did not translate "+id);need(new String(bytes(new File(local.getPath()+".base-sha256")),StandardCharsets.US_ASCII).trim().equals(sha(new File(baseGame,file))),"Unbound baseline "+id);count++;}return count;
 }
 public static void main(String[] args)throws Exception{
  File source=new File(args[0]),work=new File(args[1]),missions=new File(args[2]);work.mkdirs();GameContent.Names names=id->Files.readAllLines(new File(missions,id+"-files.txt").toPath());
  // Actual original-media import exercises the existing-install path against native MPQ decoding.
  File original=new File(work,"original/game");originalBundles(new File(args[3]),new File(args[4]),original,names);
  File generation=new File(work,"original/generation");duplicate(new File(source,"classic"),new File(generation,"classic"));duplicate(new File(source,"locales"),new File(generation,"locales"));
  Map<String,String> before=new TreeMap<>();for(File f:Objects.requireNonNull(original.listFiles()))before.put(f.getName(),sha(f));
  RemasteredLocales149.prepare(generation,original,null,names,(m,d,t)->true);
  int actual=localeBundles(generation,original,new File(work,"cache"),names,generation);
  for(File f:Objects.requireNonNull(original.listFiles()))need(before.get(f.getName()).equals(sha(f)),"Original campaign changed");
  File first=new File(generation,"locales/enus/game/StarDroid-Terran01.zip");File mpq=NativeData.prepare(first,new File(work,"cache"),"voice");
  byte[] speech=asset(mpq.getPath(),"campaign\\terran\\terran01\\staredit\\wav\\t1b00tad.wav");need(Arrays.equals(speech,bytes(new File(source,"locales/enus/assets/campaign/terran/terran01/staredit/wav/t1b00tad.ogg"))),"Embedded localized Ogg not selected");
  // Language fixtures are explicit synthetic text/audio, exercising the same converter for every supported tag.
  File synthetic=new File(work,"synthetic"),synGame=new File(synthetic,"game"),synGen=new File(synthetic,"generation");synGame.mkdirs();
  Files.copy(new File(original,"StarDroid-Terran01.zip").toPath(),new File(synGame,"StarDroid-Terran01.zip").toPath());
  String chk="campaign/terran/terran01/staredit/scenario.chk",voice="campaign/terran/terran01/staredit/wav/t1b00tad.wav";
  byte[] base=bytes(new File(source,"classic/"+chk));write(synGen,"classic/"+chk,base);byte[] audio=wav();
  String[] translations={"English","한국어","Deutsch","Español","Español México","Français","Italiano","Polski","Português","Русский","日本語","简体中文","繁體中文"};int at=0;
  for(String tag:RemasteredLocales149.TAGS){File assets=new File(synGen,"locales/"+tag+"/assets");write(assets,"rez/stat_txt.json","[]".getBytes(StandardCharsets.UTF_8));write(assets,chk,translated(base,translations[at++]));write(assets,voice,audio);}
  RemasteredLocales149.prepare(synGen,synGame,null,names,(m,d,t)->true);int languages=0;
  for(String tag:RemasteredLocales149.TAGS){File local=new File(synGen,"locales/"+tag+"/game/StarDroid-Terran01.zip");need(local.isFile(),"Missing language "+tag);File prepared=NativeData.prepare(local,new File(work,"synthetic-cache"),"localized");byte[] decoded=asset(prepared.getPath(),chk);preserved(base,decoded);need(Arrays.equals(sections(decoded).get("STRx"),sections(bytes(new File(synGen,"locales/"+tag+"/assets/"+chk))).get("STRx")),"UTF8 text bytes "+tag);need(Arrays.equals(audio,asset(prepared.getPath(),"campaign\\terran\\terran01\\staredit\\wav\\t1b00tad.wav")),"Localized speech bytes "+tag);need(new String(bytes(new File(local.getPath()+".text-language149")),StandardCharsets.US_ASCII).trim().equals(tag),"Wrong text encoding tag");languages++;}
  // An audio-only pack must keep campaign text but replace embedded English speech.
  File ru=new File(synGen,"locales/ruru");Files.delete(new File(ru,"assets/"+chk).toPath());Hd2SpritePack.removeGeneration(new File(ru,"game"));
  RemasteredLocales149.prepare(synGen,synGame,null,names,(m,d,t)->true);
  File audioOnly=new File(ru,"game/StarDroid-Terran01.zip"),audioMap=NativeData.prepare(audioOnly,new File(work,"synthetic-cache"),"audio-only");need(Arrays.equals(base,asset(audioMap.getPath(),chk)),"Audio-only changed text/gameplay");need(new String(bytes(new File(audioOnly.getPath()+".text-language149")),StandardCharsets.US_ASCII).trim().equals("base"),"Audio-only charset");
  // Changed string IDs, filenames and broken map bounds must never replace gameplay.
  Map<String,byte[]> corrupt=sections(translated(base,"Русский"));byte[] sprp=corrupt.get("SPRP");sprp[0]^=1;need(RemasteredLocales149.overlay(base,join(corrupt))==null,"Reference mismatch accepted");
  byte[] bad=Arrays.copyOf(base,base.length-1);try{RemasteredLocales149.overlay(base,bad);throw new AssertionError("Truncated CHK accepted");}catch(IOException expected){checks++;}
  // A user's edited scenario is preserved and is not replaced by a language overlay.
  File edited=new File(work,"edited"),editedGame=new File(edited,"game"),editedGen=new File(edited,"generation");editedGame.mkdirs();duplicate(new File(synGen,"classic"),new File(editedGen,"classic"));duplicate(new File(synGen,"locales/ruru/assets"),new File(editedGen,"locales/ruru/assets"));
  Map<String,byte[]> parts=sections(base);parts.get("UNIT")[0]^=1;File altered=new File(edited,"changed.chk");Files.write(altered.toPath(),join(parts));TreeMap<String,File> files=new TreeMap<>();files.put(chk,altered);File editArchive=new File(edited,"edited.mpq");InstallationArchive140.write(editArchive,files,(m,d,t)->true);
  try(FileInputStream in=new FileInputStream(editArchive);FileOutputStream out=new FileOutputStream(new File(editedGame,"StarDroid-Terran01.zip"))){List<String> paths=names.forMission("terran01");MissionBundle.export(in.getChannel(),paths,paths.get(0),out,s->{});}
  RemasteredLocales149.prepare(editedGen,editedGame,null,names,(m,d,t)->true);need(!new File(editedGen,"locales/ruru/game/StarDroid-Terran01.zip").exists(),"Edited campaign replaced");
  // Exercise the actual fresh installation transaction, including locale bundles
  // remaining bound after commit and temporary Classic extraction removal.
  File fresh=new File(work,"fresh/generation"),freshGame=new File(work,"fresh/game");freshGame.mkdirs();
  duplicate(new File(source,"classic"),new File(fresh,"classic"));duplicate(new File(source,"locales/enus"),new File(fresh,"locales/enus"));
  try(RemasteredPack.Prepared transaction=RemasteredClassic140.prepare(fresh,freshGame,names,(m,d,t)->true)){transaction.commit();}
  need(!new File(fresh,"classic").exists(),"Fresh conversion retained temporary Classic data");
  int freshCount=localeBundles(fresh,freshGame,new File(work,"fresh/cache"),names,source);
  for(String core:new String[]{"STARDAT.MPQ","BROODAT.MPQ","patch_rt.mpq"})need(new File(freshGame,"mpq/"+core).length()>1000000,"Fresh core not installed");
  System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"originalCampaigns\":"+actual+",\"freshCampaigns\":"+freshCount+",\"syntheticLocales\":"+languages+",\"audioOnly\":true,\"editedPreserved\":true}");
 }
}
