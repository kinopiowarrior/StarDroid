package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.ConcurrentHashMap;

/** Small, disposable metadata cache. Author map bytes and source aliases are never rewritten. */
final class NativeMapCatalog113 {
  static final String[] FILTERS={"All maps","UMS maps","EUD maps","Melee maps","Unclassified maps"};
  static final String[] SORTS={"Name: A to Z","Date added: newest","Date added: oldest","File size: largest","File size: smallest","Players: most","Dimensions: largest"};
  private static final int MAGIC=0x4d433133;
  // Keep the sidecar layout so upgrading can retain its original import date.
  // Reclassify older caches once when the metadata rules change.
  private static final long CLASSIFICATION_REVISION=116;
  private static final Map<String,Entry> cache=new ConcurrentHashMap<>();
  interface Scenario { byte[] read(File map) throws Exception; }
  interface Progress { void update(int done,int total); }
  static final class Entry {
    final File file; final String name;
    final long bytes,modified,added;
    final boolean attempted,classified,eud,certain,ums,melee;
    final int width,height,players,expansionRequirement116;
    Entry(File file,long bytes,long modified,long added,boolean attempted,boolean classified,
        boolean eud,boolean certain,boolean ums,boolean melee,int width,int height,int players) {
      this(file,bytes,modified,added,attempted,classified,eud,certain,ums,melee,width,height,players,MapExpansion116.UNKNOWN);
    }
    Entry(File file,long bytes,long modified,long added,boolean attempted,boolean classified,
        boolean eud,boolean certain,boolean ums,boolean melee,int width,int height,int players,int expansionRequirement116) {
      this.file=file;name=NativeMaps.label(file);this.bytes=bytes;this.modified=modified;this.added=added;
      this.attempted=attempted;this.classified=classified;this.eud=eud;this.certain=certain;
      this.ums=ums;this.melee=melee;this.width=width;this.height=height;this.players=players;this.expansionRequirement116=expansionRequirement116;
    }
    boolean matches(int filter) {
      switch(filter) {
        case 1:return classified&&certain&&ums&&!eud;
        case 2:return classified&&eud;
        case 3:return classified&&certain&&melee&&!ums&&!eud;
        case 4:return !classified||!certain&&!eud;
        default:return true;
      }
    }
  }
  private static File metadata(File map) {
    return new File(map.getParentFile(),map.getName().replaceFirst("\\.scx$","")+".catalog113");
  }
  static Entry read(File map) {
    if(map==null)return new Entry(null,0,0,0,true,true,false,true,false,true,64,64,4,MapExpansion116.BROOD_WAR);
    String key=map.getAbsolutePath();long bytes=map.length(),modified=map.lastModified();
    Entry hit=cache.get(key);
    if(hit!=null&&hit.bytes==bytes&&hit.modified==modified&&hit.name.equals(NativeMaps.label(map)))return hit;
    File metadata=metadata(map);Entry entry=null;
    if(metadata.isFile()&&metadata.length()==49)try(DataInputStream in=new DataInputStream(new FileInputStream(metadata))) {
      if(in.readInt()!=MAGIC||in.readLong()!=bytes||in.readLong()!=modified)throw new IOException("Stale catalog");
      long added=in.readLong();int flags=in.readUnsignedByte(),width=in.readInt(),height=in.readInt(),players=in.readInt();
      long revision=in.readLong();
      if((revision!=0&&revision!=114&&revision!=CLASSIFICATION_REVISION)||added<0||(revision!=CLASSIFICATION_REVISION&&(flags&~63)!=0)||width<0||width>256||height<0||height>256||players<0||players>8)
        throw new IOException("Invalid catalog");
      entry=revision==CLASSIFICATION_REVISION
          ?new Entry(map,bytes,modified,added,(flags&1)!=0,(flags&2)!=0,(flags&4)!=0,(flags&8)!=0,(flags&16)!=0,(flags&32)!=0,width,height,players,(flags&128)!=0?MapExpansion116.BROOD_WAR:(flags&64)!=0?MapExpansion116.CLASSIC:MapExpansion116.UNKNOWN)
          :new Entry(map,bytes,modified,added,false,false,false,false,false,false,0,0,0);
    }catch(IOException ignored){}
    if(entry==null)entry=new Entry(map,bytes,modified,Math.max(0,modified),false,false,false,false,false,false,0,0,0);
    cache.put(key,entry);return entry;
  }
  static void remember(File map,NativeMapInfo info) throws IOException {
    Entry previous=read(map);int players=0;
    for(int i=0;i<8;i++)if(info.owners[i]==1||info.owners[i]==2||info.owners[i]==5||info.owners[i]==6)players++;
    if(!info.umsRecommended())players=info.starts;
    save(new Entry(map,map.length(),map.lastModified(),previous.added,true,true,info.usesEud,
        info.eudDetectionComplete,info.umsRecommended(),info.meleeCompatible,info.width,info.height,players,info.expansionRequirement116));
  }
  private static void save(Entry entry) throws IOException {
    File pending=File.createTempFile("map-catalog-",".pending",entry.file.getParentFile());
    try {
      try(DataOutputStream out=new DataOutputStream(new FileOutputStream(pending))) {
        int flags=(entry.attempted?1:0)|(entry.classified?2:0)|(entry.eud?4:0)|(entry.certain?8:0)|(entry.ums?16:0)|(entry.melee?32:0)|(entry.expansionRequirement116==MapExpansion116.CLASSIC?64:0)|(entry.expansionRequirement116==MapExpansion116.BROOD_WAR?128:0);
        out.writeInt(MAGIC);out.writeLong(entry.bytes);out.writeLong(entry.modified);out.writeLong(entry.added);out.writeByte(flags);
        out.writeInt(entry.width);out.writeInt(entry.height);out.writeInt(entry.players);out.writeLong(CLASSIFICATION_REVISION);
      }
      Files.move(pending.toPath(),metadata(entry.file).toPath(),StandardCopyOption.REPLACE_EXISTING);
      cache.put(entry.file.getAbsolutePath(),entry);
    }finally{pending.delete();}
  }
  /** Import's existing admission read doubles as the catalog scan. */
  static NativeMaps.Validator validator(Scenario reader) {
    return new NativeMaps.Validator() {
      NativeMapInfo info;
      public void check(File map)throws Exception {info=NativeMapInfo.parse(reader.read(map));}
      public void installed(File map) {try{remember(map,info);}catch(IOException ignored){/* Rebuilt lazily. */}finally{info=null;}}
    };
  }
  static List<Entry> entries(File files) {
    ArrayList<Entry> result=new ArrayList<>();for(File map:NativeMaps.list(files))result.add(read(map));return result;
  }
  static int pending(List<Entry> entries) {int n=0;for(Entry e:entries)if(e.file!=null&&!e.attempted)n++;return n;}
  /** Invoked on a background reader, only for legacy/changed maps without cached metadata. */
  static void index(List<Entry> entries,Scenario reader,Progress progress) {
    int total=pending(entries),done=0;
    for(Entry entry:entries)if(entry.file!=null&&!entry.attempted) {
      try {remember(entry.file,NativeMapInfo.parse(reader.read(entry.file)));}
      catch(Exception failure) {
        // Keep unreadable/protected imports visible under Unclassified. Do not
        // repeatedly reopen the same broken file every time Options is shown.
        Entry failed=new Entry(entry.file,entry.bytes,entry.modified,entry.added,true,false,false,false,false,false,0,0,0);
        cache.put(entry.file.getAbsolutePath(),failed);try{save(failed);}catch(IOException ignored){}
      }
      if(++done%25==0||done==total)progress.update(done,total);
    }
  }
  static List<File> filter(List<Entry> entries,int filter,int sort) {return filter(entries,filter,sort,true);}
  static List<File> filter(List<Entry> entries,int filter,int sort,boolean expansion) {
    ArrayList<Entry> selected=new ArrayList<>();for(Entry entry:entries)if(entry.matches(filter)&&(expansion||entry.expansionRequirement116==MapExpansion116.CLASSIC))selected.add(entry);
    Comparator<Entry> byName=(a,b)->{int result=a.name.compareToIgnoreCase(b.name);return result!=0?result:(a.file==null?"":a.file.getName()).compareTo(b.file==null?"":b.file.getName());};
    Comparator<Entry> order=byName;
    switch(sort) {
      case 1:order=Comparator.comparingLong((Entry e)->e.added).reversed().thenComparing(byName);break;
      case 2:order=Comparator.comparingLong((Entry e)->e.added).thenComparing(byName);break;
      case 3:order=Comparator.comparingLong((Entry e)->e.bytes).reversed().thenComparing(byName);break;
      case 4:order=Comparator.comparingLong((Entry e)->e.bytes).thenComparing(byName);break;
      case 5:order=Comparator.comparingInt((Entry e)->e.players).reversed().thenComparing(byName);break;
      case 6:order=Comparator.comparingInt((Entry e)->e.width*e.height).reversed().thenComparing(byName);break;
    }
    // Weave is an app resource, never an imported/deletable item; keep its entry stable.
    final Comparator<Entry> chosen=order;
    Collections.sort(selected,(a,b)->a.file==null?(b.file==null?0:-1):b.file==null?1:chosen.compare(a,b));
    ArrayList<File> result=new ArrayList<>();for(Entry entry:selected)result.add(entry.file);return result;
  }
  static final class DeleteRequest {
    final List<Entry> targets;final boolean all;private int confirmations;private boolean consumed,executed;
    DeleteRequest(List<Entry> targets,boolean all){this.targets=Collections.unmodifiableList(new ArrayList<>(targets));this.all=all;}
    int count(){return targets.size();}
    boolean finalStep(){return !all||confirmations==1;}
    /** Single delete has one confirmation; all delete requires two distinct actions. */
    boolean confirm(){if(consumed)return false;confirmations++;if(confirmations<(all?2:1))return false;consumed=true;return true;}
  }
  static DeleteRequest selected(File files,File map,List<File> visible)throws IOException {
    if(!visible.contains(map)||!NativeMaps.owns113(files,map)||!map.isFile())throw new IOException("Select an imported map first.");
    return new DeleteRequest(Collections.singletonList(read(map)),false);
  }
  static DeleteRequest all(File files) {
    ArrayList<Entry> targets=new ArrayList<>();for(Entry entry:entries(files))if(NativeMaps.owns113(files,entry.file)&&entry.file.isFile())targets.add(entry);
    return new DeleteRequest(targets,true);
  }
  static final class Deleted {int count,failed;String error="";}
  static Deleted delete(File files,DeleteRequest request) throws IOException {
    synchronized(request) {
      if(!request.consumed||request.executed)throw new IOException("Deletion has not been confirmed.");
      request.executed=true;
    }
    Deleted result=new Deleted();
    for(Entry entry:request.targets)try {
      NativeMaps.delete113(files,entry.file,entry.bytes,entry.modified);cache.remove(entry.file.getAbsolutePath());result.count++;
    }catch(IOException failure){result.failed++;result.error=failure.getMessage();}
    return result;
  }
}
