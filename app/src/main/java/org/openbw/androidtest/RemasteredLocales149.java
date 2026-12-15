package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;

/** Optional language presentation stays in its generation, outside gameplay archives. */
final class RemasteredLocales149 {
  static final Set<String> TAGS = Collections.unmodifiableSet(new LinkedHashSet<>(Arrays.asList(
      "enus", "kokr", "dede", "eses", "esmx", "frfr", "itit", "plpl", "ptbr", "ruru", "jajp", "zhcn", "zhtw")));

  static boolean localizedAsset(String name) {
    if (name == null || !name.startsWith("locales/") || name.length() <= 20 || !name.substring(12,20).equals("/assets/") || !TAGS.contains(name.substring(8,12))) return false;
    String tail=name.substring(20);
    if (tail.startsWith("sd/")) tail=tail.substring(3); else if(tail.startsWith("hd2/")) tail=tail.substring(4);
    if(tail.startsWith("rez/"))return suffix(tail,".txt",".json",".tbl");
    if(tail.startsWith("campaign/"))return suffix(tail,".chk",".wav",".ogg");
    if(tail.startsWith("sound/"))return suffix(tail,".wav",".ogg");
    if(tail.startsWith("smk/"))return suffix(tail,".webm",".srt");
    if(tail.startsWith("interstitials/"))return suffix(tail,".webm",".wav",".ogg");
    if(tail.startsWith("font/"))return suffix(tail,".fnt",".dds",".ttf",".otf",".krf");
    if(tail.startsWith("glue/"))return suffix(tail,".webm",".dds");
    return false;
  }
  private static boolean suffix(String s,String... choices){for(String choice:choices)if(s.endsWith(choice))return true;return false;}

  private static final class Section {
    final String tag; final int start,offset,length;
    Section(String tag,int start,int length){this.tag=tag;this.start=start;this.offset=start+8;this.length=length;}
  }
  private static LinkedHashMap<String,Section> sections(byte[] chk)throws IOException{
    if(chk==null || chk.length<8 || chk.length>(16<<20))throw new IOException("Invalid localized campaign map.");
    LinkedHashMap<String,Section> result=new LinkedHashMap<>(); int at=0,count=0;
    while(at<chk.length){
      if(++count>4096 || chk.length-at<8)throw new IOException("Invalid localized map sections.");
      long length=NativeData.u32(chk,at+4); if(length>chk.length-at-8)throw new IOException("Invalid localized map section length.");
      String tag=new String(chk,at,4,StandardCharsets.ISO_8859_1);
      if(result.put(tag,new Section(tag,at,(int)length))!=null)throw new IOException("Repeated localized map sections are not supported.");
      at+=8+(int)length;
    }
    return result;
  }
  private static byte[] value(byte[] bytes,Section section){return section==null?null:Arrays.copyOfRange(bytes,section.offset,section.offset+section.length);}
  private static byte[] part(byte[] bytes,Section section,int start,int length)throws IOException{
    if(section==null)return null;
    if(start<0 || length<0 || start>section.length-length)throw new IOException("Invalid campaign string references.");
    return Arrays.copyOfRange(bytes,section.offset+start,section.offset+start+length);
  }
  private static byte[] references(byte[] bytes,Section section)throws IOException{
    if(section==null)return null;
    ByteArrayOutputStream out=new ByteArrayOutputStream();
    switch(section.tag){
      case "TRIG":
        if(section.length%2400!=0)throw new IOException("Invalid campaign triggers.");
        for(int base=section.offset;base<section.offset+section.length;base+=2400)
          for(int action=base+320;action<base+320+64*32;action+=32){
            int type=bytes[action+26]&255;
            if(type!=0 && type!=47 && (NativeData.u32(bytes,action+4)!=0 || NativeData.u32(bytes,action+8)!=0)){
              out.write(type);out.write(bytes,action+4,8);
            }
          }
        return out.toByteArray();
      case "FORC": return part(bytes,section,8,8);
      case "MRGN":
        if(section.length%20!=0)throw new IOException("Invalid campaign locations.");
        for(int at=section.offset;at<section.offset+section.length;at+=20)out.write(bytes,at+16,2);
        return out.toByteArray();
      case "UNIS":case "UNIx":return part(bytes,section,3192,456);
      default:return value(bytes,section);
    }
  }
  private static void validStrings(byte[] bytes,Section strings,boolean wide)throws IOException{
    if(strings==null)throw new IOException("Localized campaign text is missing.");
    int word=wide?4:2;
    if(strings.length<word)throw new IOException("Invalid localized campaign strings.");
    long count=wide?NativeData.u32(bytes,strings.offset):u16(bytes,strings.offset);
    if(count<1 || count>65535 || word*(count+1)>strings.length)throw new IOException("Invalid localized campaign string table.");
    for(int i=1;i<=count;i++){
      long offset=wide?NativeData.u32(bytes,strings.offset+i*word):u16(bytes,strings.offset+i*word);
      if(offset==0)continue;
      if(offset<word*(count+1) || offset>=strings.length)throw new IOException("Invalid localized campaign string offset.");
      int p=strings.offset+(int)offset,end=strings.offset+strings.length;
      while(p<end&&bytes[p]!=0)p++;
      if(p==end)throw new IOException("Unterminated localized campaign string.");
    }
  }
  private static int u16(byte[] b,int at){return(b[at]&255)|((b[at+1]&255)<<8);}
  private static byte[] stringAt(byte[] bytes,Section table,boolean wide,int index){
    int word=wide?4:2;long count=wide?NativeData.u32(bytes,table.offset):u16(bytes,table.offset);
    if(index<1||index>count)return null;
    int offset=wide?(int)NativeData.u32(bytes,table.offset+index*word):u16(bytes,table.offset+index*word);
    if(offset==0)return new byte[0];int at=table.offset+offset,end=at;while(end<table.offset+table.length&&bytes[end]!=0)end++;
    return Arrays.copyOfRange(bytes,at,end);
  }

