package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.nio.file.attribute.FileTime;
import java.security.*;
import java.util.*;
import java.util.concurrent.TimeUnit;
import java.util.zip.*;

/** Only the two campaign speech counts are reusable. The rest of language selection stays live. */
final class CampaignVoiceIndex207 {
  private static final String GROUP = "Language cache";
  private static final String[] VARIANTS = {"", "sd", "hd2"};
  private static final int VERSION = 20701;
  private final File game, pack, snapshot;
  private final String base;
  private final Map<String,LocaleAvailability150.Bundle> campaigns;
  private final Set<String> parents = new TreeSet<>();
  private final Map<String,int[]> totals = new LinkedHashMap<>();
  private final byte[] before;
  private boolean hit;

  CampaignVoiceIndex207(File game, File pack, File cache, String base,
                        Map<String,LocaleAvailability150.Bundle> campaigns, boolean force) {
    this.game=game;
    this.pack=pack;
    this.base=base;
    this.campaigns=campaigns;
    this.snapshot = cache == null ? null : new File(cache, "campaign-voice-index207.gz");
    // Only a completed generation is eligible. A failed or in-progress import never publishes evidence.
    byte[] stamp = null;
    if (cache != null && game != null && pack != null && !campaigns.isEmpty()
        && ImportGeneration160.current(pack)) {
      for (LocaleAvailability150.Bundle campaign : campaigns.values())
        for (String path : campaign.voices) {
          int slash=path.lastIndexOf('/');
          if (path.length()<=1024 && safePath(path)) parents.add(slash < 0 ? "" : path.substring(0,slash));
        }
      stamp = stamp();
    }
    before=stamp;
    if (before != null) {
      if (!force) hit=read();
      if (!hit) {
        totals.clear();
        LocaleAvailability150.clearCachedVoiceHeaders207();
      }
      LaunchTiming205.note(GROUP, hit ? "Campaign voice inventory hit" : "Campaign voice inventory rebuilt");
    }
  }

  static boolean safePath(String path) {
    if (path.indexOf(':')>=0 || path.indexOf('\0')>=0 || path.startsWith("/") || path.endsWith("/")) return false;
    for (String part : path.split("/", -1))
      if (part.isEmpty() || part.equals(".") || part.equals("..")) return false;
    return true;
  }

  int[] get(String locale) { return hit ? totals.get(locale) : null; }

  void remember(String locale, int voiced, int complete) {
    if (!hit && before!=null) totals.put(locale,new int[]{voiced,complete});
  }

  private static void metadata(DataOutputStream out, Map<String,Object> attr) throws IOException {
    out.writeLong(((Number)attr.get("dev")).longValue());
    out.writeLong(((Number)attr.get("ino")).longValue());
    out.writeLong(((FileTime)attr.get("lastModifiedTime")).to(TimeUnit.NANOSECONDS));
    out.writeLong(((FileTime)attr.get("ctime")).to(TimeUnit.NANOSECONDS));
    out.writeLong(((Number)attr.get("size")).longValue());
  }

  private static Map<String,Object> stat(File file) throws IOException {
    return Files.readAttributes(file.toPath(), "unix:dev,ino,ctime,lastModifiedTime,size,isDirectory,isSymbolicLink",LinkOption.NOFOLLOW_LINKS);
  }

  // Every ancestor is visited before its child. A missing branch costs one lookup
  // regardless of how many WAVs its missions reference. Adding/removing/renaming a
  // file changes its parent's timestamps. Switching generations changes the root.
  private static boolean directory(File dir, Set<File> known, Set<File> present, DataOutputStream out) throws IOException {
    if (!known.add(dir)) return present.contains(dir);
    if (known.size()>65536) throw new IOException("Directory stamp too large");
    if (dir.getParentFile()!=null && known.contains(dir.getParentFile()) && !present.contains(dir.getParentFile())) return false;
    try {
      Map<String,Object> a=stat(dir);
      if (Boolean.TRUE.equals(a.get("isSymbolicLink"))) throw new IOException("Mutable directory link");
      if (!Boolean.TRUE.equals(a.get("isDirectory"))) return false;
      present.add(dir);
      out.writeUTF(dir.getPath());
      metadata(out,a);
      return true;
    } catch (NoSuchFileException missing) { return false; }
  }

