package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import org.json.*;

/** Installed presentation languages. These choices never replace gameplay data. */
final class GameLocales149 {
  static final String MEDIA_PREFERENCE = "media-language149";
  private static final String[] CODES = {"en","ru","de","es","es-MX","fr","it","pl","pt-BR","zh","zh-TW","ko","ja"};
  private static final String[] TAGS = {"enus","ruru","dede","eses","esmx","frfr","itit","plpl","ptbr","zhcn","zhtw","kokr","jajp"};
  private static final String[] BUILTIN = {"en","ru","de","es","fr","zh","zh-TW","ko","ja"};
  private static volatile Selection active;
  private static String inspectedIdentity;
  private static Selection inspected;
  private static volatile String textChoice="auto", mediaChoice="auto";
  private static volatile String campaignLanguage="en";
  private static volatile int[] captionSlots=new int[0];
  private static volatile Map<String,String> importedText=Collections.emptyMap();

  static String code(String value) {
    if(value==null)return "";
    String s=value.trim().replace('_','-').toLowerCase(Locale.ROOT);
    if(s.equals("auto"))return "auto";
    for(int i=0;i<CODES.length;i++)if(s.equals(CODES[i].toLowerCase(Locale.ROOT))||s.equals(TAGS[i]))return CODES[i];
    Locale locale=Locale.forLanguageTag(s);
    String lang=locale.getLanguage(), region=locale.getCountry(), script=locale.getScript();
    if(lang.equals("zh")) {
      if(script.equalsIgnoreCase("Hant"))return "zh-TW";
      if(script.equalsIgnoreCase("Hans"))return "zh";
      return Arrays.asList("TW","HK","MO").contains(region)?"zh-TW":"zh";
    }
    if(lang.equals("es")) {
      return Arrays.asList("419","MX","US","AR","BO","CL","CO","CR","CU","DO","EC","SV","GT",
          "HN","NI","PA","PY","PE","PR","UY","VE","BZ").contains(region)?"es-MX":"es";
    }
    if(lang.equals("pt"))return "pt-BR";
    for(String supported:CODES)if(supported.equals(lang))return supported;
    return "";
  }
  static String tag(String value) {
    String c=code(value);for(int i=0;i<CODES.length;i++)if(CODES[i].equals(c))return TAGS[i];return "";
  }
  static String languageName(String value) {
    switch(code(value)) {
      case "ru":return "Русский";case "de":return "Deutsch";case "es":return "Español";
      case "es-MX":return "Español (Latinoamérica)";case "fr":return "Français";
      case "it":return "Italiano";case "pl":return "Polski";case "pt-BR":return "Português (Brasil)";
      case "zh":return "简体中文";case "zh-TW":return "繁體中文";case "ko":return "한국어";case "ja":return "日本語";
      default:return "English";
    }
  }

  static String[] allCodes150(){return CODES.clone();}
  static boolean builtin150(String code){return Arrays.asList(BUILTIN).contains(code);}
  static final class Capability {
    final boolean appText,gameText,menuText,baseLanguage;
    final int campaignTextMissions,campaignVoiceMissions,unitVoiceFiles,storyFiles,movieFiles;
    final int expectedCampaignMissions,expectedVoiceMissions,completeVoiceMissions;
    Capability(boolean app,boolean text,boolean menu,boolean base,int campaign,int voices,int units,int stories,int movies,int expected,int expectedVoices,int completeVoices) {
      appText=app;gameText=text;menuText=menu;baseLanguage=base;campaignTextMissions=campaign;campaignVoiceMissions=voices;unitVoiceFiles=units;storyFiles=stories;movieFiles=movies;
      expectedCampaignMissions=expected;expectedVoiceMissions=expectedVoices;completeVoiceMissions=completeVoices;
    }
    boolean hasGameText(){return gameText;}
    boolean hasCampaign(){return campaignTextMissions>0||storyFiles>0;}
    boolean hasVoices(){return campaignVoiceMissions>0||unitVoiceFiles>0;}
    boolean hasAnyMedia(){return hasCampaign()||hasVoices();}
    String[] missing150(boolean textChoice) {
      ArrayList<String> missing=new ArrayList<>();
      if(textChoice){if(!gameText)missing.add("Game text");}
      else {
        if(campaignTextMissions<expectedCampaignMissions)missing.add("Campaign text");
        if(completeVoiceMissions<expectedVoiceMissions)missing.add("Campaign voices");
        if(unitVoiceFiles<3)missing.add("Unit voices");
      }
      return missing.toArray(new String[0]);
    }
  }

