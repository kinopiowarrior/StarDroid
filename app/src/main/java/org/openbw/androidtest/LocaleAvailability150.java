package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;
import org.json.*;

/** Cheap, bounded presentation evidence. A catalogue entry is not an installed file. */
final class LocaleAvailability150 {
  private static final String[] UNIT_SPEECH={"sound/terran/marine/tmawht00.wav","sound/terran/marine/tmayes00.wav","sound/terran/marine/tmapss00.wav"};
  // Some partial imports omit Marine clips while retaining other spoken
  // acknowledgments. Only test human dialogue from known unit directories.
  private static int otherUnitSpeech(File assets) {
    String[] names = {"terran/scv/tscwht00", "terran/scv/tscyes00", "terran/ghost/tghwht00",
        "terran/vulture/tvuwht00", "terran/goliath/tgowht00",
        "terran/marine/tmawht01", "terran/marine/tmayes01", "terran/marine/tmapss01"};
    int found = 0;
    for (String name : names)
      if (speech(assets, "sound/" + name + ".wav") && ++found == 3) break;
    return found;
  }
  private static final String[] MISSION_SPEECH={"campaign/terran/terran01/staredit/wav/t1b00tad.wav","campaign/terran/terran01/staredit/wav/t1b01udu.wav","campaign/expterran/terran01/staredit/wav/t1b00tad.wav","campaign/expterran/terran01/staredit/wav/t1b01gal.wav"};
  private static final Map<String,Object> cache=new LinkedHashMap<String,Object>(){protected boolean removeEldestEntry(Map.Entry<String,Object> e){return size()>2048;}};
  static void clearCachedEvidence() { synchronized (cache) { cache.clear(); } }
  static void clearCachedVoiceHeaders207() {
    synchronized(cache) { cache.keySet().removeIf(key -> key.startsWith("speech:")); }
  }
  private static String key(File f,String purpose){return purpose+':'+f.getAbsolutePath()+':'+f.length()+':'+f.lastModified();}
  static File file(File root,String relative) {
    if (root==null || relative==null || relative.indexOf(':')>=0 || relative.indexOf('\0')>=0) return null;
    String path = relative.replace('\\','/');
    for (String part : path.split("/", -1))
      if (part.isEmpty() || part.equals(".") || part.equals("..")) return null;
    // Most optional assets don't exist. Probe the leaf first, then verify each ancestor
    // of an existing candidate before returning it to any reader.
    File candidate = new File(root, path);
    if (!Files.isRegularFile(candidate.toPath(), LinkOption.NOFOLLOW_LINKS)) return null;
    for (File dir=candidate.getParentFile(); !root.equals(dir); dir=dir.getParentFile())
      if (dir==null || Files.isSymbolicLink(dir.toPath())) return null;
    return candidate.length()>0 ? candidate : null;
  }
  private static File asset(File root,String relative){File f=file(root,relative);if(f!=null)return f;f=file(root,"sd/"+relative);return f!=null?f:file(root,"hd2/"+relative);}
  private static byte[] bytes(File f,int max)throws IOException {if(f==null||f.length()>max)throw new IOException("Missing or oversized language file");return NativeData.read(new FileInputStream(f),max);}
  private static boolean textTable(File f) {
    if(f==null)return false;String k=key(f,"text");synchronized(cache){Object old=cache.get(k);if(old!=null)return (Boolean)old;}
    boolean valid=false;try {
      byte[] data=bytes(f,4<<20);
      if(f.getName().endsWith(".json")) {
        JSONArray rows=new JSONArray(new String(data,StandardCharsets.UTF_8).replace("\ufeff",""));
        if(rows.length()<=20000)for(int i=0;i<rows.length();i++){JSONObject row=rows.optJSONObject(i);if(row!=null&&row.optString("Key",row.optString("id")).equalsIgnoreCase("FIRST_UNIT_STRING")&&!row.optString("Value").trim().isEmpty()){valid=true;break;}}
      } else valid=validTable(data);
    }catch(Exception ignored){}
    synchronized(cache){cache.put(k,valid);}return valid;
  }
  private static boolean validTable(byte[] data) {
    if(data==null||data.length<4)return false;int count=(data[0]&255)|((data[1]&255)<<8);
    if(count<228||count>10000||2+count*2>data.length)return false;
    for(int i:new int[]{0,1,7,37,64}) {int p=(data[2+i*2]&255)|((data[3+i*2]&255)<<8);if(p<2+count*2||p>=data.length||data[p]==0)return false;}
    return true;
  }
  private static boolean menu(File f) {
    if(f==null)return false;String k=key(f,"menu");synchronized(cache){Object old=cache.get(k);if(old!=null)return (Boolean)old;}
    boolean valid=false;try{for(Map.Entry<String,String> e:ClassicLayouts140.labels(bytes(f,4<<20)).entrySet())if(!e.getValue().trim().isEmpty()){valid=true;break;}}catch(Exception ignored){}
    synchronized(cache){cache.put(k,valid);}return valid;
  }
  static boolean audio(File f) {
    if(f==null)return false;
    String k=key(f,"speech");
    synchronized(cache){Object old=cache.get(k);if(old instanceof Boolean)return (Boolean)old;}
    boolean valid=audioHeader(f);
    synchronized(cache){cache.put(k,valid);}
    return valid;
  }
  private static boolean audioHeader(File f) {
    if(f==null||f.length()<32)return false;
    try(RandomAccessFile in=new RandomAccessFile(f,"r")) {
      long length=in.length();
      if(length<32)return false;
      int maximum=(int)Math.min(length,65536);
      // The Vorbis identification and ordinary WAV fmt/data headers fit in the first
      // 320 bytes. Only WAVs with additional chunks need the original 64 KiB probe.
      byte[] b=new byte[Math.min(maximum,320)];in.readFully(b);
      if(b[0]=='O'&&b[1]=='g'&&b[2]=='g'&&b[3]=='S') {
        int segments=b[26]&255,start=27+segments,total=0;
        if(b[4]!=0||segments==0||start>b.length)return false;
        for(int i=27;i<start;i++)total+=b[i]&255;
        return total>=30&&start+total<=maximum&&b[start]==1&&b[start+1]=='v'&&b[start+2]=='o'&&b[start+3]=='r'&&b[start+4]=='b'&&b[start+5]=='i'&&b[start+6]=='s'&&b[start+11]>0&&NativeData.u32(b,start+12)>0;
      }
      if(waveHeader207(b,length))return true;
      if(b.length==maximum || b[0]!='R'||b[1]!='I'||b[2]!='F'||b[3]!='F')return false;
      int first=b.length;
      b=Arrays.copyOf(b,maximum);
      in.readFully(b,first,maximum-first);
      return waveHeader207(b,length);
    }catch(IOException ignored){return false;}
  }
  private static boolean waveHeader207(byte[] b,long length) {
      if(b[0]!='R'||b[1]!='I'||b[2]!='F'||b[3]!='F'||b[8]!='W'||b[9]!='A'||b[10]!='V'||b[11]!='E'||NativeData.u32(b,4)>length-8)return false;
      boolean format=false;
      for(int at=12;at+8<=b.length;) {
        long size=NativeData.u32(b,at+4);if(size>length-at-8)return false;
        if(b[at]=='f'&&b[at+1]=='m'&&b[at+2]=='t'&&b[at+3]==' ') {
          if(size<16||at+24>b.length)return false;int type=(b[at+8]&255)|((b[at+9]&255)<<8),channels=(b[at+10]&255)|((b[at+11]&255)<<8);
          long rate=NativeData.u32(b,at+12);
          int align=(b[at+20]&255)|((b[at+21]&255)<<8), bits=(b[at+22]&255)|((b[at+23]&255)<<8);
          if(type==0xfffe && size>=40 && at+48<=b.length) {
            long subformat=NativeData.u32(b,at+32);
            int validBits=(b[at+26]&255)|((b[at+27]&255)<<8);
            byte[] guidTail={0,0,16,0,(byte)128,0,0,(byte)170,0,56,(byte)155,113};
            if((subformat==1||subformat==3) && validBits>0 && validBits<=bits
                && (subformat!=3 || validBits==bits)
                && Arrays.equals(Arrays.copyOfRange(b,at+36,at+48),guidTail))type=(int)subformat;
          }
          boolean supported=type==1 && (bits==8||bits==16||bits==24||bits==32)
              || type==3 && (bits==32||bits==64) || (type==6||type==7) && bits==8
              || type==2 && bits==4 && size>=22 || type==17 && bits==4 && size>=20
              || type==49 && channels==1 && align==65 && size>=20;
          format=supported&&channels>=1&&channels<=2&&align>0&&rate>0&&rate<=192000;
        }
        if(b[at]=='d'&&b[at+1]=='a'&&b[at+2]=='t'&&b[at+3]=='a')return format&&size>0;
        if(size>b.length-at-8)break;at+=8+(int)size+((int)size&1);
      }
    return false;
  }
  private static boolean speech(File root,String path) {
    String alternate=path.endsWith(".wav")?path.substring(0,path.length()-4)+".ogg":path;
    for(String prefix:new String[]{"","sd/","hd2/"})
      if(audio(file(root,prefix+path))||audio(file(root,prefix+alternate)))return true;
    return false;
  }
  /** Mission manifests cluster dozens of clips in the same directory. Only probe
   * actual WAV/OGG candidates individually, preserving the codec and path checks. */
  private static final class CampaignSpeech {
    private final File root;
    private final Map<String,Set<String>> folders=new HashMap<>();
    CampaignSpeech(File root) { this.root=root; }

