package org.openbw.androidtest;

import java.io.*;
import java.lang.reflect.*;
import java.nio.file.*;
import java.nio.file.attribute.BasicFileAttributes;
import java.util.*;

/** Actual ArchiveImports and JNI decoder under deterministic cache eviction. */
public final class ImportStorage170Test {
  private static int checks;
  private static void check(boolean value, String message) {
    ++checks; if (!value) throw new AssertionError(message);
  }
  private static void erase(File directory) throws IOException {
    if (!directory.exists()) return;
    Files.walkFileTree(directory.toPath(),new SimpleFileVisitor<Path>() {
      public FileVisitResult visitFile(Path path,BasicFileAttributes attrs)throws IOException {
        Files.delete(path);return FileVisitResult.CONTINUE;
      }
      public FileVisitResult postVisitDirectory(Path path,IOException error)throws IOException {
        if(error!=null)throw error;Files.delete(path);return FileVisitResult.CONTINUE;
      }
    });
  }
  private static ArchiveImports.Group group(File archive)throws IOException {
    return ArchiveImports.groups(Collections.singletonList(new ArchiveImports.Source() {
      public String name(){return "fresh-install.rar";}
      public InputStream open()throws IOException{return new FileInputStream(archive);}
    })).get(0);
  }
  private static ArchiveImports.Limits limits() {return new ArchiveImports.Limits(1<<20,1<<20,1<<20,100);}
  private static final class SpaceFile extends File {
    final long free; final boolean exists;
    SpaceFile(long free,boolean exists){super("/synthetic-space");this.free=free;this.exists=exists;}
    public long getUsableSpace(){return free;}
    public boolean isDirectory(){return exists;}
  }
  private static void space(long free,boolean exists,long request,String expected)throws Exception {
    Method method=ArchiveImports.class.getDeclaredMethod("requireSpace",File.class,long.class);
    method.setAccessible(true);
    try {
      method.invoke(null,new SpaceFile(free,exists),request);
      check(expected==null,"space expected failure "+expected);
    }catch(InvocationTargetException e) {
      check(e.getCause() instanceof IOException,"space IOException");
      check(expected!=null&&e.getCause().getMessage().contains(expected),"space error "+e.getCause());
    }
  }
  public static void main(String[] args)throws Exception {
    File root=new File(args[0]).getCanonicalFile(),archive=new File(args[1]).getCanonicalFile();
    root.mkdirs();
    File cache=new File(root,"cache"),privateRoot=ImportStaging170.directory(new File(root,"no_backup"));
    cache.mkdirs();Files.write(new File(cache,"disposable.bin").toPath(),new byte[]{1});
    check(!privateRoot.exists(),"fresh installation has no staging tree");
    boolean[] evicted={false};
    File extracted;
    try(ArchiveImports.Prepared prepared=ArchiveImports.prepare(group(archive),privateRoot,limits(),(name,size)->{
      if(!evicted[0]){erase(cache);evicted[0]=true;}return true;
    },null)) {
      check(evicted[0]&&!cache.exists(),"cache really deleted during extraction");
      check(!prepared.files.isEmpty(),"RAR extracted despite cache eviction");
      for(ArchiveImports.Entry entry:prepared.files) {
        check(entry.file.getCanonicalPath().startsWith(privateRoot.getCanonicalPath()+File.separator),"private work root");
        check(entry.file.isFile()&&entry.file.length()==entry.size,"exact declared bytes");
      }
      extracted=prepared.files.get(0).file;
    }
    check(!extracted.exists(),"close removes extracted files");
    check(privateRoot.list().length==0,"close removes stage");

    // Stale work is removed on first use, while two live stages stay independent.
    File secondRoot=new File(root,"fresh-no-backup/archive-work");
    File stale=new File(secondRoot,"archive-import-old/files/leftover");
    stale.getParentFile().mkdirs();Files.write(stale.toPath(),new byte[]{2});
    File keep=new File(secondRoot,"unrelated");Files.write(keep.toPath(),new byte[]{3});
    try(ArchiveImports.Prepared first=ArchiveImports.prepare(group(archive),secondRoot,limits(),null,null)) {
      check(!stale.exists()&&keep.exists(),"cleanup only abandoned stages");
      File firstFile=first.files.get(0).file;
      try(ArchiveImports.Prepared second=ArchiveImports.prepare(group(archive),secondRoot,limits(),null,null)) {
        check(firstFile.exists(),"second import preserves active first stage");
        check(!firstFile.equals(second.files.get(0).file),"unique stage paths");
      }
      check(firstFile.exists(),"second close preserves first stage");
    }
    check(keep.exists(),"unrelated work root file preserved");

    File legacy=new File(root,"legacy-cache"),old=new File(legacy,"archive-import-abandoned/files/leftover");
    old.getParentFile().mkdirs();Files.write(old.toPath(),new byte[]{4});
    File unrelated=new File(legacy,"other-cache");Files.write(unrelated.toPath(),new byte[]{5});
    ImportStaging170.cleanLegacyCache(legacy);
    check(!old.exists()&&unrelated.exists(),"legacy cleanup only abandoned archive work");
    File activeLegacy=new File(root,"active-legacy-cache");
    try(ArchiveImports.Prepared active=ArchiveImports.prepare(group(archive),activeLegacy,limits(),null,null)) {
      ImportStaging170.cleanLegacyCache(activeLegacy);
      check(active.files.get(0).file.exists(),"legacy cleanup does not delete active work");
    }

    // Cancellation and a damaged RAR leave no active files behind.
    try {
      ArchiveImports.prepare(group(archive),privateRoot,limits(),null,(message,done,total)->false);
      throw new AssertionError("expected cancellation");
    }catch(IOException e){check(e.getMessage().contains("cancelled"),"cancel message");}
    check(privateRoot.list().length==0,"cancel cleanup");
    File damaged=new File(root,"damaged.rar");byte[] bytes=Files.readAllBytes(archive.toPath());
    Files.write(damaged.toPath(),Arrays.copyOf(bytes,bytes.length-7));
    try {
      ArchiveImports.prepare(group(damaged),privateRoot,limits(),null,null);
      throw new AssertionError("expected damaged archive failure");
    }catch(IOException e){check(e.getMessage()!=null&&!e.getMessage().isEmpty(),"decoder error kept");}
    check(privateRoot.list().length==0,"decoder failure cleanup");

    long reserve=64L<<20;
    space(0,true,65536,"0 MiB");
    space(0,false,65536,"no longer available");
    space(reserve-1,true,1,"free space");
    space(reserve,true,1,"free space");
    space(reserve+65536,true,65536,null);
    space(Long.MAX_VALUE,true,Long.MAX_VALUE,"free space");
    space(Long.MAX_VALUE,true,-1,"free space");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"actualJni\":true}");
  }
}
