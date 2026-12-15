package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.nio.file.attribute.BasicFileAttributes;
import java.text.Normalizer;
import java.util.*;
import java.util.regex.*;
import java.util.zip.*;

/** Shared, bounded archive staging. Imported files are never executed. */
final class ArchiveImports {
  interface Source { String name(); InputStream open() throws IOException; }
  interface FolderSource extends Source { long size(); }
  interface Progress { boolean update(String message, long done, long total) throws IOException; }
  interface Filter { boolean accept(String name, long size) throws IOException; }
  static final class Limits {
    final long maxCompressed, maxExpanded, maxFile;
    final int maxEntries;
    Limits(long maxCompressed, long maxExpanded, long maxFile, int maxEntries) {
      if (maxCompressed <= 0 || maxExpanded <= 0 || maxFile <= 0 || maxEntries <= 0)
        throw new IllegalArgumentException("Invalid archive limits");
      this.maxCompressed=maxCompressed;this.maxExpanded=maxExpanded;
      this.maxFile=maxFile;this.maxEntries=maxEntries;
    }
  }
  static final class Group {
    final String name;
    final List<Source> sources;
    final List<String> volumeNames;
    Group(String name, List<Source> sources, List<String> names) {
      this.name=name;this.sources=Collections.unmodifiableList(new ArrayList<>(sources));
      this.volumeNames=Collections.unmodifiableList(new ArrayList<>(names));
    }
  }
  static final class Entry {
    final String name;
    final File file;
    final long size;
    Entry(String name, File file, long size) {this.name=name;this.file=file;this.size=size;}
  }
  static final class Prepared implements AutoCloseable {
    final List<Entry> files;
    final boolean archive;
    private final File directory;
    Prepared(File directory, List<Entry> files, boolean archive) {
      this.directory=directory;this.files=Collections.unmodifiableList(new ArrayList<>(files));this.archive=archive;
    }
    public void close() {deleteQuietly(directory);}
  }
  private static final long RESERVE=64L<<20;
  private static final Pattern PART=Pattern.compile("(?i)^(.+)\\.part([0-9]{1,5})\\.rar$");
  private static final Pattern OLD_PART=Pattern.compile("(?i)^(.+)\\.([r-z])([0-9]{2})$");
  private static final Set<String> active=new HashSet<>();
  private static final Set<String> cleaned=new HashSet<>();
  private static final class Volume {
    Source source;String name,base;int index,width;boolean modern;
  }
  private static final class Paths {
    final Set<String> entries=new HashSet<>(),files=new HashSet<>(),directories=new HashSet<>();
    void add(String name,boolean directory)throws IOException {
      String key=Normalizer.normalize(name,Normalizer.Form.NFC).toLowerCase(Locale.ROOT);
      if(!entries.add(key))throw new IOException("Archive contains duplicate file names.");
      if(directory?files.contains(key):directories.contains(key))
        throw new IOException("Archive contains conflicting file and folder paths.");
      for(int slash=key.indexOf('/');slash>=0;slash=key.indexOf('/',slash+1)) {
        String parent=key.substring(0,slash);
        if(files.contains(parent))throw new IOException("Archive contains conflicting file and folder paths.");
        directories.add(parent);
      }
      if(directory)directories.add(key);else files.add(key);
    }
  }

  static String safePath(String value) throws IOException {
    if (value==null) throw new IOException("Archive has an invalid file name.");
    String name=value.replace('\\','/');
    if(name.endsWith("/"))name=name.substring(0,name.length()-1);
    if(name.isEmpty()||name.length()>1024||name.startsWith("/")||name.indexOf(':')>=0)
      throw new IOException("Archive contains an unsafe file path.");
    int depth=0;
    for(String part:name.split("/",-1)) {
      if(part.isEmpty()||part.equals(".")||part.equals("..")||++depth>32)
        throw new IOException("Archive contains an unsafe file path.");
      for(int i=0;i<part.length();i++)if(part.charAt(i)<32||part.charAt(i)==127)
        throw new IOException("Archive contains an invalid file name.");
    }
    return name;
  }
  private static String selectedName(String name) throws IOException {
    String safe=safePath(name);
    if(safe.indexOf('/')>=0)throw new IOException("Selected file has an invalid name.");
    return safe;
  }
  private static String volumeName(String name) {
    return name.replaceFirst("(?i)\\s*\\([0-9]+\\)(?=\\.(?:rar|[r-z][0-9]{2})$)","");
  }