    private Set<String> names(String folder) {
      if (folders.containsKey(folder)) return folders.get(folder);
      Set<String> found=new HashSet<>();
      File directory=folder.isEmpty()?root:new File(root,folder);
      for(File part=directory; !root.equals(part); part=part.getParentFile()) {
        if(part==null || Files.isSymbolicLink(part.toPath())) {
          if (folders.size()<4096) folders.put(folder,Collections.emptySet());
          return Collections.emptySet();
        }
      }
      try (DirectoryStream<Path> paths=Files.newDirectoryStream(directory.toPath())) {
        int entries=0;
        for (Path p:paths) {
          if (++entries>2048) { found=null; break; }
          String n=p.getFileName().toString().toLowerCase(Locale.ROOT);
          if (n.endsWith(".wav") || n.endsWith(".ogg")) found.add(n);
        }
      } catch (NoSuchFileException | NotDirectoryException absent) {
        found=Collections.emptySet();
      } catch (IOException | RuntimeException inaccessible) {
        // Some providers can open a named file but cannot enumerate its folder.
        found=null;
      }
      if (folders.size()<4096) folders.put(folder,found);
      return found;
    }

    boolean contains(String path) {
      // Reject invalid imported manifest paths before any directory enumeration.
      if (path.length()>1024) return speech(root,path);
      if (!CampaignVoiceIndex207.safePath(path)) return false;
      int slash=path.lastIndexOf('/');
      String directory=slash<0?"":path.substring(0,slash+1);
      String name=path.substring(slash+1),ogg=name.substring(0,name.length()-4)+".ogg";
      for(String variant:new String[]{"","sd/","hd2/"}) {
        String folder=variant+directory;
        Set<String> candidates=names(folder);
        if ((candidates==null || candidates.contains(name)) && audio(file(root,folder+name)))return true;
        if ((candidates==null || candidates.contains(ogg)) && audio(file(root,folder+ogg)))return true;
      }
      return false;
    }
  }

