package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.security.*;
import java.util.*;
import java.util.zip.*;

/** Persistent custom map collection; imports remain bounded and never use ZIP paths. */
final class NativeMaps {
  static final int MAX_MAP = 64 * 1024 * 1024, MAX_COUNT = 10000, MAX_ENTRIES = 50000;
  static final long MAX_BATCH = 8L * 1024 * 1024 * 1024, STORAGE_RESERVE = 64L * 1024 * 1024;
  private static final Map<String,String> labels = new java.util.concurrent.ConcurrentHashMap<String,String>();
  interface Progress { void update(int complete, int total); }
  interface ReadProgress { void update(long bytes, int maps); }
  interface Validator {
    void check(File map) throws Exception;
    default void installed(File map) throws Exception {}
  }
  static final class Imported {
    int accepted, rejected, duplicates; File first; String failure = ""; List<File> collection;
    final List<File> installed=new ArrayList<>();
  }
  static Imported importMaps(List<Staged> maps, File files, Validator validator, Progress progress) {
    Imported result = new Imported();
    Set<File> known=new HashSet<>(list(files));
    Set<File> acceptedFiles=new HashSet<>();
    try {
      for (Staged map : maps) {
        try {
          validator.check(map.file);
          File installed = install(map, files, true);
          validator.installed(installed);
          if (result.first == null) result.first = installed;
          if(!known.add(installed))result.duplicates++;
          if(acceptedFiles.add(installed))result.installed.add(installed);
          result.accepted++;
        } catch (Exception e) {
          result.rejected++;
          // Identify the rejected member; a pack may be partly valid. Retain
          // the first failure rather than replacing it with an unnamed count.
          if(result.failure.isEmpty()) {
            String message=e.getMessage();if(message==null||message.trim().isEmpty())message=e.getClass().getSimpleName();
            String name=map.sourceName112==null?map.name:map.sourceName112;
            name=name.replaceAll("[\\p{Cntrl}]"," ");if(name.length()>180)name="..."+name.substring(name.length()-177);
            result.failure=name+": "+message;
          }
        }
        finally { map.file.delete(); }
        int done = result.accepted + result.rejected;
        if (done % 25 == 0 || done == maps.size()) progress.update(done, maps.size());
      }
    } finally { for (Staged map : maps) map.file.delete(); }
    result.collection = list(files); return result;
  }
  static void storage(File cache) throws IOException {
    if (cache.getUsableSpace() < STORAGE_RESERVE) throw new IOException("Not enough storage to import maps.");
  }
  static boolean isMap(String name) {
    String n = name.toLowerCase(Locale.ROOT);
    return n.endsWith(".scm") || n.endsWith(".scx");
  }
  static final class Staged {
    final File file; final String name, sourceName112;
    Staged(File file, String name) { this(file,name,name); }
    Staged(File file,String name,String source) { this.file=file;this.name=name;sourceName112=source; }
  }
  static List<Staged> stage(InputStream stream, String name, File cache) throws IOException {
    return stage(stream,name,cache,null);
  }
  static List<Staged> stage(InputStream stream, String name, File cache, ReadProgress progress) throws IOException {
    ArrayList<Staged> result = new ArrayList<Staged>();
    try (BufferedInputStream in = new BufferedInputStream(stream)) {
      storage(cache);
      in.mark(4); int a = in.read(), b = in.read(); in.reset();
      if (a == 'P' && b == 'K') {
        ZipInputStream zip = new ZipInputStream(in); ZipEntry entry; long total = 0; int entries = 0;
        while ((entry = zip.getNextEntry()) != null) {
          if (++entries > MAX_ENTRIES) throw new IOException("Too many entries in map pack.");
          // Bound even ignored files: ZIPs may contain unrelated huge payloads.
          boolean map = !entry.isDirectory() && isMap(entry.getName());
          if (map && result.size() >= MAX_COUNT) throw new IOException("Import up to 10000 maps at once.");
          File target = map ? File.createTempFile("map-import-", ".scx", cache) : null;
          if (map) result.add(new Staged(target, new File(entry.getName().replace('\\','/')).getName(),entry.getName()));
          try (OutputStream out = map ? new FileOutputStream(target) : new ByteArrayOutputStream(0)) {
            byte[] buffer = new byte[65536]; int count; long size = 0;
            while ((count = zip.read(buffer)) != -1) {
              total += count; size += count;
              if (total > MAX_BATCH) throw new IOException("Map pack exceeds 8 GiB.");
              if (map && size > MAX_MAP) throw new IOException("Map exceeds 64 MB.");
              if (map && size % (1024*1024) < count) storage(cache);
              if (map) out.write(buffer, 0, count);
              if(progress!=null && total % (1024*1024) < count)progress.update(total,result.size());
            }
          }
          zip.closeEntry();
          if(progress!=null && (entries%25==0 || map))progress.update(total,result.size());
        }
      } else {
        if (!isMap(name)) throw new IOException("Choose a .scm, .scx, or ZIP map pack.");
        File target = File.createTempFile("map-import-", ".scx", cache);
        result.add(new Staged(target, name));
        try (OutputStream out = new FileOutputStream(target)) {
          byte[] buffer = new byte[65536]; int count; long size = 0;
          while ((count = in.read(buffer)) != -1) {
            size += count; if (size > MAX_MAP) throw new IOException("Map exceeds 64 MB.");
            if (size % (1024*1024) < count) storage(cache);
            out.write(buffer, 0, count);
            if(progress!=null && size % (1024*1024) < count)progress.update(size,1);
          }
          if(progress!=null)progress.update(size,1);
        }
      }
      if (result.isEmpty()) throw new IOException("No .scm or .scx maps in this ZIP.");
      return result;
    } catch (IOException e) { for (Staged map : result) map.file.delete(); throw e; }
  }
  static File install(Staged staged, File files) throws Exception { return install(staged, files, false); }
  /** Install one unchanged bundled map after checking the pinned author-file digest.
   * The caller owns the stream; the ordinary importer still stores complete MPQs,
   * including embedded sounds, rather than extracting/repacking their scenario.
   */
  static File installBundled(InputStream source, String name, String expectedSha256,
      long expectedBytes, File files, File cache) throws IOException {
    if (!isMap(name) || name.indexOf('/') >= 0 || name.indexOf('\\') >= 0 ||
        !expectedSha256.matches("[0-9a-f]{64}") || expectedBytes < 1 || expectedBytes > MAX_MAP)
      throw new IOException("Invalid bundled map manifest.");
    File target = new File(new File(files, "melee-maps"), expectedSha256 + ".scx");
    // A player-deleted sample stays deleted. An explicit import clears this marker.
    if (new File(target.getParentFile(), expectedSha256 + ".deleted113").isFile()) return null;
    if (target.isFile() && target.length() == expectedBytes) return target;
    storage(cache);
    File pending = File.createTempFile("bundled-map-", ".scx", cache);
    try {
      MessageDigest hash = MessageDigest.getInstance("SHA-256");
      long bytes = 0;
      try (OutputStream out = new FileOutputStream(pending)) {
        byte[] block = new byte[65536]; int count;
        while ((count = source.read(block)) != -1) {
          bytes += count;
          if (bytes > expectedBytes) throw new IOException("Bundled map exceeds its declared size.");
          hash.update(block, 0, count); out.write(block, 0, count);
        }
      }
      if (bytes != expectedBytes) throw new IOException("Bundled map is truncated.");
      StringBuilder digest = new StringBuilder();
      for (byte v : hash.digest()) digest.append(String.format(Locale.ROOT, "%02x", v & 255));
      if (!expectedSha256.equals(digest.toString())) throw new IOException("Bundled map checksum differs.");
      // A partial prior installation is replaced only after the complete asset passed
      // its checksum. This cannot change differently named/imported map content.
      if (target.isFile() && target.length() != expectedBytes && !target.delete())
        throw new IOException("Cannot replace incomplete bundled map.");
      return install(new Staged(pending, name), files, true, false);
    } catch (IOException e) { throw e; }
    catch (Exception e) { throw new IOException("Cannot install bundled map.", e); }
    finally { pending.delete(); }
  }
  static File install(Staged staged, File files, boolean consume) throws Exception {
    return install(staged, files, consume, true);
  }
  private static File install(Staged staged, File files, boolean consume, boolean explicit) throws Exception {
    MessageDigest sha = MessageDigest.getInstance("SHA-256");
    try (InputStream in = new FileInputStream(staged.file)) {
      byte[] buffer = new byte[65536]; int count;
      while ((count = in.read(buffer)) != -1) sha.update(buffer, 0, count);
    }
    StringBuilder hash = new StringBuilder(); for (byte v : sha.digest()) hash.append(String.format(Locale.ROOT, "%02x", v & 255));
    File dir = new File(files, "melee-maps"); if (!dir.isDirectory() && !dir.mkdirs()) throw new IOException("Cannot save maps.");
    // Hash names deduplicate imports, including differently named copies.
    File target = new File(dir, hash + ".scx");
    if (!target.isFile()) {
      // Cache and files normally share a volume: promote without a second full copy.
      if (!consume || !staged.file.renameTo(target)) {
        File pending = File.createTempFile("map-", ".pending", dir);
        try { Files.copy(staged.file.toPath(), pending.toPath(), StandardCopyOption.REPLACE_EXISTING);
          Files.move(pending.toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
        } finally { pending.delete(); }
      }
    }
    rememberSource112(target,staged.sourceName112);
    String label = staged.name.replace('\\', '/'); label = label.substring(label.lastIndexOf('/') + 1);
    Files.write(new File(dir, hash + ".name").toPath(), label.getBytes("UTF-8"));
    labels.put(target.getAbsolutePath(), label.replaceFirst("(?i)\\.(scm|scx)$", ""));
    if (explicit) BundledMapRetirement171.imported(target);
    new File(dir, hash + ".deleted113").delete();
    return target;
  }
  // Source paths identify authored scenario successors only. They never become
  // filesystem destinations; imported MPQs remain stored under content hashes.
  static List<String> sourceNames112(File map) {
    ArrayList<String> result=new ArrayList<>();
    File metadata=new File(map.getParentFile(),map.getName().replace(".scx",".names112"));
    if(metadata.isFile()&&metadata.length()<=256*1024)try(DataInputStream in=new DataInputStream(new FileInputStream(metadata))) {
      if(in.readInt()!=0x4e533132)throw new IOException("Invalid map source metadata");
      int count=in.readInt();if(count<0||count>128)throw new IOException("Invalid map source count");
      for(int i=0;i<count;i++){String name=in.readUTF();if(name.length()>2048)throw new IOException("Invalid map source name");result.add(name);}
      if(in.read()!=-1)throw new IOException("Unexpected map source metadata");
    }catch(IOException invalid){result.clear();}
    File legacy=new File(map.getParentFile(),map.getName().replace(".scx",".name"));
    if(legacy.isFile()&&legacy.length()<=8192)try {
      String name=new String(Files.readAllBytes(legacy.toPath()),"UTF-8");if(!result.contains(name))result.add(0,name);
    }catch(IOException ignored){}
    return result;
  }
  private static void rememberSource112(File map,String source)throws IOException {
    if(source==null||source.length()>2048)return;
    List<String> names=sourceNames112(map);names.remove(source);names.add(source);
    while(names.size()>128)names.remove(0);
    File metadata=new File(map.getParentFile(),map.getName().replace(".scx",".names112"));
    File pending=File.createTempFile("map-source-",".pending",map.getParentFile());
    try {
      try(DataOutputStream out=new DataOutputStream(new FileOutputStream(pending))){out.writeInt(0x4e533132);out.writeInt(names.size());for(String name:names)out.writeUTF(name);}
      Files.move(pending.toPath(),metadata.toPath(),StandardCopyOption.REPLACE_EXISTING);
    }finally{pending.delete();}
  }
  static String sourceName112(File map) {
    if(map==null)return "";List<String> names=sourceNames112(map);return names.isEmpty()?map.getName():names.get(names.size()-1);
  }
  static String savedSourceName112(File files,File map)throws Exception {
    // Pre112 save bundles kept the unchanged MPQ but no import filename.
    // Recover its local identity by content; never confuse the CHK title with a filename.
    MessageDigest sha=MessageDigest.getInstance("SHA-256");
    try(InputStream in=new FileInputStream(map)){byte[] block=new byte[65536];int count;while((count=in.read(block))!=-1)sha.update(block,0,count);}
    StringBuilder hash=new StringBuilder();for(byte value:sha.digest())hash.append(String.format(Locale.ROOT,"%02x",value&255));
    File installed=new File(new File(files,"melee-maps"),hash+".scx");return installed.isFile()?sourceName112(installed):"";
  }
  static String label(File map) {
    if (map == null) return "Weave";
    String hit = labels.get(map.getAbsolutePath()); if (hit != null) return hit;
    try { String value = new String(Files.readAllBytes(new File(map.getParentFile(), map.getName().replace(".scx", ".name")).toPath()), "UTF-8").replaceFirst("(?i)\\.(scm|scx)$", ""); labels.put(map.getAbsolutePath(), value); return value; }
    catch (Exception e) { return map.getName(); }
  }
  static List<File> list(File files) {
    ArrayList<File> maps = new ArrayList<File>();
    File[] saved = new File(files, "melee-maps").listFiles((d, n) -> n.endsWith(".scx"));
    if (saved != null) {
      for (File map : saved) if (!BundledMapRetirement171.hidden(files, map)) maps.add(map);
      Collections.sort(maps, (a,b) -> label(a).compareToIgnoreCase(label(b)));
    }
    maps.add(0, null); return maps;
  }
  /** Only content-addressed copies in this app's map directory are deletable. */
  static boolean owns113(File files, File map) {
    if (map == null || !map.getName().matches("[0-9a-f]{64}\\.scx")) return false;
    try {
      File base = files.getCanonicalFile(), dir = new File(base, "melee-maps");
      return dir.getCanonicalFile().equals(dir) && map.getCanonicalFile().equals(new File(dir, map.getName()))
          && !Files.isSymbolicLink(map.toPath());
    } catch (IOException invalid) { return false; }
  }
  static void delete113(File files, File map, long bytes, long modified) throws IOException {
    if (!owns113(files, map)) throw new IOException("Only imported app maps can be deleted.");
    if (!map.isFile() || map.length() != bytes || map.lastModified() != modified)
      throw new IOException("The map collection changed. Select the map again.");
    String hash = map.getName().substring(0,64);
    // Write the marker before removal so an interrupted deletion cannot cause the
    // bundled sample installer to silently recreate the user's deleted map.
    File marker = new File(map.getParentFile(), hash + ".deleted113");
    File pending = File.createTempFile("map-delete-", ".pending", map.getParentFile());
    try { Files.move(pending.toPath(), marker.toPath(), StandardCopyOption.REPLACE_EXISTING); }
    finally { pending.delete(); }
    if (!map.delete()) { marker.delete(); throw new IOException("Cannot delete map: " + label(map)); }
    for (String suffix : new String[]{".name", ".names112", ".catalog113", ".imported171"})
      Files.deleteIfExists(new File(map.getParentFile(), hash + suffix).toPath());
    labels.remove(map.getAbsolutePath());
  }

  /** Retires old sample listings without removing map bytes needed by saved games. */
  private static final class BundledMapRetirement171 {
    private static final String[][] RETIRED = {
      {"bcf7fac3c705f06baa9a9df1fae67ed230af62a0c56448ca8e917016c4ade1ed", "EclecticDefense_v1.scx", "117479"},
      {"9e59842aca140d1c72927ea6dc326c31d0b30727365d21b1e6c7f71d2b7c8749", "TerranObstacleCourse_v1.scx", "103645"},
      {"f40b753e5622717b7471debe8315b21c37d8c8cb56682550c89cf452ca36cacf", "ZergObstacleCourse_v1.scx", "57887"},
      {"3ff729c8fd4e3bb83e7e610c5ae91cd3dc9c24eb8561c8a3342765eb48d6f8d8", "StarDroid_UmsNamesTextCarrierLab.scx", "31734"},
      {"4bd9bbc66a3244b3e8c00f577a271ed2e506b6d5dc7ac2d0467f659ce97a4b08", "StarDroid_UmsLightsStackingLab.scx", "31588"}
    };
    private static String[] entry(File map) {
      for (String[] item : RETIRED) if (map.getName().equals(item[0] + ".scx")) return item;
      return null;
    }
    private static File marker(File map) {
      return new File(map.getParentFile(), map.getName().replace(".scx", ".imported171"));
    }
    private static boolean originalAliases(File map, String expected) {
      boolean found = false;
      String base = map.getName().substring(0, 64);
      File names = new File(map.getParentFile(), base + ".names112");
      File label = new File(map.getParentFile(), base + ".name");
      try {
        // The normal source lookup tolerates damaged sidecars. Retirement must be
        // stricter: unreadable provenance is not proof that this was a sample.
        if (Files.exists(names.toPath(), LinkOption.NOFOLLOW_LINKS)) {
          if (!Files.isRegularFile(names.toPath(), LinkOption.NOFOLLOW_LINKS)
              || names.length() > 256 * 1024) return false;
          try (DataInputStream in = new DataInputStream(new FileInputStream(names))) {
            if (in.readInt() != 0x4e533132) return false;
            int count = in.readInt();
            if (count < 1 || count > 128) return false;
            for (int i = 0; i < count; i++) if (!expected.equals(in.readUTF())) return false;
            if (in.read() != -1) return false;
            found = true;
          }
        }
        if (Files.exists(label.toPath(), LinkOption.NOFOLLOW_LINKS)) {
          if (!Files.isRegularFile(label.toPath(), LinkOption.NOFOLLOW_LINKS)
              || label.length() > 8192) return false;
          if (!expected.equals(new String(Files.readAllBytes(label.toPath()), "UTF-8"))) return false;
          found = true;
        }
        return found;
      } catch (IOException failure) { return false; }
    }
    static boolean hidden(File files, File map) {
      String[] item = entry(map);
      if (item == null || !NativeMaps.owns113(files, map)
          || Files.exists(marker(map).toPath(), LinkOption.NOFOLLOW_LINKS)
          || map.length() != Long.parseLong(item[2])) return false;
      // Old versions did not record install origin. Different source aliases, or
      // missing/unreadable metadata, are evidence to preserve the visible entry.
      if (!originalAliases(map, item[1])) return false;
      try {
        MessageDigest digest = MessageDigest.getInstance("SHA-256");
        try (InputStream in = new FileInputStream(map)) {
          byte[] block = new byte[65536]; int count;
          while ((count = in.read(block)) != -1) digest.update(block, 0, count);
        }
        StringBuilder hash = new StringBuilder();
        for (byte b : digest.digest()) hash.append(String.format(Locale.ROOT, "%02x", b & 255));
        return hash.toString().equals(item[0]);
      } catch (IOException | NoSuchAlgorithmException failure) { return false; }
    }
    static void imported(File map) throws IOException {
      if (entry(map) == null) return;
      // Explicit imports restore retired originals even when their bytes and name
      // are identical. A bundled install must never grant this opt-in.
      File pending = File.createTempFile("map-import-origin-", ".pending", map.getParentFile());
      try { Files.move(pending.toPath(), marker(map).toPath(), StandardCopyOption.REPLACE_EXISTING); }
      finally { pending.delete(); }
    }
  }
}