  private byte[] stamp() {
    try (LaunchTiming205.Span t=LaunchTiming205.span(GROUP,"Check campaign voice inventory identity")) {
      MessageDigest digest=MessageDigest.getInstance("SHA-256");
      try (DataOutputStream out=new DataOutputStream(new DigestOutputStream(new OutputStream() {
        @Override public void write(int value) {}
        @Override public void write(byte[] bytes,int offset,int length) {}
      },digest))) {
        out.writeInt(VERSION);
        out.writeUTF(game.getCanonicalPath());
        out.writeUTF(pack.getCanonicalPath());
        out.writeUTF(base);
        metadata(out,stat(new File(pack,ImportGeneration160.RECEIPT)));
        for (Map.Entry<String,LocaleAvailability150.Bundle> campaign : campaigns.entrySet()) {
          out.writeUTF(campaign.getKey());
          out.writeInt(campaign.getValue().voices.size());
          for (String path : campaign.getValue().voices) {
            if (path.length()>1024 || !safePath(path)) return null;
            out.writeUTF(path);
          }
        }
        // App-private generation payloads are immutable after publication. Removable
        // storage is independently writable, so also guard in-place edits to loose audio.
        File cache=snapshot.getParentFile().getCanonicalFile();
        File data=game.getCanonicalFile();
        boolean mutable=!("files".equals(data.getName()) && "cache".equals(cache.getName())
            && data.getParentFile().equals(cache.getParentFile()) && pack.getCanonicalFile().toPath().startsWith(data.toPath()));
        Set<File> known=new HashSet<>(), present=new HashSet<>(), leaves=new LinkedHashSet<>();
        if (!directory(pack,known,present,out)) return null;
        File locales=new File(pack,"locales");
        if (directory(locales,known,present,out)) for (String code:GameLocales149.allCodes150()) {
          if (code.equals(base)) continue;
          File locale=new File(locales,GameLocales149.tag(code));
          if (!directory(locale,known,present,out)) continue;
          File assets=new File(locale,"assets");
          if (!directory(assets,known,present,out)) continue;
          for (String prefix:VARIANTS) {
            File variant=prefix.isEmpty()?assets:new File(assets,prefix);
            if (!directory(variant,known,present,out)) continue;
            // The existence of a campaign directory also gates non-campaign paths in mixed manifests.
            directory(new File(variant,"campaign"),known,present,out);
            for (String parent:parents) {
              File dir=variant;
              if (!parent.isEmpty()) for (String part:parent.split("/")) {
                dir=new File(dir,part);
                if (!directory(dir,known,present,out)) break;
              }
              if (mutable && present.contains(dir)) leaves.add(dir);
            }
          }
        }
        int files=0;
        for (File dir:leaves) {
          String[] entries=dir.list();
          if (entries==null) return null;
          Arrays.sort(entries);
          for (String name:entries) {
            String lower=name.toLowerCase(Locale.ROOT);
            if (!lower.endsWith(".wav") && !lower.endsWith(".ogg")) continue;
            if (++files>65536) return null;
            out.writeUTF(dir.getPath());out.writeUTF(name);
            metadata(out,stat(new File(dir,name)));
          }
        }
        LaunchTiming205.count(GROUP,"Campaign voice directories fingerprinted",present.size());
        if (mutable) LaunchTiming205.count(GROUP,"Mutable audio files fingerprinted",files);
      }
      return digest.digest();
    } catch (IOException | RuntimeException | NoSuchAlgorithmException unavailable) { return null; }
  }

  private boolean read() {
    if (!Files.isRegularFile(snapshot.toPath(),LinkOption.NOFOLLOW_LINKS) || snapshot.length()>2048) return false;
    try (DataInputStream in=new DataInputStream(new GZIPInputStream(new FileInputStream(snapshot)))) {
      if (in.readInt()!=VERSION) return false;
      byte[] stored=new byte[before.length];in.readFully(stored);
      if (!Arrays.equals(stored,before)) return false;
      for (String code:GameLocales149.allCodes150()) {
        int voiced=in.readInt(), complete=in.readInt();
        if (complete<0 || voiced<complete || voiced>campaigns.size()) return false;
        totals.put(code,new int[]{voiced,complete});
      }
      return in.read()==-1;
    } catch (IOException | RuntimeException invalid) { return false; }
  }

  void save() {
    if (before==null || hit || !Arrays.equals(before,stamp())) return;
    Path temp=null;
    try {
      temp=Files.createTempFile(snapshot.getParentFile().toPath(),"campaign-voice-",".tmp");
      try(DataOutputStream out=new DataOutputStream(new GZIPOutputStream(Files.newOutputStream(temp)))) {
        out.writeInt(VERSION);out.write(before);
        for (String code:GameLocales149.allCodes150()) {
          int[] v=totals.get(code);out.writeInt(v==null?0:v[0]);out.writeInt(v==null?0:v[1]);
        }
      }
      Files.move(temp,snapshot.toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);
    } catch (IOException | RuntimeException unavailable) { LaunchTiming205.note(GROUP,"Campaign voice inventory could not be saved"); }
    finally { if (temp!=null) try { Files.deleteIfExists(temp); } catch (IOException ignored) {} }
  }
}