  /** Return null rather than transplanting text whose numeric references changed.
   * Only presentation sections change: terrain, units, triggers, rules and AI are
   * copied byte-for-byte from the original installed campaign. */
  static byte[] overlay(byte[] baseline,byte[] localized)throws IOException{
    LinkedHashMap<String,Section> base=sections(baseline),local=sections(localized);
    for(String tag:new String[]{"SPRP","FORC","MRGN","UNIS","UNIx","TRIG"})
      if(!Arrays.equals(references(baseline,base.get(tag)),references(localized,local.get(tag))))return null;
    Section strings=local.get("STRx");boolean wide=strings!=null;
    if(strings==null)strings=local.get("STR ");
    validStrings(localized,strings,wide);
    Section oldStrings=base.get("STRx");boolean oldWide=oldStrings!=null;if(oldStrings==null)oldStrings=base.get("STR ");
    validStrings(baseline,oldStrings,oldWide);
    int count=oldWide?(int)NativeData.u32(baseline,oldStrings.offset):u16(baseline,oldStrings.offset);
    for(int i=1;i<=count;i++){
      byte[] old=stringAt(baseline,oldStrings,oldWide,i);if(old==null)continue;
      String path=new String(old,StandardCharsets.ISO_8859_1).toLowerCase(Locale.ROOT);
      // WAV lists in newer maps may add duplicate indices. The original map's
      // filenames and their existing IDs must still resolve to identical bytes.
      if(suffix(path,".wav",".ogg",".chk",".scm",".scx")&&!Arrays.equals(old,stringAt(localized,strings,wide,i)))return null;
    }
    Section briefing=local.get("MBRF");
    if(briefing!=null && briefing.length%2400!=0)throw new IOException("Invalid localized campaign briefing.");
    ByteArrayOutputStream out=new ByteArrayOutputStream(baseline.length+strings.length);
    for(Section section:base.values())if(!section.tag.equals("STR ")&&!section.tag.equals("STRx")&&!section.tag.equals("ENCD")&&!(section.tag.equals("MBRF")&&briefing!=null))
      out.write(baseline,section.start,section.length+8);
    out.write(localized,strings.start,strings.length+8);
    if(briefing!=null)out.write(localized,briefing.start,briefing.length+8);
    Section encoding=local.get("ENCD");if(encoding!=null)out.write(localized,encoding.start,encoding.length+8);
    return out.toByteArray();
  }

  private static String sha(File file)throws IOException{
    try{MessageDigest digest=MessageDigest.getInstance("SHA-256");try(InputStream in=new FileInputStream(file)){byte[] b=new byte[65536];for(int n;(n=in.read(b))!=-1;)digest.update(b,0,n);}
      StringBuilder s=new StringBuilder();for(byte b:digest.digest())s.append(String.format(Locale.ROOT,"%02x",b&255));return s.toString();
    }catch(java.security.NoSuchAlgorithmException e){throw new AssertionError(e);}
  }
  // Existing imported missions may come from a different stock translation.
  // Match their exact bytes to installed source material before binding another
  // locale to them. A custom edit, even a text-only edit, stays untouched.
  private static boolean sameStockMission(File generation,String path,byte[] stock,byte[] installed)throws IOException {
    if(Arrays.equals(stock,installed))return true;
    for(String tag:TAGS){
      File source=localized(new File(generation,"locales/"+tag+"/assets"),path);
      if(source!=null&&source.length()==installed.length&&Arrays.equals(Files.readAllBytes(source.toPath()),installed))
        return true;
    }
    return false;
  }