  static final class Selection {
    final File gameDirectory,generation;
    final String baseLanguage,campaignBaseLanguage,preferredText,preferredAudio;
    private final Set<String> text,media;
    private final Map<String,Capability> capabilities;
    private final Map<String,String> coreVoices;
    Selection(File game,File pack,String base,String campaignBase,String preferredText,String preferredAudio,Set<String> text,Set<String> media,Map<String,Capability> capabilities,Map<String,String> coreVoices) {
      this.gameDirectory=game;this.generation=pack;this.baseLanguage=base;this.campaignBaseLanguage=campaignBase;
      this.preferredText=preferredText;this.preferredAudio=preferredAudio;
      this.text=Collections.unmodifiableSet(new LinkedHashSet<>(text));this.media=Collections.unmodifiableSet(new LinkedHashSet<>(media));this.capabilities=capabilities;this.coreVoices=Collections.unmodifiableMap(coreVoices);
    }
    Capability capabilities150(String requested) {
      String c=code(requested);if(c.isEmpty()||c.equals("auto"))c=resolveMedia(requested);
      Capability found=capabilities.get(c);return found!=null?found:new Capability(false,false,false,false,0,0,0,0,0,0,0,0);
    }
    String[] missing150(String requested,boolean textChoice) {
      String c=code(requested);if(c.isEmpty()||c.equals("auto"))c=textChoice?resolveText(requested):resolveMedia(requested);
      return capabilities150(c).missing150(textChoice);
    }
    String[] textCodes() { LinkedHashSet<String> all=new LinkedHashSet<>(Arrays.asList(BUILTIN));all.addAll(text);return ordered(all); }
    String[] mediaCodes() { return ordered(media); }
    String[] mediaLabels() { String[] codes=mediaCodes(),labels=new String[codes.length];for(int i=0;i<codes.length;i++)labels[i]=languageName(codes[i]);return labels; }
    String resolveText(String requested) {
      String c=code(requested);if(c.isEmpty()||c.equals("auto"))c=!preferredText.isEmpty()?preferredText:baseLanguage;
      return choose(c,new LinkedHashSet<>(Arrays.asList(textCodes())));
    }
    String resolveMedia(String requested) {
      String c=code(requested);if(c.isEmpty()||c.equals("auto"))c=!preferredAudio.isEmpty()?preferredAudio:!campaignBaseLanguage.isEmpty()?campaignBaseLanguage:!preferredText.isEmpty()?preferredText:baseLanguage;
      if(!media.contains(c) && !media.contains(spanishAlternative(c)) && !media.contains("en")
          && media.contains(campaignBaseLanguage))return campaignBaseLanguage;
      return choose(c,media);
    }
    String[] textLocales(String requested) {
      String preferred=resolveText(requested);
      // A bundled Russian UI is preferable to substituting installed English
      // just because that user's separate campaign pack is English-only.
      return !text.contains(preferred)&&Arrays.asList(BUILTIN).contains(preferred)?new String[0]:chain(preferred,text);
    }
    String[] preferredCoreUnitFiles(String requested) {
      String code=resolveMedia(requested);
      ArrayList<String> paths=new ArrayList<>();
      for(Map.Entry<String,String> voice:coreVoices.entrySet())
        if(code.equals(voice.getValue()))paths.add(voice.getKey());
      return paths.toArray(new String[0]);
    }
    String[] mediaLocales(String requested) {
      String selected=resolveMedia(requested);
      LinkedHashSet<String> order=new LinkedHashSet<>();
      for(String c:new String[]{selected,spanishAlternative(selected),"en",campaignBaseLanguage}) {
        if(c.isEmpty())continue;
        if(media.contains(c))order.add(tag(c));
        // The native archive supplies any remaining assets at this point.
        if(c.equals(campaignBaseLanguage))break;
      }
      return order.toArray(new String[0]);
    }
  }
  private static String[] ordered(Set<String> values) { ArrayList<String> out=new ArrayList<>();for(String c:CODES)if(values.contains(c))out.add(c);return out.toArray(new String[0]); }
  private static String choose(String requested,Set<String> available) {
    if(available.contains(requested))return requested;
    String related=spanishAlternative(requested);
    if(available.contains(related))return related;
    if(available.contains("en"))return "en";
    for(String c:CODES)if(available.contains(c))return c;return "en";
  }
  private static String spanishAlternative(String c) {
    return "es".equals(c)?"es-MX":"es-MX".equals(c)?"es":"";
  }
  private static String[] chain(String preferred,Set<String> installed) {
    LinkedHashSet<String> out=new LinkedHashSet<>();
    if(installed.contains(preferred))out.add(tag(preferred));
    String related=spanishAlternative(preferred);if(installed.contains(related))out.add(tag(related));
    if(installed.contains("en"))out.add("enus");
    return out.toArray(new String[0]);
  }
  private static File regular(File root,String relative) {
    return LocaleAvailability150.file(root, relative);
  }
  static List<File> localizedAssets(File pack,String locale,String tail) {
    ArrayList<File> files=new ArrayList<>(3);
    for(String variant:new String[]{"","sd/","hd2/"}) {
      File f=regular(pack,"locales/"+locale+"/assets/"+variant+tail);
      if(f!=null)files.add(f);
    }
    return files;
  }
  private static boolean corePresent(File game) {
    if(game==null)return false;
    File dir=new File(game,"mpq"),files[]=dir.listFiles();if(files==null)return false;
    for(File f:files)if(f.isFile()&&f.length()>=32&&f.getName().equalsIgnoreCase("stardat.mpq"))return true;
    return false;
  }
  private static String identity(File game,File pack) {
    long start = LaunchTiming205.begin("Language cache", "List installation identity");
    StringBuilder b=new StringBuilder(String.valueOf(game)).append('|').append(pack);
    for(File dir:new File[]{game,game==null?null:new File(game,"mpq"),pack==null?null:new File(pack,"locales")}) {
      if(dir==null)continue;b.append('|').append(dir.lastModified());File[] files=dir.listFiles();
      if(files!=null){Arrays.sort(files,Comparator.comparing(File::getName));for(File f:files)b.append('|').append(f.getName()).append(':').append(f.length()).append(':').append(f.lastModified());}
    }
    if(pack!=null){File f=new File(pack,"locale-info149.json");b.append('|').append(f.length()).append(':').append(f.lastModified());}
    LaunchTiming205.end("Language cache", "List installation identity", start);
    return b.toString();
  }
  static Selection inspect(File game,File pack) {
    String key=identity(game,pack);
    synchronized(GameLocales149.class){
      if(key.equals(inspectedIdentity)&&inspected!=null) {
        LaunchTiming205.count("Language cache", "In-memory selection hits", 1);
        return inspected;
      }
    }
    Selection next=inspect150(game,pack,false);
    synchronized(GameLocales149.class){
      if(key.equals(inspectedIdentity)&&inspected!=null)return inspected;
      inspected=next;inspectedIdentity=key;return next;
    }
  }
  private static Selection inspect150(File game,File pack,boolean bindings) {
    return inspect150(game,pack,bindings,null,false);
  }

