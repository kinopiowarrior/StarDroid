package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;

public final class ContentImportTransaction128Harness {
  static int checks;
  static void check(boolean ok,String message){checks++;if(!ok)throw new AssertionError(message);}
  static void write(File file,String value)throws IOException{File parent=file.getParentFile();if(!parent.isDirectory())parent.mkdirs();Files.write(file.toPath(),value.getBytes("UTF-8"));}
  static String read(File file)throws IOException{return new String(Files.readAllBytes(file.toPath()),"UTF-8");}
  static void move(File from,File to)throws IOException{Files.move(from.toPath(),to.toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);}
  static final class Stop extends Error {}
  static void marker(File path)throws IOException{try(DataOutputStream out=new DataOutputStream(new FileOutputStream(path))){out.writeInt(0x53444931);}}
  static void replacements(ContentImportTransaction transaction)throws IOException {
    write(new File(transaction.output(),"mpq/STARDAT.MPQ"),"new-star");write(new File(transaction.output(),"mpq/BROODAT.MPQ"),"new-broo");
  }
  public static void main(String[] args)throws Exception {
    File root=new File(args[0]);root.mkdirs();File star=new File(root,"mpq/STARDAT.MPQ"),broo=new File(root,"mpq/BROODAT.MPQ");
    write(star,"old-star");write(broo,"old-broo");
    try(ContentImportTransaction tx=ContentImportTransaction.begin(root)) {
      replacements(tx);ContentImportTransaction.recover(root);check(new File(tx.output(),"mpq/STARDAT.MPQ").isFile(),"Activity recreation removed a live import");
      try{ContentImportTransaction.begin(root);throw new AssertionError("Concurrent transaction accepted");}catch(IOException expected){checks++;}
      tx.commit();
    }
    check(read(star).equals("new-star")&&read(broo).equals("new-broo"),"Successful batch not installed");
    check(!new File(root,"content-import.pending").exists(),"Completed staging was not cleaned");
    for(int stop=1;stop<=4;stop++) {
      write(star,"old-star");write(broo,"old-broo");final int fail=stop;final int[] calls={0};
      try(ContentImportTransaction tx=ContentImportTransaction.begin(root)) {
        replacements(tx);try{tx.commit((from,to)->{if(++calls[0]==fail)throw new IOException("Injected I/O failure");move(from,to);});throw new AssertionError("Failed replacement succeeded");}catch(IOException expected){checks++;}
      }
      check(read(star).equals("old-star")&&read(broo).equals("old-broo"),"Failed batch damaged current files");
    }
    for(int stop=1;stop<=4;stop++) {
      write(star,"old-star");write(broo,"old-broo");final int fail=stop;final int[] calls={0};
      try(ContentImportTransaction tx=ContentImportTransaction.begin(root)) {
        replacements(tx);tx.commit((from,to)->{if(++calls[0]==fail)throw new Stop();move(from,to);});
      }catch(Stop expected){checks++;}
      check(new File(root,"content-import.pending/journal").isFile(),"Interrupted journal discarded");
      ContentImportTransaction.recover(root);
      check(read(star).equals("old-star")&&read(broo).equals("old-broo"),"Recovery did not restore all old files");
    }
    File graphics=new File(root,"hd2-unit-sprites");graphics.mkdir();File pointer=new File(graphics,"current");
    for(int stop=1;stop<=6;stop++) {
      write(pointer,"pack-old");write(star,"old-star");write(broo,"old-broo");final int fail=stop;final int[] calls={0};
      try(ContentImportTransaction tx=ContentImportTransaction.begin(root)) {
        replacements(tx);write(new File(tx.stageGraphicsPointer(graphics),"current"),"pack-new");
        tx.commit((from,to)->{move(from,to);if(++calls[0]==fail)throw new Stop();});
      }catch(Stop expected){checks++;}
      ContentImportTransaction.recover(root,true);
      check(read(pointer).equals("pack-old")&&read(star).equals("old-star")&&read(broo).equals("old-broo"),
          "Split graphics/core generation after interruption "+stop);
    }
    try(ContentImportTransaction tx=ContentImportTransaction.begin(root)) {
      replacements(tx);write(new File(tx.stageGraphicsPointer(graphics),"current"),"pack-new");tx.commit();
    }
    check(read(star).equals("new-star")&&read(pointer).equals("pack-new"),"Graphics/core did not commit together");
    write(star,"old-star");write(broo,"old-broo");
    Files.delete(broo.toPath());
    try(ContentImportTransaction tx=ContentImportTransaction.begin(root)) {
      replacements(tx);final int[] calls={0};tx.commit((from,to)->{move(from,to);if(++calls[0]==1)throw new Stop();});
    }catch(Stop expected){checks++;}
    ContentImportTransaction.recover(root);check(!broo.exists()&&read(star).equals("old-star"),"Recovery retained a new partial file");
    try(ContentImportTransaction tx=ContentImportTransaction.begin(root)) {
      write(new File(tx.output(),"foreign.txt"),"invalid");try{tx.commit();throw new AssertionError("Unknown output accepted");}catch(IOException expected){checks++;}
    }
    File sentinel=new File(root,"sentinel.txt");write(sentinel,"keep");
    File work=new File(root,"content-import.pending");work.mkdir();write(new File(work,"not-ours"),"keep");
    try{ContentImportTransaction.recover(root);throw new AssertionError("Foreign staging removed");}catch(IOException expected){checks++;}
    check(read(new File(work,"not-ours")).equals("keep"),"Foreign folder was deleted");Files.delete(new File(work,"not-ours").toPath());Files.delete(work.toPath());
    work.mkdir();marker(new File(work,"owner"));new File(work,"backup").mkdir();
    try(DataOutputStream out=new DataOutputStream(new FileOutputStream(new File(work,"journal")))){out.writeInt(0x53444931);out.writeInt(1);out.writeUTF("../sentinel.txt");out.writeBoolean(false);}
    try{ContentImportTransaction.recover(root);throw new AssertionError("Unsafe journal accepted");}catch(IOException expected){checks++;}
    check(read(sentinel).equals("keep"),"Recovery escaped game-data directory");
    Files.delete(new File(work,"journal").toPath());Files.delete(new File(work,"backup").toPath());Files.delete(new File(work,"owner").toPath());Files.delete(work.toPath());
    Files.delete(star.toPath());Files.createSymbolicLink(star.toPath(),sentinel.toPath());
    try(ContentImportTransaction tx=ContentImportTransaction.begin(root)) {
      replacements(tx);try{tx.commit();throw new AssertionError("Symlink target accepted");}catch(IOException expected){checks++;}
    }
    check(Files.isSymbolicLink(star.toPath())&&read(sentinel).equals("keep"),"Symlink target was followed or replaced");Files.delete(star.toPath());
    write(star,"committed");work.mkdir();marker(new File(work,"owner"));marker(new File(work,"committed"));File backup=new File(work,"backup");backup.mkdir();write(new File(backup,"0"),"old");
    ContentImportTransaction.recover(root);check(read(star).equals("committed")&&!work.exists(),"Completed journal was rolled back");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+"}");
  }
}