  private static int storyFiles(File root,File english,boolean plain) {
    int count=0;for(String folder:new String[]{"rez","sd/rez","hd2/rez"}) {File dir=new File(root,folder);File[] files=dir.listFiles();if(files==null)continue;
      for(File f:files)if(f.getName().matches("(?:est[a-z0-9_]+|epilog[a-z0-9_]*|finale[a-z0-9_]*)\\.txt")&&file(dir,f.getName())!=null)try{if(!plain&&!f.getName().endsWith("_hd.txt"))continue;byte[] raw=bytes(f,262144);File fallback=english==null?null:asset(english,"rez/"+f.getName());if(fallback!=null&&Arrays.equals(raw,bytes(fallback,262144)))continue;String text=new String(raw,StandardCharsets.UTF_8);if(text.contains("</PAGE>")&&text.replaceAll("</[^>]*>","").trim().length()>0)count++;}catch(IOException ignored){}
    }return count;
  }
  private static int movieFiles(File root) {
    int count=0;Set<String> found=new HashSet<>();for(String folder:new String[]{"smk","sd/smk","hd2/smk"}){File dir=new File(root,folder);File[] files=dir.listFiles();if(files==null)continue;
      for(File f:files)if(f.getName().endsWith(".webm")&&file(dir,f.getName())!=null&&f.length()>=32)try(RandomAccessFile in=new RandomAccessFile(f,"r")){if(in.readInt()==0x1a45dfa3&&found.add(f.getName()))count++;}catch(IOException ignored){}
    }return count;
  }
  private static File archive(File game,String name){File dir=new File(game,"mpq");File[] entries=dir.listFiles();if(entries!=null)for(File f:entries)if(f.getName().equalsIgnoreCase(name)&&file(dir,f.getName())!=null)return f;return null;}
  private static String archiveLanguage(File f) {
    if(f==null)return "";String k=key(f,"base");Object old;synchronized(cache){old=cache.get(k);}if(old instanceof String) {
      LaunchTiming205.count("Language inventory", "MPQ language evidence memory hits", 1);
      return (String)old;
    }
    String result="";
    try {
      long start=LaunchTiming205.begin("Language inventory", "Read archive language tables");
      byte[] table;
      try { table=NativeBridge.archiveText(f.getPath()); }
      finally { LaunchTiming205.end("Language inventory", "Read archive language tables", start); }
      if(validTable(table))result=GameLocales149.code(GameLanguage.detect(table));
    }catch(RuntimeException ignored){}
    synchronized(cache){cache.put(k,result);}return result;
  }
  static String coreLanguage(File game, String name) {
    return game == null ? "" : archiveLanguage(archive(game, name));
  }
  static String baseLanguage(File game) {
    if(game==null)return "";
    for(String name:new String[]{"patch_rt.mpq","broodat.mpq","stardat.mpq"}){String result=archiveLanguage(archive(game,name));if(!result.isEmpty())return result;}return "";
  }
  static String baseContentLanguage(File game) {
    if(game==null)return "";
    // A text-only patch does not change the language of the base voices/campaign.
    for(String name:new String[]{"stardat.mpq","broodat.mpq","patch_rt.mpq"}){String result=archiveLanguage(archive(game,name));if(!result.isEmpty())return result;}return "";
  }
  private static byte[] voiceIndexTable(RandomAccessFile in,long offset,int length,String name) throws IOException {
    byte[] encrypted=new byte[length];
    try (LaunchTiming205.Span timing=LaunchTiming205.span("Language inventory", "Read encrypted MPQ index tables")) {
      in.seek(offset);
      in.readFully(encrypted);
    }
    LaunchTiming205.count("Language inventory", "MPQ voice index bytes read", length);
    try (LaunchTiming205.Span timing=LaunchTiming205.span("Language inventory", "Decrypt MPQ voice index tables")) {
      return NativeData.decodeTable(encrypted,name);
    }
  }

  static final String UNIT_VOICE_RECEIPT="stardroid-unit-voices.tsv";
  private static final int MAX_MARKER_BYTES=1<<20;

