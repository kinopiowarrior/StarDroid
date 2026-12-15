package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;

/** Runs patch replacements through production staging and commit; real JNI handles RAR. */
public final class PatchReplacement138Harness {
  static int checks, cases;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static void write(File file,byte[] bytes)throws IOException{file.getParentFile().mkdirs();Files.write(file.toPath(),bytes);}
  static byte[] read(File file)throws IOException{return Files.readAllBytes(file.toPath());}
  static ArchiveImports.Source source(File file,String name){return new ArchiveImports.Source(){
    public String name(){return name;}public InputStream open()throws IOException{return new FileInputStream(file);}
  };}
  static List<ArchiveImports.Source> sources(File directory,String...names){
    ArrayList<ArchiveImports.Source> list=new ArrayList<>();
    for(String name:names)list.add(source(new File(directory,name),name));return list;
  }
  static void install(List<ArchiveImports.Source> sources,File root,File cache,ArchiveImports.Progress progress)throws IOException{
    for(ArchiveImports.Group group:ArchiveImports.groups(sources))
      try(ArchiveImports.Prepared staged=ArchiveImports.prepare(group,cache,GameContentImport.LIMITS,GameContentImport::accept,progress)){
        GameContentImport.install(staged,group.name,root,id->Collections.emptyList(),progress);
      }
  }
  static void clean(File root,File cache)throws IOException{
    check(!new File(root,"content-import.pending").exists(),"Old patch backup/staging retained after completion");
    File[] entries=new File(root,"mpq").listFiles();check(entries!=null,"Missing MPQ directory");
    int patches=0;for(File entry:entries)if(entry.getName().toLowerCase(Locale.ROOT).startsWith("patch_rt")){
      patches++;check(entry.getName().equals("patch_rt.mpq"),"Noncanonical patch was retained");
    }
    check(patches==1,"Patch copies accumulated: "+patches);
    check(new String(read(new File(root,"saves/keep.sav")),"UTF-8").equals("keep-save"),"Unrelated save changed");
    check(new String(read(new File(root,"custom-maps/keep.scx")),"UTF-8").equals("keep-map"),"Unrelated map changed");
    check(cache.listFiles()!=null && cache.listFiles().length==0,"Archive staging retained after close");
  }
  public static void main(String[] args)throws Exception{
    File fixtures=new File(args[0]),generated=new File(args[1]),root=new File(args[2]),cache=new File(args[3]);
    root.mkdirs();cache.mkdirs();File patch=new File(root,"mpq/patch_rt.mpq");
    byte[] old=read(new File(generated,"old.mpq")),next=read(new File(generated,"next.mpq"));
    write(patch,old);write(new File(root,"saves/keep.sav"),"keep-save".getBytes("UTF-8"));
    write(new File(root,"custom-maps/keep.scx"),"keep-map".getBytes("UTF-8"));
    for(String name:new String[]{"patch_rt.mpq","PATCH_RT.MPQ","Patch_rt (7).mpq"}){
      final byte[] before=read(patch);final boolean[] atCommit={false};
      install(Collections.singletonList(source(new File(generated,"next.mpq"),name)),root,cache,(message,done,total)->{
        check(Arrays.equals(read(patch),before),"Installed patch changed before validation/commit");
        if(message.startsWith("Installing validated"))atCommit[0]=true;return true;
      });
      check(atCommit[0]&&Arrays.equals(read(patch),next),"Direct import did not replace patch bytes");clean(root,cache);cases++;
      write(patch,old);
    }
    for(String name:new String[]{"patch.zip","nested-patch.zip","nested-rar.zip"}){
      write(patch,old);install(sources(generated,name),root,cache,null);
      byte[] expected=name.equals("nested-rar.zip")?read(new File(fixtures,"patch_rt.mpq")):next;
      check(Arrays.equals(read(patch),expected),"ZIP/nested import retained previous patch: "+name);clean(root,cache);cases++;
    }
    for(String[] names:new String[][]{{"base-rar4.rar"},{"base-rar5.rar"},
        {"split-rar4.r00","split-rar4.rar"},{"split-rar5.part2.rar","split-rar5.part1.rar"}}){
      write(patch,old);install(sources(fixtures,names),root,cache,null);
      check(Arrays.equals(read(patch),read(new File(fixtures,"patch_rt.mpq"))),"RAR import retained previous patch");clean(root,cache);cases++;
    }
    for(String name:new String[]{"invalid.zip","duplicates.zip","nested-duplicates.zip","patch.zip"}){
      write(patch,old);boolean failed=false;
      try{install(sources(generated,name),root,cache,(message,done,total)->!(name.equals("patch.zip")&&message.startsWith("Installing validated")));}
      catch(IOException expected){failed=true;}
      check(failed,"Invalid/duplicate/cancelled import succeeded: "+name);
      check(Arrays.equals(read(patch),old),"Failed import removed old patch: "+name);clean(root,cache);cases++;
    }
    // Interrupt at each atomic step for this exact patch path, then retry startup recovery.
    for(int stop=1;stop<=2;stop++){
      write(patch,old);final int target=stop;final int[] moves={0};
      try(ContentImportTransaction tx=ContentImportTransaction.begin(root)){
        write(new File(tx.output(),"mpq/patch_rt.mpq"),next);
        tx.commit((from,to)->{Files.move(from.toPath(),to.toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);if(++moves[0]==target)throw new Interrupted();});
      }catch(Interrupted expected){}
      check(new File(root,"content-import.pending").exists(),"Interrupted transaction lost recovery backup");
      GameContentImport.recover(root);check(Arrays.equals(read(patch),old),"Interrupted import did not restore original patch");clean(root,cache);cases++;
    }
    install(Collections.singletonList(source(new File(generated,"next.mpq"),"Patch_rt.mpq")),root,cache,null);
    GameContentImport.recover(root);check(Arrays.equals(read(patch),next),"Startup recovery rolled back committed patch");clean(root,cache);cases++;
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"cases\":"+cases+"}");
  }
  static final class Interrupted extends Error {}
}