  private static File localized(File assets,String path){
    File modern=new File(assets,path);if(modern.isFile()&&modern.length()>0)return modern;
    File sd=new File(assets,"sd/"+path);if(sd.isFile()&&sd.length()>0)return sd;
    File hd=new File(assets,"hd2/"+path);return hd.isFile()&&hd.length()>0?hd:null;
  }
  private static File speech(File assets,String path){
    String ogg=path.endsWith(".wav")?path.substring(0,path.length()-4)+".ogg":path;
    for(String prefix:new String[]{"sd/","","hd2/"})
      for(String tail:new String[]{path,ogg}) {
        File f=LocaleAvailability150.file(assets,prefix+tail);
        if(LocaleAvailability150.audio(f))return f;
      }
    return null;
  }
  private static boolean speechPack(File assets){
    for(String marker:new String[]{"sound/terran/marine/tmawht00.wav","sound/terran/marine/tmayes00.wav","sound/terran/marine/tmapss00.wav",
        "campaign/terran/terran01/staredit/wav/t1b00tad.wav","campaign/terran/terran01/staredit/wav/t1b01udu.wav",
        "campaign/expterran/terran01/staredit/wav/t1b00tad.wav","campaign/expterran/terran01/staredit/wav/t1b01gal.wav"})if(speech(assets,marker)!=null)return true;
    return false;
  }
  /** Give the isolated map reader its expected name in a disposable one-entry
   * cache. MPQ payload encryption uses the basename, which remains scenario.chk.
   * No installed archive or live native resource slot is changed. */
  private static byte[] campaignScenario(File bundle,File scratch,String name)throws Exception{
    final String slot="baseline";
    try{
      File prepared=NativeData.prepareEntry(bundle,scratch,slot,name);
      try(RandomAccessFile archive=new RandomAccessFile(prepared,"rw")){
        byte[] header=new byte[32];archive.readFully(header);
        int count=(int)NativeData.u32(header,24);long offset=NativeData.u32(header,16);
        if(count<1||count>524288||offset+16L*count>archive.length())throw new IOException("Invalid campaign hash table.");
        byte[] encrypted=new byte[count*16];archive.seek(offset);archive.readFully(encrypted);
        byte[] hashes=NativeData.decodeTable(encrypted,"(hash table)");int block=-1;
        int firstHash = NativeData.hash(name,1), secondHash = NativeData.hash(name,2);
        for(int i=0;i<count;i++)if((int)NativeData.u32(hashes,i*16)==firstHash
            &&(int)NativeData.u32(hashes,i*16+4)==secondHash){
          long found=NativeData.u32(hashes,i*16+12);if(found<NativeData.u32(header,28)){block=(int)found;break;}
        }
        if(block<0)throw new IOException("Campaign scenario is unavailable.");
        Arrays.fill(hashes,(byte)255);String alias="staredit\\scenario.chk";
        int index=(int)(Integer.toUnsignedLong(NativeData.hash(alias,0))%count)*16;
        put(hashes,index,NativeData.hash(alias,1));put(hashes,index+4,NativeData.hash(alias,2));
        put(hashes,index+8,0);put(hashes,index+12,block);
        archive.seek(offset);archive.write(NativeData.cipher(hashes,NativeData.hash("(hash table)"),true));
      }
      return NativeBridge.mapScenario(prepared.getAbsolutePath());
    }finally{NativeData.discard(scratch,slot);}
  }
  private static void put(byte[] b,int at,int value){for(int i=0;i<4;i++)b[at+i]=(byte)(value>>>(8*i));}
  /** Called before the Classic extraction is removed. Existing campaign files
   * must match the shared baseline before any optional localized view is made. */
  static void prepare(File generation,File gameDirectory,File staged,
      GameContent.Names names,RemasteredPack.Progress progress)throws IOException{
    File classic=new File(generation,"classic");
    if(!classic.isDirectory())return;
    File scratch=Files.createTempDirectory(generation.toPath(),"locale-staging-").toFile();
    try{
      // A mission may be present in many languages. Keep only its baseline map
      // in memory and reuse its verified archive and hash for every output language.
      Map<String,File> languages = new LinkedHashMap<>();
      Set<String> campaignAssets = new HashSet<>();
      for (String tag : TAGS) {
        File assets = new File(generation, "locales/" + tag + "/assets");
        if (!assets.isDirectory()) continue;
        boolean campaign = new File(assets, "campaign").isDirectory() || new File(assets, "sd/campaign").isDirectory()
            || new File(assets, "hd2/campaign").isDirectory();
        if (campaign) campaignAssets.add(tag);
        if (campaign || localized(assets, "rez/stat_txt.json") != null || localized(assets, "rez/stat_txt.tbl") != null
            || speechPack(assets)) languages.put(tag,assets);
      }
      if (languages.isEmpty()) return;
      for (Object[] row : CampaignCatalog.ALL) {
        int code = (Integer)row[0];
        String id = CampaignCatalog.id(code), filename = CampaignData.filename(id);
        List<String> resources = names.forMission(id);
        if (resources.isEmpty()) continue;
        String chk = resources.get(0).replace('\\','/').toLowerCase(Locale.ROOT);
        File base = new File(classic,chk);
        if (!base.isFile() || base.length()<8 || base.length()>(16<<20)) continue;
        File installed = ProjectFiles.existing(gameDirectory,filename);
        File replacement = staged==null ? null : new File(staged,filename);
        File root = replacement!=null && replacement.isFile() ? replacement : installed;
        if (root==null || !root.isFile()) continue;
        byte[] baseBytes = null;
        String binding = null;
        for (Map.Entry<String,File> language : languages.entrySet()) {
          String tag = language.getKey();
          File assets = language.getValue(), locale = assets.getParentFile();
          File translated = localized(assets,chk);
          boolean localAudio = false;
          if (campaignAssets.contains(tag)) for(String resource:resources){
            String path=resource.replace('\\','/').toLowerCase(Locale.ROOT);
            if(path.endsWith(".wav") && speech(assets,path)!=null){localAudio=true;break;}
          }
          if(translated==null && !localAudio)continue;
          if(baseBytes == null) {
            baseBytes = Files.readAllBytes(base.toPath());
            if (root.equals(installed)) {
              try {
                byte[] actual = campaignScenario(installed,scratch,chk);
                if (!sameStockMission(generation,chk,baseBytes,actual)) break;
                baseBytes = actual;
              } catch(Exception unreadable) { break; }
            }
          }
          byte[] merged=null;
          if(translated!=null&&translated.length()>=8&&translated.length()<=(16<<20)){
            try{merged=overlay(baseBytes,Files.readAllBytes(translated.toPath()));}catch(IOException incompatible){/* Keep original campaign text. */}
          }
          boolean translatedText=merged!=null;
          if(merged==null){if(!localAudio)continue;merged=baseBytes;}
          RemasteredPack.check(progress,"Preparing campaign languages…",0,0);
          File mergedChk=new File(scratch,"scenario.chk");Files.write(mergedChk.toPath(),merged);
          TreeMap<String,File> files=new TreeMap<>();files.put(chk,mergedChk);
          for(String resource:resources){
            String path=resource.replace('\\','/').toLowerCase(Locale.ROOT);if(path.equals(chk))continue;
            File local=speech(assets,path),fallback=new File(classic,path);
            if(local!=null)files.put(path,local);else if(fallback.isFile())files.put(path,fallback);
          }
          File archive=new File(scratch,"locale.mpq");
          InstallationArchive140.write(archive,files,progress,true);
          File destination=new File(locale,"game/"+filename);Files.createDirectories(destination.getParentFile().toPath());
          try(FileInputStream in=new FileInputStream(archive);FileOutputStream out=new FileOutputStream(destination)){
            MissionBundle.export(in.getChannel(),resources,resources.get(0),out,v->{try{RemasteredPack.check(progress,v,0,0);}catch(IOException e){throw new UncheckedIOException(e);}});
          }catch(UncheckedIOException e){throw e.getCause();}
          CampaignData.validate(destination);
          if (binding == null) binding = sha(root);
          Files.write(new File(destination.getPath()+".base-sha256").toPath(),(binding+"\n").getBytes(StandardCharsets.US_ASCII));
          Files.write(new File(destination.getPath()+".text-language149").toPath(),((translatedText?tag:"base")+"\n").getBytes(StandardCharsets.US_ASCII));
          Files.delete(archive.toPath());Files.delete(mergedChk.toPath());
        }
      }
    }finally{Hd2SpritePack.removeGeneration(scratch);}
  }
  private RemasteredLocales149(){}
}