  private static String fingerprint(byte[] clip) {
    try {
      byte[] digest=java.security.MessageDigest.getInstance("SHA-256").digest(clip);
      return clip.length+":"+Base64.getEncoder().encodeToString(digest);
    } catch(java.security.NoSuchAlgorithmException impossible) { throw new AssertionError(impossible); }
  }

  // A replacement may keep its old size and timestamp. A strong identity is optional:
  // on providers without inode/change time, re-read the three small acknowledgement clips.
  private static String contentKey(File f,String purpose) {
    try {
      Map<String,Object> attr=Files.readAttributes(f.toPath(),"unix:dev,ino,ctime",LinkOption.NOFOLLOW_LINKS);
      return key(f,purpose)+":"+attr.get("dev")+":"+attr.get("ino")+":"+attr.get("ctime");
    } catch(IOException | RuntimeException unsupported) { return null; }
  }

  private static String clipFingerprint(File clip) throws IOException {
    String key=contentKey(clip,"voice-digest");
    if(key!=null)synchronized(cache){Object old=cache.get(key);if(old instanceof String)return (String)old;}
    String digest=fingerprint(bytes(clip,MAX_MARKER_BYTES));
    if(key!=null)synchronized(cache){cache.put(key,digest);}
    return digest;
  }

  private static boolean hasMatchingClip(File assets,String marker,String signature) {
    String sizePrefix=signature.substring(0,signature.indexOf(':'));
    for(String prefix:new String[]{"sd/","","hd2/"}) {
      for(String suffix:new String[]{".wav",".ogg"}) {
        File candidate=file(assets,prefix+marker.substring(0,marker.length()-4)+suffix);
        if(candidate==null || !Long.toString(candidate.length()).equals(sizePrefix) || !audio(candidate))continue;
        try { if(signature.equals(clipFingerprint(candidate)))return true; }
        catch(IOException unreadable) { /* Try other installed copies. */ }
      }
    }
    return false;
  }

  private static String matchingLocale(File pack,String marker,String signature) {
    String result="";
    if(pack==null || signature.isEmpty())return result;
    for(String code:GameLocales149.allCodes150()) {
      String dir="locales/"+GameLocales149.tag(code)+"/assets";
      File assets=new File(pack,dir);
      if(!assets.isDirectory() || Files.isSymbolicLink(assets.toPath())
          || Files.isSymbolicLink(assets.getParentFile().toPath()) || Files.isSymbolicLink(assets.getParentFile().getParentFile().toPath()))continue;
      if(!hasMatchingClip(assets,marker,signature))continue;
      if(!result.isEmpty())return ""; // Indistinguishable recordings prove no single locale.
      result=code;
    }
    return result;
  }

  private static final int MAX_VOICE_INDEX=512*1024;

  private static final java.util.regex.Pattern UNIT_VOICE_PATH=java.util.regex.Pattern.compile("sound/[a-z0-9_./-]+\\.wav");

  private static boolean unitVoicePath(String path) {
    return path.length()<=256 && UNIT_VOICE_PATH.matcher(path).matches() && !path.contains("..") && !path.contains("//");
  }

  private static Map<String,String> winningSources(File generation) {
    Map<String,String> result=new HashMap<>();
    File list=file(generation,"classic/stardroid-unit-voice-sources.tsv");
    if(list==null || list.length()>(4<<20))return result;
    try {
      for(String row:new String(bytes(list,4<<20),StandardCharsets.US_ASCII).split("\n")) {
        String[] fields=row.split("\t",-1);
        if(fields.length!=2 || !unitVoicePath(fields[0]))continue;
        String code=GameLocales149.code(fields[1]);
        if(!code.isEmpty() && GameLocales149.tag(code).equals(fields[1]))result.put(fields[0],code);
      }
    } catch(IOException ignored) { /* Old imports have no winning-source index. */ }
    return result;
  }

  // Find the original localized copy cheaply on filesystems which retain CASC hard links.
  // Other imports use exact sample bytes and cannot infer a language from a filename.
  private static boolean sameRecording(File generation,File clip,String path,String code) throws IOException {
    if(code==null || clip==null || !audio(clip))return false;
    String signature=null;
    for(String prefix:new String[]{"sd/","","hd2/"})
      for(String suffix:new String[]{".wav",".ogg"}) {
        String name=path.substring(0,path.length()-4)+suffix;
        File candidate=file(generation,"locales/"+GameLocales149.tag(code)+"/assets/"+prefix+name);
        if(candidate==null || candidate.length()!=clip.length())continue;
        try { if(Files.isSameFile(clip.toPath(),candidate.toPath()))return true; }
        catch(IOException ignored) { /* Named copies can still match on filesystems without file keys. */ }
        if(clip.length()>MAX_MARKER_BYTES)continue;
        if(signature==null)signature=clipFingerprint(clip);
        if(signature.equals(clipFingerprint(candidate)))return true;
      }
    return false;
  }

