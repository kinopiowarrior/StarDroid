package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;

/** Executes the production bounded staging/installation path with deterministic bytes. */
final class MapFiles92Test {
  static int checks;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static byte[] zip(Map<String,byte[]> entries)throws Exception {
    ByteArrayOutputStream bytes=new ByteArrayOutputStream();
    try(ZipOutputStream out=new ZipOutputStream(bytes)) {
      for(Map.Entry<String,byte[]> entry:entries.entrySet()) {
        out.putNextEntry(new ZipEntry(entry.getKey()));out.write(entry.getValue());out.closeEntry();
      }
    }
    return bytes.toByteArray();
  }
  static final class TrackedStream extends ByteArrayInputStream {
    boolean closed;
    TrackedStream(byte[] bytes){super(bytes);}
    public void close()throws IOException{closed=true;super.close();}
  }
  static NativeMaps.Validator validator=map->{
    byte[] bytes=Files.readAllBytes(map.toPath());
    if(bytes.length==0||bytes[0]!=1)throw new IOException("Invalid scenario test fixture");
  };
  static void run()throws Exception {
    Path temp=Files.createTempDirectory("stardroid-map92-");
    File cache=Files.createDirectory(temp.resolve("cache")).toFile();
    File files=Files.createDirectory(temp.resolve("files")).toFile();
    try {
      byte[] valid={1,7,9,0,3};TrackedStream input=new TrackedStream(valid);
      List<NativeMaps.Staged> one=NativeMaps.stage(input,"First map.scx",cache);
      check(input.closed,"Single-map input was not closed");check(one.size()==1,"Single-map stage count");
      File staged=one.get(0).file;List<String> progress=new ArrayList<>();
      NativeMaps.Imported imported=NativeMaps.importMaps(one,files,validator,(n,total)->progress.add(n+"/"+total));
      check(imported.accepted==1&&imported.rejected==0,"Single-map result counts");
      check(imported.first!=null&&Arrays.equals(valid,Files.readAllBytes(imported.first.toPath())),"Map bytes changed during import");
      check(!staged.exists(),"Installed map staging file leaked");check(progress.equals(Arrays.asList("1/1")),"Single map missing terminal progress");
      check(imported.collection.size()==2&&imported.collection.get(0)==null,"Collection or built-in entry missing");
      check(NativeMaps.label(imported.first).equals("First map"),"Display name not preserved");

      Map<String,byte[]> entries=new LinkedHashMap<>();
      entries.put("../../outside/Alpha.scm",new byte[]{1,2,3});
      entries.put("nested\\Beta.scx",new byte[]{1,4,5});
      entries.put("broken.scx",new byte[]{0,1,2});
      entries.put("notes.txt",new byte[]{55,66});
      TrackedStream zipped=new TrackedStream(zip(entries));
      List<NativeMaps.Staged> pack=NativeMaps.stage(zipped,"Defense pack.zip",cache);
      check(zipped.closed,"ZIP input was not closed");check(pack.size()==3,"ZIP includes non-map entries");
      for(NativeMaps.Staged map:pack) {
        check(map.file.getParentFile().equals(cache),"ZIP traversal escaped cache");
        check(!map.name.contains("/")&&!map.name.contains("\\"),"ZIP folder path leaked into map label");
      }
      progress.clear();NativeMaps.Imported partial=NativeMaps.importMaps(pack,files,validator,(n,total)->progress.add(n+"/"+total));
      check(partial.accepted==2&&partial.rejected==1,"Partial success counts lost");
      check(partial.failure.contains("Invalid scenario"),"Rejected map reason lost");
      check(progress.equals(Arrays.asList("3/3")),"Partial import never reached terminal count");
      check(cache.list().length==0,"Partial import left staging files");
      check(partial.collection.size()==4,"Partial import collection includes rejected map or omits successes");
      check(!temp.resolve("outside").toFile().exists(),"ZIP traversal created outside path");

      NativeMaps.Imported duplicate=NativeMaps.importMaps(NativeMaps.stage(new ByteArrayInputStream(valid),"Renamed.scx",cache),files,validator,(n,total)->{});
      check(duplicate.accepted==1&&duplicate.first.equals(imported.first),"Identical bytes not deduplicated");
      check(NativeMaps.list(files).size()==4,"Duplicate import grew collection");
      check(NativeMaps.label(duplicate.first).equals("Renamed"),"Duplicate import display name not updated");

      NativeMaps.Imported rejected=NativeMaps.importMaps(NativeMaps.stage(new ByteArrayInputStream(new byte[]{0}),"Invalid.scx",cache),files,validator,(n,total)->{});
      check(rejected.accepted==0&&rejected.rejected==1&&rejected.first==null,"All-rejected result looks successful");
      check(cache.list().length==0,"Rejected map staging file leaked");
      check(NativeMaps.list(files).size()==4,"Rejected map was installed");

      Map<String,byte[]> empty=new LinkedHashMap<>();empty.put("readme.txt",new byte[]{1});
      TrackedStream emptyZip=new TrackedStream(zip(empty));
      try{NativeMaps.stage(emptyZip,"No maps.zip",cache);throw new AssertionError("Empty map ZIP accepted");}
      catch(IOException expected){check(expected.getMessage().contains("No .scm or .scx"),"Empty ZIP error missing");}
      check(emptyZip.closed&&cache.list().length==0,"Empty ZIP resources leaked");

      TrackedStream wrong=new TrackedStream(new byte[]{1,2,3});
      try{NativeMaps.stage(wrong,"notes.txt",cache);throw new AssertionError("Non-map import accepted");}
      catch(IOException expected){check(expected.getMessage().contains("Choose"),"Wrong type error missing");}
      check(wrong.closed&&cache.list().length==0,"Wrong type resources leaked");

      InputStream broken=new InputStream(){int n;public int read()throws IOException{if(n++>4)throw new IOException("Provider disconnected");return 1;}};
      try{NativeMaps.stage(broken,"Interrupted.scx",cache);throw new AssertionError("Disconnected provider accepted");}
      catch(IOException expected){check(expected.getMessage().equals("Provider disconnected"),"Provider failure not retained");}
      check(cache.list().length==0,"Provider failure left partial staging data");

      List<NativeMaps.Staged> many=new ArrayList<>();
      for(int i=0;i<53;i++)many.addAll(NativeMaps.stage(new ByteArrayInputStream(new byte[]{1,(byte)i}),"Batch "+i+".scx",cache));
      progress.clear();NativeMaps.Imported bulk=NativeMaps.importMaps(many,files,validator,(n,total)->progress.add(n+"/"+total));
      check(bulk.accepted==53&&bulk.rejected==0,"Batch import counts");
      check(progress.equals(Arrays.asList("25/53","50/53","53/53")),"Batch progress is incomplete or out of order");
      check(cache.list().length==0,"Batch import staging files leaked");
      System.out.println("PASS "+checks+" production map staging/install checks: single, ZIP, partial/all failure, deduplication, traversal, provider interruption, cleanup and terminal progress");
    } finally {
      try(java.util.stream.Stream<Path> paths=Files.walk(temp)){paths.sorted(Comparator.reverseOrder()).forEach(p->{try{Files.delete(p);}catch(IOException e){throw new UncheckedIOException(e);}});}
    }
  }
  public static void main(String[] args)throws Exception{run();}
}