  private static Selection inspect150(File game,File pack,boolean bindings,File cache,boolean forceVoices) {
    return inspect150(game,pack,bindings,cache,forceVoices,false);
  }
  // The menu only needs the set of usable languages. Full completeness counts are
  // obtained by checkLanguageData150 before the language picker displays them.
  static Selection inspectForMenu210(File game, File pack, File cache) {
    if (pack == null) return inspectFresh150(game, null, cache);
    String key = identity(game, pack);
    Selection selection = inspect150(game, pack, true, cache, false, true);
    synchronized (GameLocales149.class) { inspected = selection; inspectedIdentity = key; }
    return selection;
  }
  private static Selection inspect150(File game,File pack,boolean bindings,File cache,boolean forceVoices,boolean menuOnly) {
    long probe=LaunchTiming205.begin("Language inventory", "Identify base text and campaign languages");
    String base=LocaleAvailability150.baseLanguage(game);
    String campaignBase=LocaleAvailability150.baseContentLanguage(game);
    LaunchTiming205.end("Language inventory", "Identify base text and campaign languages", probe);
    String preferredText="",preferredAudio="";
    long start = LaunchTiming205.begin("Language inventory", "Read imported locale preferences");
    File manifest=regular(pack,"locale-info149.json");
    if(manifest!=null&&manifest.length()<=1048576)try {
      JSONObject j=new JSONObject(new String(Files.readAllBytes(manifest.toPath()),StandardCharsets.UTF_8));
      if(j.optInt("schema")==149){preferredText=code(j.optString("preferredText"));preferredAudio=code(j.optString("preferredAudio"));}
    }catch(Exception unreadable){ /* Preferences are optional; file evidence decides availability. */ }
    LaunchTiming205.end("Language inventory", "Read imported locale preferences", start);
    Map<String,String> coreVoices=new LinkedHashMap<>();
    Map<String,Capability> capabilities=LocaleAvailability150.inspect(game,pack,campaignBase,bindings,cache,forceVoices,menuOnly,coreVoices);
    return selection(game,pack,base,campaignBase,preferredText,preferredAudio,capabilities,coreVoices);
  }

  private static Selection selection(File game,File pack,String base,String campaignBase,String preferredText,String preferredAudio,Map<String,Capability> capabilities,Map<String,String> coreVoices) {
    LinkedHashSet<String> text=new LinkedHashSet<>(),media=new LinkedHashSet<>();
    for(Map.Entry<String,Capability> entry:capabilities.entrySet()) {
      Capability available=entry.getValue();if(available.gameText||available.menuText)text.add(entry.getKey());
      if(available.hasAnyMedia())media.add(entry.getKey());
    }
    return new Selection(game,pack,base,campaignBase,preferredText,preferredAudio,text,media,capabilities,coreVoices);
  }
  /** Run on the I/O executor: exact campaign bindings can read large archives.
   * Do not hold the catalogue monitor while hashing; main-thread labels stay responsive. */
  static Selection inspectFresh150(File game,File pack) {
    String key=identity(game,pack);Selection next=inspect150(game,pack,true);
    synchronized(GameLocales149.class){inspected=next;inspectedIdentity=key;}
    return next;
  }
  // New installs can prime the inventory on the import worker before the UI refresh.
  static void warmCampaignVoices207(File game,File pack,File cacheDir) {
    if (game==null || pack==null || cacheDir==null) return;
    try {
      if (new File(pack,"locales").isDirectory()) inspectLoose207(game,pack,cacheDir,false);
    }
    catch (RuntimeException | OutOfMemoryError unavailable) { /* The next launch can rebuild this optional cache. */ }
  }

  static Selection refreshCampaignVoices207(File game,File pack,File cacheDir) {
    if (pack==null) return inspectFresh150(game,pack);
    return inspectLoose207(game,pack,cacheDir,true);
  }

  private static Selection inspectLoose207(File game,File pack,File cacheDir,boolean forceVoices) {
    String key=identity(game,pack);
    // Fresh loose evidence is authoritative even for same-size edits with a restored mtime.
    if (forceVoices) LocaleAvailability150.clearCachedEvidence();
    Selection next=inspect150(game,pack,true,cacheDir,forceVoices);
    synchronized(GameLocales149.class){inspected=next;inspectedIdentity=key;}
    return next;
  }