  static List<Group> groups(List<? extends Source> selected) throws IOException {
    if(selected==null||selected.isEmpty())throw new IOException("Select files to import.");
    if(selected.size()>10000)throw new IOException("Too many selected files. Import smaller batches.");
    LinkedHashMap<String,List<Volume>> sets=new LinkedHashMap<>();
    int standalone=0;
    for(Source source:selected) {
      Volume v=new Volume();v.source=source;v.name=volumeName(selectedName(source.name()));
      Matcher part=PART.matcher(v.name),old=OLD_PART.matcher(v.name);
      String key;
      if(part.matches()) {
        v.modern=true;v.base=part.group(1);v.index=Integer.parseInt(part.group(2));v.width=part.group(2).length();
        if(v.index<1||v.index>512)throw new IOException("Unsupported RAR part number. Select all parts starting with part1.");
        key="part:"+v.base.toLowerCase(Locale.ROOT);
      } else if(old.matches()) {
        v.base=old.group(1);v.index=1+(Character.toLowerCase(old.group(2).charAt(0))-'r')*100+Integer.parseInt(old.group(3));
        key="old:"+v.base.toLowerCase(Locale.ROOT);
      } else if(v.name.toLowerCase(Locale.ROOT).endsWith(".rar")) {
        v.base=v.name.substring(0,v.name.length()-4);v.index=0;
        key="old:"+v.base.toLowerCase(Locale.ROOT);
      } else key="file:"+(standalone++);
      sets.computeIfAbsent(key,k->new ArrayList<>()).add(v);
    }
    List<Group> result=new ArrayList<>();
    for(Map.Entry<String,List<Volume>> set:sets.entrySet()) {
      List<Volume> values=set.getValue();
      boolean rar=!set.getKey().startsWith("file:");
      if(values.size()>512)throw new IOException("A RAR set may contain at most 512 parts.");
      if(rar)values.sort(Comparator.comparingInt(v->v.index));
      Volume first=values.get(0);int start=first.modern?1:0;
      List<Source> sources=new ArrayList<>();List<String> names=new ArrayList<>();
      for(int i=0;i<values.size();i++) {
        Volume v=values.get(i);
        if(rar&&i>0&&v.index==values.get(i-1).index)
          throw new IOException("Two copies of the same RAR part were selected. Select one copy of each part.");
        if(rar&&v.index!=start+i)
          throw new IOException("A RAR part is missing. Select the first archive and every part together.");
        sources.add(v.source);
        names.add(!rar?v.name:first.modern
            ?first.base+".part"+String.format(Locale.ROOT,"%0"+first.width+"d",v.index)+".rar"
            :v.index==0?first.base+".rar":first.base+"."+(char)('r'+(v.index-1)/100)+String.format(Locale.ROOT,"%02d",(v.index-1)%100));
      }
      result.add(new Group(names.get(0),sources,names));
    }
    return result;
  }

  static void check(Progress progress,String message,long done,long total) throws IOException {
    if(Thread.currentThread().isInterrupted()||(progress!=null&&!progress.update(message,done,total)))
      throw new IOException("Import cancelled.");
  }
  private static long requireSpace(File directory,long bytes) throws IOException {
    if (!directory.isDirectory())
      throw new IOException("The temporary import folder is no longer available. Retry the import.");
    long free=directory.getUsableSpace();
    // Zero means no usable space (or unavailable storage), never unlimited space.
    if(bytes<0 || free<RESERVE || bytes>free-RESERVE)
      throw new IOException("Not enough free space on the selected game data storage.\nAvailable: " + (free >> 20)
          + " MiB\nRequired for this step: " + ((Math.max(0, bytes) >>> 20) + ((bytes & 1048575L) == 0 ? 0 : 1) + (RESERVE >> 20)) + " MiB");
    return free - RESERVE;
  }

