package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.nio.file.attribute.FileTime;
import java.security.*;
import java.util.*;
import java.util.zip.*;
import org.json.*;

/** Capability fixtures are synthetic; the supplied English pack and MPQ text are real. */
public final class LocalesRuntime149Test {
  static int checks;
  static void ok(boolean test,String message){checks++;if(!test)throw new AssertionError(message);}
  static void eq(Object actual,Object expected,String message){ok(Objects.equals(actual,expected),message+": "+actual+" != "+expected);}
  static File put(File root,String path,byte[] data)throws Exception {File f=new File(root,path);Files.createDirectories(f.toPath().getParent());Files.write(f.toPath(),data);return f;}
  static File text(File root,String path,String value)throws Exception{return put(root,path,value.getBytes(StandardCharsets.UTF_8));}
  static String sha(File f)throws Exception {MessageDigest digest=MessageDigest.getInstance("SHA-256");byte[] b=Files.readAllBytes(f.toPath());digest.update(b);StringBuilder out=new StringBuilder();for(byte x:digest.digest())out.append(String.format(Locale.ROOT,"%02x",x&255));return out.toString();}
  static byte[] table(String value,Charset charset){int n=228,start=2+n*2;byte[] string=value.getBytes(charset),out=new byte[start+(string.length+1)*n];out[0]=(byte)n;out[1]=(byte)(n>>8);for(int i=0;i<n;i++){int at=start+i*(string.length+1);out[2+i*2]=(byte)at;out[3+i*2]=(byte)(at>>8);System.arraycopy(string,0,out,at,string.length);}return out;}
  static File fixture(File root,String name)throws Exception{File p=new File(root,name);Files.createDirectories(p.toPath());return p;}
  static void locale(File pack,String code,String unit,String cancel)throws Exception {
    String tag=GameLocales149.tag(code),base="locales/"+tag+"/assets/";
    JSONArray stat=new JSONArray().put(new JSONObject().put("Key","STR_MARINE_GUN").put("Value",unit+" weapon"))
      .put(new JSONObject().put("Key","FIRST_UNIT_STRING-7").put("Value",unit+" worker"))
      .put(new JSONObject().put("Key","FIRST_UNIT_STRING").put("Value",unit+"\\u0000*\\u0000Ground Units"));
    text(pack,base+"rez/stat_txt.json",stat.toString());
    text(pack,base+"rez/rc3.json",new JSONArray().put(new JSONObject().put("Key","cancel-1").put("Value",cancel)).toString());
    text(pack,base+"rez/tintro_hd.txt","</BACKGROUND glue/a.dds>\n"+unit+" story\n</PAGE>\n");
    text(pack,base+"sound/terran/marine/tmawht00.wav","synthetic spoken sentinel "+code);
  }
  static void manifest(File pack,String preferredText,String preferredAudio,String...codes)throws Exception {
    JSONArray tags=new JSONArray();for(String code:codes)tags.put(GameLocales149.tag(code));
    text(pack,"locale-info149.json",new JSONObject().put("schema",149).put("preferredText",GameLocales149.tag(preferredText)).put("preferredAudio",GameLocales149.tag(preferredAudio))
      .put("textLocales",tags).put("audioLocales",tags).put("campaignLocales",tags).toString());
  }
  static void copyZip(File source,File target,boolean change)throws Exception {
    Files.createDirectories(target.toPath().getParent());boolean changed=false;
    try(ZipFile in=new ZipFile(source);ZipOutputStream out=new ZipOutputStream(new FileOutputStream(target))){
      Enumeration<? extends ZipEntry> entries=in.entries();
      while(entries.hasMoreElements()){
        ZipEntry old=entries.nextElement();byte[] data=NativeData.read(in.getInputStream(old),64*1024*1024);
        if(change&&!changed&&old.getName().startsWith("blocks/")&&data.length>0){data[data.length-1]^=1;changed=true;}
        ZipEntry e=new ZipEntry(old.getName());e.setTime(0);e.setMethod(ZipEntry.STORED);e.setSize(data.length);CRC32 crc=new CRC32();crc.update(data);e.setCrc(crc.getValue());out.putNextEntry(e);out.write(data);out.closeEntry();
      }
    }
    ok(!change||changed,"Cache collision fixture changes a payload");
  }
  public static void main(String[] args)throws Exception {
    File out=new File(args[0]),owned=new File(args[1]),game=fixture(out,"game");
    NativeBridge.defaultTable=Files.readAllBytes(Paths.get(args[2]));
    PortText.load(new FileInputStream(args[3]));StockText143.load(new FileInputStream(args[4]));
    text(game,"mpq/STARDAT.MPQ",String.join("",Collections.nCopies(40,"x")));
    GameLocales149.Selection absent=GameLocales149.inspect(fixture(out,"empty"),null);
    eq(absent.mediaCodes().length,0,"Fresh app has no installed voices");eq(absent.textCodes().length,9,"App translations work without game data");
    GameLocales149.Selection real=GameLocales149.inspect(game,owned);
    eq(Arrays.toString(real.mediaCodes()),"[en]","Owned English data does not advertise shared Russian/German layouts");
    GameLocales149.configure(game,owned,"ru","en");PortText.select("ru");
    eq(GameLocales149.textCode(),"ru","Bundled Russian text remains selected without Russian voicepack");
    eq(GameLocales149.mediaCode(),"en","English campaign independent of Russian UI");
    ok(!StockText143.unit(0,"x").equals("Terran Marine"),"English assets do not override bundled Russian unit label");

    String[] codes={"en","ru","de","es","es-MX","fr","it","pl","pt-BR","zh","zh-TW","ko","ja"};
    String[] names={"Marine","Морпех","Marinesoldat","Soldado","Soldado latino","Soldat","Fante","Marines","Fuzileiro","陆战队员","陸戰隊員","해병","海兵隊員"};
    for(int i=0;i<codes.length;i++) {
      File pack=fixture(out,"isolated-"+GameLocales149.tag(codes[i]));locale(pack,codes[i],names[i],names[i]+" cancel");manifest(pack,codes[i],codes[i],codes[i]);
      GameLocales149.Selection s=GameLocales149.configure(game,pack,"auto","auto");PortText.select(s.resolveText("auto"));
      eq(GameLocales149.textCode(),codes[i],"Auto text follows active metadata "+codes[i]);
      eq(GameLocales149.mediaCode(),codes[i],"Auto voices follow active metadata "+codes[i]);
      eq(StockText143.unit(0,"bad"),names[i],"Keyed unit names, no English JSON "+codes[i]);
      eq(StockText143.unit(7,"bad"),names[i]+" worker","Reordered JSON stable unit ID "+codes[i]);
      eq(StockText143.known("Gauss Rifle"),names[i]+" weapon","Keyed weapon name "+codes[i]);
      eq(PortText.known("Cancel"),names[i]+" cancel","Imported menu without English JSON "+codes[i]);
      eq(PortText.text("Cancel"),names[i]+" cancel","App fallback does not hide selected imported menu "+codes[i]);
      ok(GameLocales149.mediaFile("sound/terran/marine/tmawht00.wav").toPath().startsWith(pack.toPath()),"Installed voices "+codes[i]);
      eq(GameLocales149.code(GameLocales149.tag(codes[i])),codes[i],"Tag round trip "+codes[i]);
    }
    File both=fixture(out,"both");locale(both,"en","Marine","Cancel");locale(both,"ru","Морпех","Отмена");manifest(both,"ru","en","en","ru");
    GameLocales149.Selection s=GameLocales149.configure(game,both,"auto","auto");PortText.select(s.resolveText("auto"));
    eq(GameLocales149.textCode(),"ru","Independent automatic text tag");eq(GameLocales149.mediaCode(),"en","Independent automatic audio tag");
    GameLocales149.configure(game,both,"en","ru");PortText.select("en");eq(StockText143.unit(0,""),"Marine","English text with Russian audio");
    ok(GameLocales149.mediaFile("sound/terran/marine/tmawht00.wav").getPath().contains("ruru"),"Russian voice route with English UI");
    text(both,"locales/enus/assets/sd/smk/test.webm","English fallback");
    ok(GameLocales149.mediaFile("sd/smk/test.webm").getPath().contains("enus"),"Missing selected asset falls back English per file");
    text(both,"locales/ruru/assets/smk/test.webm","Russian modern movie");
    ok(GameLocales149.mediaFile("sd/smk/test.webm").getPath().contains("ruru"),"Requested modern movie precedes fallback SD movie");
    Files.delete(new File(both,"locales/ruru/assets/smk/test.webm").toPath());
    text(both,"locales/ruru/assets/hd2/smk/test.webm","Russian HD movie");
    ok(GameLocales149.mediaFile("smk/test.webm").getPath().contains("ruru"),"Requested HD movie precedes fallback SD movie");
    text(both,"locales/ruru/assets/rez/rc3.json","malformed selected menu");
    GameLocales149.configure(game,both,"ru","ru");eq(GameLocales149.installedText("Cancel"),"Cancel","Malformed selected menu falls back per file");
    eq(GameLocales149.mediaFile("../escape"),null,"Traversal rejected");eq(GameLocales149.mediaFile("/etc/passwd"),null,"Absolute path rejected");
    GameLocales149.configure(game,both,"ja","ja");PortText.select("ja");eq(GameLocales149.mediaCode(),"en","Unavailable explicit media falls back English");eq(GameLocales149.textCode(),"ja","Bundled app language remains independent");
    File noneEnglish=fixture(out,"no-english"),noCore=fixture(out,"no-core");locale(noneEnglish,"pl","Polski Marine","Anuluj");manifest(noneEnglish,"pl","pl","pl");
    s=GameLocales149.configure(noCore,noneEnglish,"es-MX","ru");eq(s.resolveMedia("ru"),"pl","Without English choose actual available locale");
    File layouts=fixture(out,"layouts-only");text(layouts,"locales/ruru/assets/rez/options.ui.json","{}");text(layouts,"locales/ruru/assets/sound/misc/button.wav","shared");
    eq(GameLocales149.inspect(noCore,layouts).mediaCodes().length,0,"Shared effects do not imply voice availability");
    eq(GameLocales149.inspect(noCore,layouts).textCodes().length,9,"Shared layout does not imply new content language");
    File tblOnly=fixture(out,"tbl-only");put(tblOnly,"locales/plpl/assets/sd/rez/stat_txt.tbl",table("Żołnierz",Charset.forName("windows-1250")));
    s=GameLocales149.configure(noCore,tblOnly,"pl","auto");PortText.select(s.resolveText("pl"));
    ok(Arrays.asList(s.textCodes()).contains("pl"),"TBL-only language advertised");eq(StockText143.unit(0,"bad"),"Żołnierz","TBL-only installed localized unit text");

    byte[] russian=table("Морпех Призрак Трутень Зерг",StandardCharsets.UTF_8),legacy=table("Морпех Призрак Трутень Зерг",GameLanguage.RUSSIAN);
    eq(GameLanguage.detect(russian),"ru","Russian UTF-8 archive detection");eq(GameLanguage.detect(legacy),"ru","Russian CP1251 archive detection");
    GameLanguage.selectDataTable149(russian);eq(GameLanguage.glyphCode('Я'),-1,"UTF-8 text does not imply CP1251 FONT slots");
    GameLanguage.selectDataTable149(legacy);ok(GameLanguage.glyphCode('Я')>=128,"Original Russian font mapping retained");
    for(String c:new String[]{"ko","ja","zh","zh-TW"})ok(GameLanguage.charsetFor116(c)!=null,"Legacy charset supported "+c);

    File bound=fixture(out,"bound");locale(bound,"ru","Морпех","Отмена");manifest(bound,"ru","ru","ru");
    String mission=CampaignData.filename("terran01");File original=text(game,mission,"original campaign bytes");
    File translated=text(bound,"locales/ruru/game/"+mission,"validated localized overlay");text(bound,"locales/ruru/game/"+mission+".base-sha256",sha(original));text(bound,"locales/ruru/game/"+mission+".text-language149","ru");
    GameLocales149.configure(game,bound,"en","ru");eq(GameLocales149.campaignSource(game,mission),translated,"Validated bound campaign selected");eq(GameLocales149.campaignCode(),"ru","Selected campaign encoding");
    text(bound,"locales/ruru/game/"+mission+".text-language149","base");
    eq(GameLocales149.campaignSource(game,mission),translated,"Audio-only campaign bundle selected");eq(GameLocales149.campaignCode(),"en","Audio-only bundle preserves base text encoding");
    put(bound,"locales/ruru/assets/rez/tintro.txt","Русское вступление".getBytes(GameLanguage.RUSSIAN));
    eq(GameLocales149.mediaText("rez/tintro.txt",262144),"Русское вступление","Classic CP1251 story uses file locale despite English base campaign");
    text(game,mission,"user edited campaign content");eq(GameLocales149.campaignSource(game,mission),original,"Edited root campaign preserved");eq(GameLocales149.campaignCode(),"en","Fallback campaign encoding tracks actual source");
    Files.delete(Paths.get(translated+".base-sha256"));eq(GameLocales149.campaignSource(game,mission),original,"Unbound locale mission rejected");

    File a=new File(out,"cache-source-a/"+mission),b=new File(out,"cache-source-b/"+mission);copyZip(new File(args[5]),a,false);copyZip(new File(args[5]),b,true);
    FileTime same=FileTime.fromMillis(1700000000000L);Files.setLastModifiedTime(a.toPath(),same);Files.setLastModifiedTime(b.toPath(),same);eq(a.length(),b.length(),"Equal length collision fixture");
    File cache=fixture(out,"cache");File first=NativeData.prepare(a,cache,"mission");String firstHash=sha(first);
    File second=NativeData.prepare(b,cache,"mission");ok(!firstHash.equals(sha(second)),"Same name/size/time different locale paths invalidate MPQ cache");
    GameLocales149.clear();eq(GameLocales149.installedText("Cancel"),null,"Language cache cleanup");
    System.out.println("RESULT "+new JSONObject().put("passed",true).put("checks",checks).put("fixtureLocales",codes.length).put("ownedLocales",new JSONArray(real.mediaCodes())).put("scope","Production Java routing; synthetic locale capability/text fixtures and real owned English data"));
  }
}