  // Classic capability evidence only reads the top-level campaign bundles and core MPQs.
  static Selection inspectFresh150(File game, File pack, File cacheDir) {
    if (game!=null && pack!=null) {
      LaunchTiming205.note("Language cache", "Loose language files use fresh checks (campaign voice counts may be reused)");
      return inspectLoose207(game,pack,cacheDir,false);
    }
    if (game == null || cacheDir == null) {
      LaunchTiming205.note("Language cache", "Classic language index unavailable (missing data or cache directory)");
      return inspectFresh150(game, pack);
    }
    byte[] stamp = classicStamp(game);
    if (stamp == null) {
      LaunchTiming205.note("Language cache", "Classic language index bypassed (file identity unavailable)");
      return inspectFresh150(game, pack);
    }
    File snapshot = new File(cacheDir, "classic-language-index-v1");
    String key = identity(game, null);
    long start = LaunchTiming205.begin("Language cache", "Read Classic language index");
    Selection saved = readClassic(snapshot, game, stamp);
    LaunchTiming205.end("Language cache", "Read Classic language index", start);
    if (saved != null) {
      LaunchTiming205.note("Language cache", "Classic language index hit; file inventory skipped");
      synchronized (GameLocales149.class) { inspected=saved; inspectedIdentity=key; }
      return saved;
    }
    LaunchTiming205.note("Language cache", "Classic language index miss; rebuilding inventory");
    LocaleAvailability150.clearCachedEvidence();
    Selection fresh = inspectFresh150(game, null);
    if (!fresh.baseLanguage.isEmpty() && Arrays.equals(stamp, classicStamp(game))) {
      start = LaunchTiming205.begin("Language cache", "Write Classic language index");
      writeClassic(snapshot, stamp, fresh);
      LaunchTiming205.end("Language cache", "Write Classic language index", start);
    }
    return fresh;
  }

  private static byte[] classicStamp(File game) {
    long timing = LaunchTiming205.begin("Language cache", "Check Classic archive identity");
    try { return readClassicStamp(game); }
    finally { LaunchTiming205.end("Language cache", "Check Classic archive identity", timing); }
  }

  private static byte[] readClassicStamp(File game) {
    // One stat per installed archive. A same-size replacement gets a different inode,
    // and an in-place edit with its mtime restored still changes ctime.
    try {
      ByteArrayOutputStream metadata = new ByteArrayOutputStream();
      try (DataOutputStream out = new DataOutputStream(metadata)) {
        out.writeUTF(game.getCanonicalPath());
        for (File folder : new File[]{game, new File(game, "mpq")}) {
          File[] files = folder.listFiles();
          if (files == null || Files.isSymbolicLink(folder.toPath())) return null;
          Arrays.sort(files, Comparator.comparing(File::getName));
          Set<String> names = new HashSet<>();
          for (File file : files) {
            String name = file.getName(), lower = name.toLowerCase(Locale.ROOT);
            if (folder.equals(game) ? !(name.startsWith("StarDroid-") && name.endsWith(".zip"))
                : !("stardat.mpq".equals(lower) || "broodat.mpq".equals(lower) || "patch_rt.mpq".equals(lower) || LocaleAvailability150.UNIT_VOICE_RECEIPT.equals(lower))) continue;
            if (!names.add(lower)) return null;
            Map<String,Object> attr = Files.readAttributes(file.toPath(),
                "unix:dev,ino,size,lastModifiedTime,ctime,isRegularFile", LinkOption.NOFOLLOW_LINKS);
            if (!Boolean.TRUE.equals(attr.get("isRegularFile")) || !file.canRead()) return null;
            if (metadata.size() > 32*1024) return null;
            out.writeUTF(name);
            out.writeLong(((Number)attr.get("dev")).longValue());
            out.writeLong(((Number)attr.get("ino")).longValue());
            out.writeLong(((Number)attr.get("size")).longValue());
            out.writeLong(((java.nio.file.attribute.FileTime)attr.get("lastModifiedTime")).to(java.util.concurrent.TimeUnit.NANOSECONDS));
            out.writeLong(((java.nio.file.attribute.FileTime)attr.get("ctime")).to(java.util.concurrent.TimeUnit.NANOSECONDS));
          }
          out.writeUTF("");
        }
      }
      return metadata.toByteArray();
    } catch (IOException | RuntimeException unavailable) { return null; }
  }

  private static Selection readClassic(File file, File game, byte[] stamp) {
    if (!file.isFile() || file.length() > 64*1024) return null;
    try (DataInputStream in = new DataInputStream(new java.util.zip.GZIPInputStream(new FileInputStream(file)))) {
      if (in.readInt() != stamp.length) return null;
      byte[] stored = new byte[stamp.length];
      in.readFully(stored);
      if (!Arrays.equals(stamp, stored)) return null;
      String base = in.readUTF(), campaignBase = in.readUTF();
      Map<String,Capability> caps = new LinkedHashMap<>();
      for (String code : CODES) {
        boolean baseContent = code.equals(campaignBase);
        caps.put(code, new Capability(builtin150(code), in.readBoolean(), baseContent, baseContent,
            in.readInt(), in.readInt(), in.readInt(), in.readInt(), in.readInt(), in.readInt(), in.readInt(), in.readInt()));
      }
      if (in.read() != -1) return null; // Also verifies the gzip checksum.
      return selection(game, null, base, campaignBase, "", "", Collections.unmodifiableMap(caps), Collections.emptyMap());
    } catch (IOException | RuntimeException invalid) { return null; }
  }