  // Reserve at most the next 8 MiB of writes from a real free-space sample.
  // A smaller amount of headroom is valid; still cancel/handle actual I/O errors on every write.
  static final class SpaceWindow {
    private final File root;
    private long remaining;
    SpaceWindow(File root) { this.root = root; }
    void write(int bytes) throws IOException {
      if (bytes > remaining) remaining = Math.min(8L << 20, requireSpace(root, bytes));
      remaining -= bytes;
    }
  }
  private static synchronized File stage(File cache) throws IOException {
    // Android may expose its app-private work root through a system directory alias.
    // Resolve this trusted root before creating our stage; keep all staged paths
    // unchanged so the native reader still rejects links inside the import.
    cache=cache.getCanonicalFile();
    Files.createDirectories(cache.toPath());
    cleanupAbandoned170(cache);
    File result=Files.createTempDirectory(cache.toPath(),"archive-import-").toFile();
    active.add(result.getAbsolutePath());return result;
  }
  static synchronized void cleanupAbandoned170(File directory) throws IOException {
    directory=directory.getCanonicalFile();
    if(cleaned.add(directory.getPath())) {
      File[] old=directory.listFiles();
      if(old!=null)for(File file:old)
        if(file.getName().startsWith("archive-import-")&&!active.contains(file.getAbsolutePath()))deleteQuietly(file);
    }
  }
  private static synchronized void deleteQuietly(File directory) {
    if(directory==null)return;
    try {Files.walkFileTree(directory.toPath(),new SimpleFileVisitor<Path>() {
      public FileVisitResult visitFile(Path file,BasicFileAttributes attrs)throws IOException{Files.delete(file);return FileVisitResult.CONTINUE;}
      public FileVisitResult postVisitDirectory(Path dir,IOException error)throws IOException{if(error!=null)throw error;Files.delete(dir);return FileVisitResult.CONTINUE;}
    });}catch(IOException ignored) { /* A later session removes abandoned private staging. */ }
    active.remove(directory.getAbsolutePath());
  }
  private static byte[] signature(File file)throws IOException {
    try(InputStream in=new FileInputStream(file)){byte[] bytes=new byte[8];int n=0;while(n<bytes.length){int k=in.read(bytes,n,bytes.length-n);if(k<0)break;n+=k;}return Arrays.copyOf(bytes,n);}
  }
  private static boolean rar(byte[] b){return b.length>=7&&b[0]=='R'&&b[1]=='a'&&b[2]=='r'&&b[3]=='!'&&b[4]==26&&b[5]==7&&(b[6]==0||b[6]==1&&b.length>=8&&b[7]==0);}
  private static boolean zip(byte[] b){return b.length>=4&&b[0]=='P'&&b[1]=='K'&&((b[2]==3&&b[3]==4)||(b[2]==5&&b[3]==6)||(b[2]==7&&b[3]==8));}

  static long compressedSize(long current, int added, long maximum) throws IOException {
    if(current<0||added<0||current>maximum||added>maximum-current)
      throw new IOException("Selected archive exceeds the import size limit.");
    return current+added;
  }