  // Only called for freshly converted archives. Only DAT-listed unit acknowledgement/ready
  // sounds get playback precedence. Presentation effects, music and mission dialogue never do.
  static void recordConvertedVoices(File generation,File stagedGame,Map<String,File> core,Set<String> unitFiles) throws IOException {
    Map<String,String> sources=winningSources(generation);
    Set<String> markers=new HashSet<>(Arrays.asList(UNIT_SPEECH));
    TreeSet<String> dialogue=new TreeSet<>(unitFiles);
    dialogue.addAll(markers);
    List<String> rows=new ArrayList<>();
    rows.add("#stardroid-unit-voices-v1");
    for(String path:dialogue) {
      File clip=core.get(path);
      if(clip==null || !unitVoicePath(path) || !audio(clip))continue;
      String winner=sources.get(path);
      boolean hasWinner=sameRecording(generation,clip,path,winner);
      String digest="";
      if(clip.length()<=MAX_MARKER_BYTES && (!hasWinner || markers.contains(path)))digest=clipFingerprint(clip);
      String locale=hasWinner?winner:matchingLocale(generation,path,digest);
      if(locale.isEmpty())continue;
      if(markers.contains(path) && !digest.isEmpty())rows.add(path+"\t"+digest+"\t"+locale);
      else if(unitFiles.contains(path))rows.add(path+"\tcore\t"+locale);
    }
    File receipt=new File(stagedGame,"mpq/"+UNIT_VOICE_RECEIPT);
    Files.createDirectories(receipt.getParentFile().toPath());
    Files.write(receipt.toPath(),rows,StandardCharsets.US_ASCII,StandardOpenOption.CREATE_NEW);
  }

  private static String installedCoreIdentity(File game) {
    if(game==null)return "";
    StringBuilder stamp=new StringBuilder();boolean present=false;
    for(String name:new String[]{"patch_rt.mpq","broodat.mpq","stardat.mpq"}) {
      File f=archive(game,name);
      stamp.append(name).append('=');
      if(f!=null) {
        String key=contentKey(f,"converted");
        if(key==null)return "";
        stamp.append(key);present=true;
      }
      stamp.append('\n');
    }
    return present?fingerprint(stamp.toString().getBytes(StandardCharsets.UTF_8)):"";
  }

  // Rename changes inode ctime. Bind after all final moves and before the transaction commit
  // marker, so a crash rolls the receipt and its archives back together.
  static void bindConvertedVoices(File game) throws IOException {
    String identity=installedCoreIdentity(game);
    if(identity.isEmpty())return;
    File receipt=file(game,"mpq/"+UNIT_VOICE_RECEIPT);
    if(receipt==null)return;
    try(FileOutputStream out=new FileOutputStream(receipt,true)) {
      out.write(("@core\t"+identity+"\n").getBytes(StandardCharsets.US_ASCII));
      out.getFD().sync();
    }
  }

  private static Map<String,String> recordedVoices(File game,Map<String,String> coreVoices) {
    Map<String,String> result=new HashMap<>();
    File receipt=file(game,"mpq/"+UNIT_VOICE_RECEIPT);
    if(receipt==null || receipt.length()>MAX_VOICE_INDEX)return result;
    try {
      List<String> rows=Arrays.asList(new String(bytes(receipt,MAX_VOICE_INDEX),StandardCharsets.US_ASCII).split("\n"));
      String identity=installedCoreIdentity(game);
      boolean sameArchives=!identity.isEmpty() && rows.contains("@core\t"+identity);
      Set<String> codes=new HashSet<>(Arrays.asList(GameLocales149.allCodes150()));
      for(String row:rows) {
        String[] fields=row.split("\t",-1);
        if(fields.length!=3 || !codes.contains(fields[2]) || !unitVoicePath(fields[0]))continue;
        if(fields[1].equals("core")) {
          if(sameArchives && coreVoices.size()<2048)coreVoices.put(fields[0],fields[2]);
        } else if(Arrays.asList(UNIT_SPEECH).contains(fields[0])) {
          result.put(fields[0]+"\t"+fields[1],fields[2]);
        }
      }
    } catch(IOException ignored) { /* Older or moved cores can use verified marker matches. */ }
    return result;
  }

  // Old converted installations have no receipt. Identify the output of the uncompressed
  // InstallationArchive140 writer before interpreting raw samples; foreign MPQs keep their
  // original language handling. This does not require reading unrelated asset payloads.
  private static boolean convertedLayout(byte[] header,byte[] table,long length,long hashes,long blocks) {
    long slots=4;
    while(slots<blocks*2)slots*=2;
    long hashOffset=NativeData.u32(header,16),blockOffset=NativeData.u32(header,20);
    if(hashes!=slots || NativeData.u32(header,4)!=32 || NativeData.u32(header,8)!=length ||
        NativeData.u32(header,12)!=(3<<16) || blockOffset!=hashOffset+16*hashes || length!=blockOffset+16*blocks)return false;
    long offset=32;
    for(int entry=0;entry<table.length;entry+=16) {
      long size=NativeData.u32(table,entry+8);
      if(NativeData.u32(table,entry)!=offset || NativeData.u32(table,entry+4)!=size ||
          NativeData.u32(table,entry+12)!=0x81000000L)return false;
      offset+=size;
    }
    return offset==hashOffset;
  }