  private static void writeClassic(File file, byte[] stamp, Selection selection) {
    Path temp = null;
    try {
      temp = Files.createTempFile(file.getParentFile().toPath(), "classic-language-", ".tmp");
      try (DataOutputStream out = new DataOutputStream(new java.util.zip.GZIPOutputStream(Files.newOutputStream(temp)))) {
        out.writeInt(stamp.length);
        out.write(stamp);
        out.writeUTF(selection.baseLanguage);
        out.writeUTF(selection.campaignBaseLanguage);
        for (String code : CODES) {
          Capability cap = selection.capabilities.get(code);
          out.writeBoolean(cap.gameText);
          out.writeInt(cap.campaignTextMissions);
          out.writeInt(cap.campaignVoiceMissions);
          out.writeInt(cap.unitVoiceFiles);
          out.writeInt(cap.storyFiles);
          out.writeInt(cap.movieFiles);
          out.writeInt(cap.expectedCampaignMissions);
          out.writeInt(cap.expectedVoiceMissions);
          out.writeInt(cap.completeVoiceMissions);
        }
      }
      Files.move(temp, file.toPath(), StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
    } catch (IOException | RuntimeException unavailable) {
      LaunchTiming205.note("Language cache", "Classic index could not be saved");
    }
    finally { if (temp != null) try { Files.deleteIfExists(temp); } catch (IOException ignored) {} }
  }

  private static void add(JSONArray array,Set<String> out) {if(array!=null)for(int i=0;i<array.length();i++){String c=code(array.optString(i));if(!c.isEmpty()&&!c.equals("auto"))out.add(c);}}
  static Selection configure(File game,File pack,String text,String media) {
    Selection next=inspect(game,pack);textChoice=text==null?"auto":text;mediaChoice=media==null?"auto":media;active=next;
    captionSlots=captionCoreSlots(next,next.resolveText(textChoice));
    campaignLanguage=next.campaignBaseLanguage.isEmpty()?"en":next.campaignBaseLanguage;
    String[] locales=next.textLocales(textChoice);
    if (LaunchTiming205.current()!=null)
      LaunchTiming205.note("Language text", "Effective languages (text / media)  "
          + next.resolveText(textChoice) + " / " + next.resolveMedia(mediaChoice));
    if (next.generation == null || locales.length == 0)
      LaunchTiming205.note("Language text", "No imported overlay selected for UI captions");
    long start = LaunchTiming205.begin("Language text", "Apply installed stock strings");
    StockText143.selectInstalled149(next.generation,locales);
    LaunchTiming205.end("Language text", "Apply installed stock strings", start);
    start = LaunchTiming205.begin("Language text", "Apply imported menu captions");
    importedText=readMenuText(next.generation,locales);
    LaunchTiming205.end("Language text", "Apply imported menu captions", start);
    return next;
  }
  static String mediaCode() {Selection s=active;return s==null?GameLanguage.dataCode():s.resolveMedia(mediaChoice);}
  static String campaignCode() {return active==null?GameLanguage.dataCode():campaignLanguage;}
  static String campaignBaseCode192() {
    Selection s=active;return s==null?GameLanguage.dataCode():s.campaignBaseLanguage.isEmpty()?"en":s.campaignBaseLanguage;
  }
  static String textCode() {Selection s=active;return s==null?PortText.language:s.resolveText(textChoice);}
  static String[] mediaLocales() {Selection s=active;return s==null?new String[0]:s.mediaLocales(mediaChoice);}
  static File generation() {Selection s=active;return s==null?null:s.generation;}
  static void clear() {active=null;captionSlots=new int[0];campaignLanguage="en";importedText=Collections.emptyMap();StockText143.selectInstalled149(null,new String[0]);}

  static String installedText(String englishKey) {
    Map<String,String> labels=importedText;
    if(englishKey==null || labels.isEmpty())return null;
    String key=plainLabel(englishKey),value=labels.get(key);
    // RC3 speed captions include lowercase "slow" and "fast". Normalize only
    // these stock menu labels after lookup, so repeated font-localization passes
    // cannot turn them lowercase again. Map/player text is not title-cased.
    if(value!=null)switch(key) {
      case "slowest":case "slower":case "slow":case "normal":
      case "fast":case "faster":case "fastest":
        for(int at=0;at<value.length();) {
          int cp=value.codePointAt(at),next=at+Character.charCount(cp);
          if(cp>=32&&!Character.isWhitespace(cp)) {
            value=value.substring(0,at)+value.substring(at,next).toUpperCase(Locale.forLanguageTag(textCode()))+value.substring(next);
            break;
          }
          at=next;
        }
        break;
      default:break;
    }
    return value;
  }
  private static String plainLabel(String value) {return value.replaceAll("[\\x00-\\x09\\x0b-\\x1f]","").trim().toLowerCase(Locale.ROOT);}
  private static String menuValue(String value,boolean dispatch) {
    // Older caption-only packs may carry the explicit dispatch/color marker
    // even when their optional English table and layouts are missing.
    if((dispatch&&!value.isEmpty())||(value.length()>1&&value.charAt(0)>=32&&value.charAt(1)==4))value=value.substring(1);
    return value.replaceAll("[\\x00-\\x09\\x0b-\\x1f]","").trim();
  }
  private static Set<String> menuHotkeys192(File pack,String locale,Set<String> keys) {
    long start = LaunchTiming205.begin("Language text", "Locate and parse menu hotkey layouts");
    Set<String> result=new HashSet<>(),names=new LinkedHashSet<>();
    for(String key:keys) {
      int dash=key.lastIndexOf('-');String name=dash<0?key:key.substring(0,dash);
      if(name.matches("[a-z0-9_]{1,80}"))names.add(name);
      if(names.size()>=128)break;
    }
    // Bound both metadata count and bytes. Shared layouts are also used by
    // installed translations that only supply their own RC3 caption table.
    long budget=8*1024*1024;
    for(String name:names)for(String prefix:new String[]{"locales/"+locale+"/assets/rez/",
        "locales/"+locale+"/assets/sd/rez/","rez/","sd/rez/"}) {
      File file=regular(pack,prefix+name+".ui.json");
      if(file==null||file.length()>2*1024*1024||file.length()>budget)continue;
      budget-=file.length();
      try {result.addAll(ClassicLayouts140.hotkeyLabels192(Files.readAllBytes(file.toPath())));}
      catch(Exception invalid){ /* A malformed optional layout does not erase captions. */ }
    }
    LaunchTiming205.end("Language text", "Locate and parse menu hotkey layouts", start);
    return result;
  }
  private static Map<String,String> readMenuText(File pack,String[] locales) {
    if (pack == null || locales.length == 0) return Collections.emptyMap();
    Map<String,String> out=new LinkedHashMap<>();
    List<File> english=localizedAssets(pack,"enus","rez/rc3.json");
    Map<String,String> source=new LinkedHashMap<>(InstalledLanguageKeys149.MENU),englishValues=Collections.emptyMap();
    File englishSource = null;
    for(File sourceFile:english)try {
      if(sourceFile.length()>2*1024*1024)continue;
      englishValues=ClassicLayouts140.labels(Files.readAllBytes(sourceFile.toPath()));
      if(!englishValues.isEmpty()) { englishSource=sourceFile; break; }
    }catch(Exception invalid){ /* Built-in stable keys still support other locales. */ }
    Set<String> keys=new LinkedHashSet<>(source.keySet());keys.addAll(englishValues.keySet());
    Set<String> dispatch=menuHotkeys192(pack,"enus",keys);
    for(Map.Entry<String,String> row:englishValues.entrySet()) {
      String stable=source.get(row.getKey()),raw=row.getValue();
      // The reference caption can prove a dispatch byte when the source pack
      // omitted its layouts. Do not guess from letters such as f, r or p.
      if(stable!=null&&raw.length()>1&&!plainLabel(raw).equals(plainLabel(stable))
          &&plainLabel(raw.substring(1)).equals(plainLabel(stable)))dispatch.add(row.getKey());
    }
    for(Map.Entry<String,String> row:englishValues.entrySet())
      source.putIfAbsent(row.getKey(),menuValue(row.getValue(),dispatch.contains(row.getKey())));
    String preferred=locales.length==0?"":code(locales[0]);
    for(String locale:locales) {
      // Missing/empty installed captions must not erase buttons or override
      // an available bundled translation with another language's caption.
      if(!locale.equals(locales[0])&&!preferred.equals("en")&&Arrays.asList(BUILTIN).contains(preferred))continue;
      for(File selected:localizedAssets(pack,locale,"rez/rc3.json"))try {
        if(selected.length()>2*1024*1024)continue;
        Map<String,String> values=selected.equals(englishSource)?englishValues:ClassicLayouts140.labels(Files.readAllBytes(selected.toPath()));
        Set<String> localDispatch=dispatch;
        if (!locale.equals("enus")) {
          localDispatch=new HashSet<>(dispatch);
          localDispatch.addAll(menuHotkeys192(pack,locale,keys));
        }
        for(Map.Entry<String,String> row:source.entrySet()) {
          String raw=values.get(row.getKey()),key=plainLabel(row.getValue());
          if(raw==null)continue;String value=menuValue(raw,localDispatch.contains(row.getKey()));
          if(!value.isEmpty()&&!key.isEmpty()&&key.length()<=160&&!key.contains("%"))out.putIfAbsent(key,value);
        }
      }catch(Exception invalid){ /* Try the next installed translation. */ }
    }
    return Collections.unmodifiableMap(out);
  }

  static File mediaFile(String logical) {
    List<File> candidates=mediaFiles(logical);return candidates.isEmpty()?null:candidates.get(0);
  }
  static String mediaText(String logical,int maximum) {
    for(File candidate:mediaFiles(logical))try {
      if(candidate.length()>maximum)continue;
      byte[] data=Files.readAllBytes(candidate.toPath());
      return decodeMediaText151(candidate,data);
    }catch(IOException unreadable){ /* Use the next installed file. */ }
    return null;
  }
  static String decodeMediaText151(File candidate,byte[] data) {
    Selection current=active;String actual=mediaCode();
    if(current!=null&&current.generation!=null) {
      String relative=current.generation.toPath().relativize(candidate.toPath()).toString().replace('\\','/');
      String[] parts=relative.split("/");if(parts.length>2&&parts[0].equals("locales"))actual=code(parts[1]);
    }
    if (data.length >= 2) {
      if ((data[0]&255)==255 && (data[1]&255)==254) return new String(data,2,data.length-2,StandardCharsets.UTF_16LE);
      if ((data[0]&255)==254 && (data[1]&255)==255) return new String(data,2,data.length-2,StandardCharsets.UTF_16BE);
    }
    return NativeScenarioText.decode(data,0,data.length,GameLanguage.charsetFor116(actual));
  }
  // Displayed campaign captions follow the text setting. Loose caption files
  // are usable even if this language has no speech pack or unit-name table.
  static String[] captionLocales() {
    Selection s = active;
    if (s == null) return new String[0];
    String selected = code(textChoice);
    if (selected.isEmpty() || selected.equals("auto")) selected = s.resolveText(textChoice);
    LinkedHashSet<String> order = new LinkedHashSet<>();
    order.add(tag(selected));
    String related = spanishAlternative(selected);
    if (!related.isEmpty()) order.add(tag(related));
    return order.toArray(new String[0]);
  }

  // Core MPQs sometimes supply localized history tables and story scripts
  // while the campaign CD uses another language. Probe only matching cores.
  static int[] captionCoreSlots() {return captionSlots;}
  private static int[] captionCoreSlots(Selection s,String selected) {
    if (s.gameDirectory == null) return new int[0];
    String[] archives = {"stardat.mpq", "broodat.mpq", "patch_rt.mpq"};
    int[] order = new int[3];
    int count = 0;
    for (int slot = 2; slot >= 0; slot--) {
      if (selected.equals(LocaleAvailability150.coreLanguage(s.gameDirectory, archives[slot])))
        order[count++] = slot;
    }
    return Arrays.copyOf(order, count);
  }

  static List<File> campaignTitleFiles(String opening) {
    LinkedHashSet<File> result = new LinkedHashSet<>();
    String plain = StoryScript151.asset(opening);
    if (generation() == null) return new ArrayList<>();
    for (String locale : captionLocales()) {
      result.addAll(localizedAssets(generation(), locale, "rez/gluhist.json"));
      result.addAll(localizedAssets(generation(), locale, "rez/gluhist.tbl"));
      if (plain.startsWith("rez/") && plain.endsWith(".txt")) {
        result.addAll(localizedAssets(generation(), locale, plain));
        result.addAll(localizedAssets(generation(), locale, plain.substring(0, plain.length() - 4) + "_hd.txt"));
      }
    }
    return new ArrayList<>(result);
  }

  static List<File> storyFiles151(String opening,boolean hd) {
    ArrayList<File> candidates=new ArrayList<>();Selection s=active;
    if(s==null||s.generation==null||opening==null)return candidates;
    String plain=StoryScript151.asset(opening);if(!plain.startsWith("rez/")||!plain.endsWith(".txt"))return candidates;
    String modern=plain.replaceFirst("\\.txt$","_hd.txt");
    // Exhaust the selected language's SD and HD variants before English.
    // A translated original script must beat an English illustrated script.
    for(String locale:captionLocales()) {
      for(String variant:hd?new String[]{modern,plain}:new String[]{plain,modern})
        for(String prefix:new String[]{"","sd/","hd2/"}) {
          File file=regular(s.generation,"locales/"+locale+"/assets/"+prefix+variant);
          if(file!=null && !englishStoryCopy(s.generation,locale,prefix+variant,file))candidates.add(file);
        }
      // The caller already has the original base-language script. If none of
      // these variants works, use that script before another unrelated locale.
      if(code(locale).equals(s.campaignBaseLanguage.isEmpty()?"en":s.campaignBaseLanguage))break;
    }
    return candidates;
  }
  private static boolean englishStoryCopy(File root,String locale,String relative,File candidate) {
    if ("enus".equals(locale) || candidate.length()>262144) return false;
    File english=regular(root,"locales/enus/assets/"+relative);
    if (english==null || english.length()!=candidate.length()) return false;
    try {return Arrays.equals(Files.readAllBytes(candidate.toPath()),Files.readAllBytes(english.toPath()));}
    catch (IOException unavailable) {return false;}
  }

  static String classicStory151(String opening,String original) {
    for(File file:storyFiles151(opening,false))try {
      if(file.length()>262144)continue;
      return StoryScript151.classic(decodeMediaText151(file,Files.readAllBytes(file.toPath())),original);
    }catch(IOException|IllegalArgumentException unavailable){ /* Try the next usable installed script. */ }
    return original;
  }
  static List<File> mediaFiles(String logical) {
    ArrayList<File> candidates=new ArrayList<>();
    Selection s=active;if(s==null||s.generation==null||logical==null)return candidates;
    String path=logical.replace('\\','/').toLowerCase(Locale.ROOT);
    if(path.startsWith("locales/")||path.startsWith("classic-webm/"))return candidates;
    String movie=path.replaceFirst("^(sd/|hd2/)","");
    boolean cinematic=movie.startsWith("smk/")&&(movie.endsWith(".webm")||movie.endsWith(".srt"));
    LinkedHashSet<String> locales = new LinkedHashSet<>();
    if (movie.endsWith(".srt")) {
      Collections.addAll(locales, captionLocales());
      locales.add("enus");
    } else Collections.addAll(locales, s.mediaLocales(mediaChoice));
    for(String tag:locales) {
      String prefix="locales/"+tag+"/assets/";
      if(cinematic) {
        // Exhaust this language's asset variants before falling back to English.
        LinkedHashSet<String> variants=new LinkedHashSet<>(Arrays.asList(path,movie,"sd/"+movie,"hd2/"+movie));
        for(String variant:variants){File file=regular(s.generation,prefix+variant);if(file!=null)candidates.add(file);}
        continue;
      }
      File file=regular(s.generation,prefix+path);if(file!=null)candidates.add(file);
      if(!path.startsWith("sd/")&&!path.startsWith("hd2/")){
        for(String variant:new String[]{"sd/","hd2/"}){
          file=regular(s.generation,prefix+variant+path);if(file!=null)candidates.add(file);
        }
      }
    }
    return candidates;
  }
  static File campaignSource(File game,String filename) {
    Selection s=active;File original=ProjectFiles.existing(game,filename);
    if(s!=null&&s.generation!=null)for(String locale:s.mediaLocales(mediaChoice)) {
      String requested=s.resolveMedia(mediaChoice),current=code(locale);
      String base=s.campaignBaseLanguage.isEmpty()?"en":s.campaignBaseLanguage;
      // The original campaign is also an installed language source. Prefer it
      // at its place in the fallback chain, instead of skipping past English
      // base maps into an unrelated localized overlay after an English choice.
      if(original.isFile()&&!current.equals(requested)
          &&(requested.equals(base)||current.equals(base)))break;
      File candidate=boundCampaignSource(s,original,filename,locale);
      if(candidate!=null)return candidate;
    }
    if(s!=null&&isCampaign(filename))campaignLanguage=campaignBaseCode192();
    return original;
  }

  private static File boundCampaignSource(Selection s,File original,String filename,String locale) {
    String directory="locales/"+locale+"/game/";
    File candidate=regular(s.generation,directory+filename);
    File binding=regular(s.generation,directory+filename+".base-sha256");
    if(candidate==null||binding==null||binding.length()>80||!original.isFile())return null;
    try {
      String expected=new String(Files.readAllBytes(binding.toPath()),StandardCharsets.US_ASCII).trim();
      if(!expected.matches("[0-9a-f]{64}")||!expected.equals(hash(original)))return null;
      if(isCampaign(filename)) {
        // A voice-only projection still uses the baseline map's text encoding.
        campaignLanguage=campaignBaseCode192();
        File encoding=regular(s.generation,directory+filename+".text-language149");
        if(encoding!=null&&encoding.length()<=32) {
          String actual=code(new String(Files.readAllBytes(encoding.toPath()),StandardCharsets.US_ASCII).trim());
          if(!actual.isEmpty()&&!actual.equals("auto"))campaignLanguage=actual;
        }
      }
      return candidate;
    } catch(IOException unavailable){return null;}
  }

  interface CampaignLoader { void load(File source,boolean rebuild) throws Exception; }

  static void loadCampaign(File game,int mission,CampaignLoader loader) throws Exception {
    String filename=CampaignData.filename(CampaignCatalog.id(mission));
    File original=ProjectFiles.existing(game,filename);
    File selected=campaignSource(game,filename);
    IllegalStateException failure;
    try {loader.load(selected,false);return;}
    catch(IllegalStateException e) {if(!missingCampaignChunk(e))throw e;failure=e;}
    // A stale compact cache may survive an interrupted write on an SD card.
    // Rebuild it from the installed mission before trying another translation.
    try {loader.load(selected,true);return;}
    catch(IllegalStateException e) {if(!missingCampaignChunk(e))throw e;failure=e;}
    if(!selected.equals(original)&&original.isFile()) {
      campaignLanguage=campaignBaseCode192();
      try {loader.load(original,false);return;}
      catch(IllegalStateException e) {if(!missingCampaignChunk(e))throw e;failure.addSuppressed(e);}
    }
    Selection s=active;
    if(s!=null&&s.generation!=null)for(String locale:TAGS) {
      File candidate=boundCampaignSource(s,original,filename,locale);
      if(candidate==null||candidate.equals(selected))continue;
      try {loader.load(candidate,false);return;}
      catch(IllegalStateException e) {if(!missingCampaignChunk(e))throw e;failure.addSuppressed(e);}
    }
    throw new IllegalStateException(CampaignCatalog.title(mission)+"\n"+failure.getMessage(),failure);
  }

  private static boolean missingCampaignChunk(IllegalStateException error) {
    return error.getMessage()!=null&&error.getMessage().startsWith("map is missing required chunk");
  }
  // A verified localized projection has already been checked against the
  // original bundle by campaignSource. A stale binding identifies a changed
  // original. Older installations may have only loose recordings.
  static int stockAudioBinding(File original, File chosen) {
    if (!chosen.equals(original)) return 1;
    Selection s = active;
    if (s == null || s.generation == null || !original.isFile()) return 0;
    boolean known = false;
    String filename = ProjectFiles.currentName(original.getName());
    for (String tag : TAGS) {
      File binding = regular(s.generation, "locales/"+tag+"/game/"+filename+".base-sha256");
      if (binding == null || binding.length() > 80) continue;
      try {
        String expected = new String(Files.readAllBytes(binding.toPath()), StandardCharsets.US_ASCII).trim();
        if (!expected.matches("[0-9a-f]{64}")) continue;
        known = true;
        if (expected.equals(hash(original))) return 1;
      } catch (IOException ignored) { }
    }
    return known ? -1 : 0;
  }
  private static boolean isCampaign(String filename) {
    for(Object[] row:CampaignCatalog.ALL)if(filename.equals(CampaignData.filename(CampaignCatalog.id((Integer)row[0]))))return true;
    return false;
  }
  private static final Map<String,String> hashes=new LinkedHashMap<String,String>(){protected boolean removeEldestEntry(Map.Entry<String,String> e){return size()>100;}};
  static String cachedHash150(File f) {
    synchronized(hashes){return f==null?null:hashes.get(f.getAbsolutePath()+':'+f.length()+':'+f.lastModified());}
  }
  static String hash(File f)throws IOException {
    String key=f.getAbsolutePath()+':'+f.length()+':'+f.lastModified(),old;
    synchronized(hashes){old=hashes.get(key);}if(old!=null) {
      LaunchTiming205.count("Language inventory", "Campaign digest cache hits", 1);
      return old;
    }
    long start = LaunchTiming205.begin("Language inventory", "Read and hash campaign bundles");
    long bytesRead = 0;
    try {
      java.security.MessageDigest digest=java.security.MessageDigest.getInstance("SHA-256");
      try(InputStream in=new FileInputStream(f)){byte[] b=new byte[65536];for(int n;(n=in.read(b))!=-1;) { digest.update(b,0,n); bytesRead+=n; }}
      StringBuilder out=new StringBuilder();for(byte b:digest.digest())out.append(String.format(Locale.ROOT,"%02x",b&255));
      String value=out.toString();synchronized(hashes){hashes.put(key,value);}return value;
    }catch(java.security.NoSuchAlgorithmException impossible){throw new AssertionError(impossible);}
    finally {
      LaunchTiming205.count("Language inventory", "Campaign bytes hashed", bytesRead);
      LaunchTiming205.end("Language inventory", "Read and hash campaign bundles", start);
    }
  }
  private GameLocales149(){}
}