  static Prepared prepare(Group group,File cache,Limits limits,Filter filter,Progress progress)throws IOException {
    File work=stage(cache);boolean success=false;
    try {
      File inputs=new File(work,"input"),output=new File(work,"files");
      Files.createDirectories(inputs.toPath());Files.createDirectories(output.toPath());
      List<File> volumes=new ArrayList<>();long compressed=0;
      SpaceWindow space = new SpaceWindow(work);
      byte[] buffer=new byte[65536];
      for(int i=0;i<group.sources.size();i++) {
        Source source=group.sources.get(i);File target=new File(inputs,group.volumeNames.get(i));
        try(InputStream in=source.open();FileOutputStream out=new FileOutputStream(target)) {
          if(in==null)throw new IOException("Cannot read "+source.name()+".");
          for(int n;(n=in.read(buffer))!=-1;) {
            if(n==0){check(progress,"Copying "+group.name+"…",compressed,0);continue;}
            long next=compressedSize(compressed,n,limits.maxCompressed);
            check(progress,"Copying "+group.name+"…",compressed,0);space.write(n);
            out.write(buffer,0,n);compressed=next;
          }
          out.getFD().sync();
        }
        volumes.add(target);
      }
      requireSpace(work, 0);
      check(progress,"Checking "+group.name+"…",0,0);
      File first=volumes.get(0);byte[] header=signature(first);
      List<Entry> files=new ArrayList<>();boolean archive=true;
      if(rar(header)) {
        List<String> paths=new ArrayList<>();for(File volume:volumes)paths.add(volume.getAbsolutePath());
        Map<String,Long> accepted=new LinkedHashMap<>();Paths names=new Paths();
        final long[] nextSpaceCheck = {0};
        NativeArchive.extract(paths.toArray(new String[0]),output.getAbsolutePath(),limits.maxExpanded,limits.maxFile,limits.maxEntries,new NativeArchive.Callback(){
          public boolean accept(String raw,long size)throws IOException {
            String name=safePath(raw);
            if(!name.equals(raw))throw new IOException("Archive contains a noncanonical file path.");
            names.add(name,false);
            if(size<0||size>limits.maxFile)throw new IOException("Archive contains an oversized file.");
            boolean use=filter==null||filter.accept(name,size);if(use)accepted.put(name,size);return use;
          }
          public boolean progress(long done,long total)throws IOException {
            check(progress,"Reading "+group.name+"…",done,total);
            if (done >= nextSpaceCheck[0]) nextSpaceCheck[0] = done + Math.min(8L << 20, requireSpace(work, 65536));
            return true;
          }
        });
        for(Map.Entry<String,Long> entry:accepted.entrySet()) {
          File file=new File(output,entry.getKey());
          if(!Files.isRegularFile(file.toPath(),LinkOption.NOFOLLOW_LINKS)||file.length()!=entry.getValue())
            throw new IOException("An archive file is incomplete.");
          files.add(new Entry(entry.getKey(),file,file.length()));
        }
      } else if(zip(header)) {
        if(volumes.size()!=1)throw new IOException("Split ZIP files are not supported. Create one ZIP or use a RAR volume set.");
        extractZip(first,output,limits,filter,progress,group.name,files);
      } else {
        archive=false;
        if(volumes.size()!=1||group.name.toLowerCase(Locale.ROOT).matches(".*\\.(rar|[r-z][0-9]{2}|zip)$"))
          throw new IOException("The selected archive is incomplete or unsupported. Select a ZIP or RAR archive and all its parts.");
        if(first.length()>limits.maxFile||first.length()>limits.maxExpanded)throw new IOException("Selected file exceeds the import size limit.");
        if(filter==null||filter.accept(group.name,first.length()))files.add(new Entry(group.name,first,first.length()));
      }
      requireSpace(work, 0);
      check(progress,"Archive ready",0,0);
      // Compressed inputs are no longer needed after complete CRC-checked extraction.
      if(archive)deleteQuietly(inputs);
      Prepared result=new Prepared(work,files,archive);success=true;return result;
    } finally {if(!success)deleteQuietly(work);}
  }