  private static Map<String,String> mpqSpeech(File f) {
    if(f==null)return Collections.emptyMap();
    String k=contentKey(f,"mpqspeech");
    synchronized(cache) {
      Object old=cache.get(k);
      if(old!=null) {
        LaunchTiming205.count("Language inventory", "MPQ voice index memory hits", 1);
        return (Map<String,String>)old;
      }
    }
    LaunchTiming205.count("Language inventory", "MPQ voice index memory misses", 1);
    Map<String,String> result=new HashMap<>();
    try(RandomAccessFile in=new RandomAccessFile(f,"r")) {
      byte[] h=new byte[32];
      long length;
      try (LaunchTiming205.Span timing=LaunchTiming205.span("Language inventory", "Read MPQ voice index header")) {
        in.readFully(h);
        length=in.length();
      }
      LaunchTiming205.count("Language inventory", "MPQ voice index bytes read", h.length);
      long count=NativeData.u32(h,24),blocks=NativeData.u32(h,28),ht=NativeData.u32(h,16),bt=NativeData.u32(h,20);
      if(NativeData.u32(h,0)!=0x1a51504dL||count<1||count>524288||blocks<1||blocks>524288||ht>length-count*16||bt>length-blocks*16)throw new IOException("Invalid archive");
      byte[] hashes=voiceIndexTable(in,ht,(int)count*16,"(hash table)");
      byte[] table=voiceIndexTable(in,bt,(int)blocks*16,"(block table)");
      boolean converted=convertedLayout(h,table,length,count,blocks);
      try (LaunchTiming205.Span timing=LaunchTiming205.span("Language inventory", "Find voice markers in decoded tables")) {
        for(String path:UNIT_SPEECH) {
          int one=NativeData.hash(path,1),two=NativeData.hash(path,2);
          for(int at=0;at<hashes.length;at+=16) {
            if((int)NativeData.u32(hashes,at)!=one||(int)NativeData.u32(hashes,at+4)!=two)continue;
            long block=NativeData.u32(hashes,at+12);
            if(block>=blocks)continue;
            int p=(int)block*16;
            long offset=NativeData.u32(table,p),packed=NativeData.u32(table,p+4),size=NativeData.u32(table,p+8),flags=NativeData.u32(table,p+12);
            if((flags&0x80000000L)==0 || packed<=0 || size<=32 || offset>length-packed)continue;
            String signature="";
            // InstallationArchive140 writes these uncompressed single-unit blocks in converted
            // cores. Retail compressed, encrypted or duplicate-language entries keep their
            // previous attribution whenever their contents cannot be independently identified.
            if(converted && !result.containsKey(path) && size<=MAX_MARKER_BYTES) {
              byte[] clip=new byte[(int)size];
              in.seek(offset);
              in.readFully(clip);
              signature=fingerprint(clip);
            }
            result.put(path,signature);
          }
        }
      }
    }catch(IOException ignored){}
    Map<String,String> fixed=Collections.unmodifiableMap(result);if(k!=null)synchronized(cache){cache.put(k,fixed);}return fixed;
  }
  static final class Bundle {
    final boolean valid;final List<String> voices;final int stories,movies;
    Bundle(boolean valid,List<String> voices,int stories,int movies){this.valid=valid;this.voices=voices;this.stories=stories;this.movies=movies;}
  }
  private static Bundle bundle(File f,String format) {
    if(f==null)return new Bundle(false,Collections.emptyList(),0,0);
    String k=null;
    try {
      Map<String,Object> attrs=Files.readAttributes(f.toPath(),"unix:dev,ino,ctime",LinkOption.NOFOLLOW_LINKS);
      k=key(f,format)+":"+attrs.get("dev")+":"+attrs.get("ino")+":"+((java.nio.file.attribute.FileTime)attrs.get("ctime")).to(java.util.concurrent.TimeUnit.NANOSECONDS);
      synchronized(cache){Object old=cache.get(k);if(old!=null)return (Bundle)old;}
    } catch(IOException | RuntimeException unavailable) { /* Read the small manifest directly. */ }
    Bundle result=new Bundle(false,Collections.emptyList(),0,0);
    try(ZipFile zip=new ZipFile(f)) {
      ZipEntry entry=zip.getEntry("manifest.json");if(entry==null||entry.getSize()<1||entry.getSize()>131072||zip.size()>1024)throw new IOException("Missing manifest");
      JSONObject m=new JSONObject(new String(NativeData.read(zip.getInputStream(entry),131072),StandardCharsets.UTF_8));if(!format.equals(m.optString("format")))throw new IOException("Wrong bundle");
      for(String path:new String[]{"header.bin","hash-table.bin","block-table.bin"})if(zip.getEntry(path)==null||zip.getEntry(path).getSize()<1)throw new IOException("Missing archive metadata");
      JSONArray rows=m.getJSONArray("entries");if(rows.length()<1||rows.length()>512)throw new IOException("Invalid bundle");
      ArrayList<String> voices=new ArrayList<>();int stories=0,movies=0;boolean scenario=false;
      for(int i=0;i<rows.length();i++){JSONObject row=rows.getJSONObject(i);String path=row.getString("name").replace('\\','/').toLowerCase(Locale.ROOT);ZipEntry data=zip.getEntry("blocks/"+row.getInt("block")+".bin");long packed=row.getLong("packedSize");if(data==null||packed<1||data.getSize()!=packed)throw new IOException("Missing bundle payload");if(path.endsWith(".wav"))voices.add(path);if(path.endsWith(".txt"))stories++;if(path.endsWith(".smk"))movies++;if(path.endsWith("/staredit/scenario.chk"))scenario=true;}
      if(format.equals("openbw-mission-bundle-v1")&&!scenario)throw new IOException("Missing scenario");
      result=new Bundle(true,Collections.unmodifiableList(voices),stories,movies);
    }catch(Exception ignored){}
    if(k!=null)synchronized(cache){cache.put(k,result);}return result;
  }
  static Map<String,GameLocales149.Capability> inspect(File game,File pack,String campaignBase,boolean verifyBindings,File cacheDir,boolean forceVoices,boolean menuOnly,Map<String,String> coreVoices) {
    LinkedHashMap<String,GameLocales149.Capability> result=new LinkedHashMap<>();
    LinkedHashMap<String,Bundle> roots=new LinkedHashMap<>();int expectedVoices=0;
    long start=LaunchTiming205.begin("Language inventory", "Base campaign manifests");
    for(Object[] row:CampaignCatalog.ALL){String name=CampaignData.filename((String)row[1]);Bundle b=bundle(file(game,name),"openbw-mission-bundle-v1");if(b.valid){roots.put(name,b);if(!b.voices.isEmpty())expectedVoices++;}}
    LaunchTiming205.end("Language inventory", "Base campaign manifests", start);
    LaunchTiming205.count("Language inventory", "Installed base campaigns", roots.size());
    start=LaunchTiming205.begin("Language inventory", "Base story and cinematic manifests");
    int baseStories=bundle(file(game,"StarDroid-Story.zip"),"openbw-story-bundle-v1").stories+bundle(file(game,"StarDroid-Story-BroodWar.zip"),"openbw-story-bundle-v1").stories;
    int baseMovies=bundle(file(game,"StarDroid-Cinematics.zip"),"openbw-cinematic-bundle-v1").movies+bundle(file(game,"StarDroid-Cinematics-BroodWar.zip"),"openbw-cinematic-bundle-v1").movies;
    LaunchTiming205.end("Language inventory", "Base story and cinematic manifests", start);
    start=LaunchTiming205.begin("Language inventory", "Core MPQ text and voice evidence");
    Map<String,Set<String>> baseSpeech=new HashMap<>();Set<String> accounted=new HashSet<>(),baseText=new HashSet<>();
    Map<String,String> receipt=recordedVoices(game,coreVoices);
    for(String name:new String[]{"patch_rt.mpq","broodat.mpq","stardat.mpq"}) {
      File source=game==null?null:archive(game,name);
      String language=archiveLanguage(source);
      if(!language.isEmpty())baseText.add(language);
      // Files are in patch priority order. Each marker is credited only to its
      // first supplier, so lower archives cannot add voices once all are known.
      if (accounted.size()==UNIT_SPEECH.length) {
        LaunchTiming205.count("Language inventory", "Lower MPQ voice indexes skipped (all markers found)", 1);
        continue;
      }
      long voiceStart=LaunchTiming205.begin("Language inventory", "Inspect MPQ voice indexes");
      for(Map.Entry<String,String> entry:mpqSpeech(source).entrySet()) {
        String marker=entry.getKey(), signature=entry.getValue();
        if(!accounted.add(marker))continue;
        String spoken=receipt.get(marker+"\t"+signature);
        if(spoken==null)spoken=matchingLocale(pack,marker,signature);
        if(!spoken.isEmpty())coreVoices.put(marker,spoken);
        else spoken=language;
        if(spoken.isEmpty())continue;
        baseSpeech.computeIfAbsent(spoken,c->new HashSet<>()).add(marker);
      }
      LaunchTiming205.end("Language inventory", "Inspect MPQ voice indexes", voiceStart);
    }
    LaunchTiming205.end("Language inventory", "Core MPQ text and voice evidence", start);
    CampaignVoiceIndex207 voiceIndex = menuOnly ? null : new CampaignVoiceIndex207(game,pack,cacheDir,campaignBase,roots,forceVoices);
    int overlays=0;
    for(String code:GameLocales149.allCodes150()) {
      String tag=GameLocales149.tag(code);
      File locale=pack==null?null:new File(pack,"locales/"+tag);
      boolean isBase=code.equals(campaignBase),text=baseText.contains(code),menus=isBase;
      int baseUnits=baseSpeech.containsKey(code)?baseSpeech.get(code).size():(coreVoices.containsValue(code)?1:0);
      if (locale==null || !locale.isDirectory()) {
        // No overlay for this language. Everything available comes from the base archives.
        result.put(code, new GameLocales149.Capability(GameLocales149.builtin150(code), text, menus, isBase,
            isBase?roots.size():0, isBase?expectedVoices:0, baseUnits, isBase?baseStories:0,
            isBase?baseMovies:0, roots.size(), expectedVoices, isBase?expectedVoices:0));
        continue;
      }
      overlays++;
      long localeStart=LaunchTiming205.begin("Language inventory by locale", code);
      start=LaunchTiming205.begin("Language inventory", "Loose text and menu tables");
      File assets=new File(locale,"assets");
      boolean hasCampaignBundles=new File(locale,"game").isDirectory();
      for(String tail:new String[]{"rez/stat_txt.json","rez/stat_txt.tbl"})
        for(File candidate:GameLocales149.localizedAssets(pack,tag,tail))if(textTable(candidate))text=true;
      for(File candidate:GameLocales149.localizedAssets(pack,tag,"rez/rc3.json"))
        if(menu(candidate))menus=true;
      LaunchTiming205.end("Language inventory", "Loose text and menu tables", start);
      start=LaunchTiming205.begin("Language inventory", "Loose unit and campaign speech markers");
      Set<String> installedMarkers=new HashSet<>(baseSpeech.getOrDefault(code,Collections.emptySet()));
      int looseMarkers=0;
      for(String marker:UNIT_SPEECH)if(speech(assets,marker)) {
        looseMarkers++;
        installedMarkers.add(marker);
      }
      int looseUnits=looseMarkers==0?otherUnitSpeech(assets):looseMarkers;
      int unit=Math.max(baseUnits,Math.max(installedMarkers.size(),looseUnits));
      boolean speechPack=looseUnits>0, campaignMarker=false;
      boolean campaignFolder=assets!=null && (new File(assets,"campaign").isDirectory()
          || new File(assets,"sd/campaign").isDirectory() || new File(assets,"hd2/campaign").isDirectory());
      if(campaignFolder)for(String marker:MISSION_SPEECH)if(speech(assets,marker)){speechPack=true;campaignMarker=true;break;}
      LaunchTiming205.end("Language inventory", "Loose unit and campaign speech markers", start);
      int translated = isBase ? roots.size() : 0;
      int voiceMissions = isBase ? expectedVoices : 0, completeVoices = voiceMissions;
      int[] savedVoices=voiceIndex==null ? null : voiceIndex.get(code);
      if (!isBase && savedVoices!=null && campaignFolder) {
        voiceMissions=savedVoices[0];
        completeVoices=savedVoices[1];
      } else if (!isBase && campaignFolder && (!menuOnly || unit==0)) {
        start=LaunchTiming205.begin("Language inventory", "Loose campaign voice file checks");
        int probes=0;
        CampaignSpeech clips=new CampaignSpeech(assets);
        for (Bundle root : roots.values()) {
          int local=0;
          for (String path : root.voices) {
            probes++;
            if (clips.contains(path)) { local++; if (menuOnly) break; }
          }
          if (local>0) voiceMissions++;
          if (local>0 && local==root.voices.size()) completeVoices++;
          if (menuOnly && local>0) break;
        }
        if (voiceIndex!=null) voiceIndex.remember(code,voiceMissions,completeVoices);
        LaunchTiming205.count("Language inventory", "Campaign voice paths checked", probes);
        LaunchTiming205.end("Language inventory", "Loose campaign voice file checks", start);
      }
      if (!isBase && hasCampaignBundles && (!menuOnly || unit==0 && voiceMissions==0)) {
        start=LaunchTiming205.begin("Language inventory", "Localized campaign bindings and manifests");
        for (String name : roots.keySet()) {
          File f=file(locale,"game/"+name);
          if (f==null) continue;
          File binding=file(locale,"game/"+name+".base-sha256"),language=file(locale,"game/"+name+".text-language149");
          if (binding==null || language==null) continue;
          try {
            String expected=new String(bytes(binding,80),StandardCharsets.US_ASCII).trim();
            File original=file(game,name);
            if (original==null || !expected.matches("[0-9a-f]{64}")) continue;
            String actual=verifyBindings?GameLocales149.hash(original):GameLocales149.cachedHash150(original);
            if (!expected.equals(actual) || !bundle(f,"openbw-mission-bundle-v1").valid) continue;
            if (code.equals(GameLocales149.code(new String(bytes(language,32),StandardCharsets.US_ASCII).trim()))) {
              translated++;
              if (menuOnly) break;
            }
          }catch(IOException ignored){}
        }
        LaunchTiming205.end("Language inventory", "Localized campaign bindings and manifests", start);
      }
      start=LaunchTiming205.begin("Language inventory", "Loose story text");
      if (campaignMarker && expectedVoices == 0) voiceMissions = Math.max(1,voiceMissions);
      int stories=menuOnly && (unit>0 || voiceMissions>0 || translated>0) ? 0 : storyFiles(assets,code.equals("en")?null:new File(pack,"locales/enus/assets"),text||speechPack||code.equals("en"));
      LaunchTiming205.end("Language inventory", "Loose story text", start);
      start=LaunchTiming205.begin("Language inventory", "Loose cinematic headers");
      int movies=menuOnly ? 0 : movieFiles(assets);
      LaunchTiming205.end("Language inventory", "Loose cinematic headers", start);
      if(isBase){stories=Math.max(stories,baseStories);movies=Math.max(movies,baseMovies);}
      result.put(code,new GameLocales149.Capability(GameLocales149.builtin150(code),text,menus,isBase,translated,voiceMissions,unit,stories,movies,roots.size(),expectedVoices,completeVoices));
      LaunchTiming205.end("Language inventory by locale", code, localeStart);
    }
    if (voiceIndex!=null) voiceIndex.save();
    if (menuOnly) LaunchTiming205.note("Language inventory", "Campaign completeness checks deferred to the language picker");
    LaunchTiming205.count("Language inventory", "Installed locale directories", overlays);
    if (overlays==0) LaunchTiming205.note("Language inventory", "No loose locale directories; overlay checks skipped");
    return Collections.unmodifiableMap(result);
  }
  private LocaleAvailability150(){}
}