  /** Stage a selected document tree as one validated batch, like an expanded archive. */
  static Prepared prepareFolder(List<? extends FolderSource> sources,File cache,Limits limits,
                                Filter filter,Progress progress)throws IOException {
    if(sources.isEmpty())throw new IOException("No supported game files were found in the selected folder.");
    if(sources.size()>limits.maxEntries)throw new IOException("The selected folder contains too many game files.");
    Paths paths=new Paths();long declared=0;
    for(FolderSource source:sources) {
      check(progress,"Checking StarCraft folder…",0,0);
      String name=safePath(source.name());paths.add(name,false);
      long size=source.size();
      if(size>limits.maxFile||size>limits.maxExpanded-declared)
        throw new IOException("Selected folder exceeds the import size limit.");
      if(size>0)declared+=size;
      if(filter!=null&&!filter.accept(name,Math.max(0,size)))
        throw new IOException("The selected folder contains an unsupported game file.");
    }
    File work=stage(cache);boolean success=false;
    try {
      requireSpace(work,declared);
      SpaceWindow space = new SpaceWindow(work);
      List<Entry> files=new ArrayList<>();long done=0;
      byte[] buffer=new byte[65536];
      for(FolderSource source:sources) {
        String name=safePath(source.name());File target=new File(work,name);
        Files.createDirectories(target.getParentFile().toPath());long size=0;
        try(InputStream in=source.open();FileOutputStream out=new FileOutputStream(target)) {
          if(in==null)throw new IOException("Cannot read "+name+".");
          for(int n;(n=in.read(buffer))!=-1;) {
            check(progress,"Copying StarCraft data…",done,0);
            if(n==0)continue;
            if(n>limits.maxFile-size||n>limits.maxExpanded-done)
              throw new IOException("Selected folder exceeds the import size limit.");
            if(filter!=null&&!filter.accept(name,size+n))throw new IOException("Unsupported game file: "+name+".");
            space.write(n);out.write(buffer,0,n);size+=n;done+=n;
          }
          if(source.size()>=0&&size!=source.size())throw new IOException("A selected game file is incomplete: "+name+".");
          if(filter!=null&&!filter.accept(name,size))throw new IOException("Unsupported game file: "+name+".");
          out.getFD().sync();
        }
        files.add(new Entry(name,target,size));
      }
      requireSpace(work, 0);
      check(progress,"Folder ready",done,done);
      Prepared result=new Prepared(work,files,true);success=true;return result;
    } finally {if(!success)deleteQuietly(work);}
  }

  private static void extractZip(File archive,File output,Limits limits,Filter filter,Progress progress,String label,List<Entry> files)throws IOException {
    ZipImportBounds.check(archive,limits.maxEntries,limits.maxCompressed);
    try(ZipFile zip=new ZipFile(archive)) {
      long expanded=0;Paths names=new Paths();
      List<? extends ZipEntry> entries=Collections.list(zip.entries());
      for(ZipEntry entry:entries) {
        String name=safePath(entry.getName());
        names.add(name,entry.isDirectory());
        long size=entry.getSize();
        if(size<0||size>limits.maxFile||size>limits.maxExpanded-expanded||entry.isDirectory()&&size!=0)
          throw new IOException("Archive contains oversized or incomplete files.");
        expanded+=size;
      }
      SpaceWindow space = new SpaceWindow(output);
      long done=0;byte[] buffer=new byte[65536];
      for(ZipEntry entry:entries) {
        if(entry.isDirectory())continue;
        String name=safePath(entry.getName());boolean selected=filter==null||filter.accept(name,entry.getSize());
        File target=new File(output,name);if(selected)Files.createDirectories(target.getParentFile().toPath());
        CRC32 crc=new CRC32();long size=0;
        try(InputStream in=zip.getInputStream(entry);FileOutputStream out=selected?new FileOutputStream(target):null) {
          for(int n;(n=in.read(buffer))!=-1;) {
            if(n==0){check(progress,"Reading "+label+"…",done,expanded);continue;}
            if(n>entry.getSize()-size||n>limits.maxExpanded-done)throw new IOException("Archive expands beyond its declared size.");
            check(progress,"Reading "+label+"…",done,expanded);
            if(selected){space.write(n);out.write(buffer,0,n);}
            crc.update(buffer,0,n);size+=n;done+=n;
          }
          if(size!=entry.getSize()||crc.getValue()!=entry.getCrc())throw new IOException("The archive is damaged. Copy it again and retry.");
          if(out!=null)out.getFD().sync();
        }
        if(selected)files.add(new Entry(name,target,size));
      }
      check(progress,"Reading "+label+"…",done,expanded);
    }
  }
  private ArchiveImports() {}
}
