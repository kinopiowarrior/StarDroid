package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;

/** Full private multipart input -> production RAR staging -> CASC -> atomic selection. */
public final class RemasteredRarLive128Test {
  static void need(boolean ok,String message)throws IOException {if(!ok)throw new IOException(message);}
  static String sha(File file)throws Exception {
    MessageDigest digest=MessageDigest.getInstance("SHA-256");byte[] data=new byte[1<<20];
    try(InputStream input=new FileInputStream(file)){for(int n;(n=input.read(data))>=0;)if(n>0)digest.update(data,0,n);}
    StringBuilder out=new StringBuilder();for(byte b:digest.digest())out.append(String.format(Locale.ROOT,"%02x",b&255));return out.toString();
  }
  static String run(String... command)throws IOException {
    Process process=new ProcessBuilder(command).redirectErrorStream(true).start();ByteArrayOutputStream output=new ByteArrayOutputStream();
    try(InputStream in=process.getInputStream()){byte[] b=new byte[8192];for(int n;(n=in.read(b))>=0;)if(n>0)output.write(b,0,n);}
    try {need(process.waitFor()==0,"Native validation failed: "+new String(output.toByteArray(),StandardCharsets.UTF_8));}
    catch(InterruptedException error){Thread.currentThread().interrupt();process.destroy();throw new IOException("Interrupted",error);}
    return new String(output.toByteArray(),StandardCharsets.UTF_8).trim();
  }
  static ArchiveImports.Source source(File file, String name){return new ArchiveImports.Source(){public String name(){return name;}public InputStream open()throws IOException{return new FileInputStream(file);}};}
  public static void main(String[]args)throws Exception {
    need(args.length==7,"Usage: VOLUMES INSTALL_REFERENCE INPUT_HASHES OUTPUT_REFERENCE WORK CASC_TOOL VALIDATOR");
    File volumes=new File(args[0]),reference=new File(args[1]),expected=new File(args[3]),work=new File(args[4]);
    File root=new File(work,"graphics"),cache=new File(work,"cache");Files.createDirectories(root.toPath());Files.createDirectories(cache.toPath());
    List<ArchiveImports.Source> selected=new ArrayList<>();
    for(int i=1;i<=54;++i){Path original=new File(volumes,String.format(Locale.ROOT,"Data.part%02d.rar",i)).toPath().toRealPath();selected.add(source(original.toFile(),original.getFileName().toString()));}
    selected.add(source(new File(reference,".build.info"),".build.info"));Collections.reverse(selected);
    File previous=new File(root,"pack-previous");Files.createDirectories(previous.toPath());
    try(java.util.stream.Stream<Path> paths=Files.walk(expected.toPath())){
      for(Iterator<Path> it=paths.iterator();it.hasNext();){Path path=it.next();if(!Files.isRegularFile(path))continue;Path target=previous.toPath().resolve(expected.toPath().relativize(path));Files.createDirectories(target.getParent());Files.createLink(target,path);}
    }
    Hd2SpritePack.select(root,previous,false);byte[] previousPointer=Files.readAllBytes(new File(root,"current").toPath());
    List<String> inventory=Files.readAllLines(new File(args[2]).toPath(),StandardCharsets.UTF_8);
    long[] inputBytes={0};int[] inputFiles={0};String[] phase={""};long[] next={0};
    RemasteredPack.Progress progress=(message,done,total)->{
      if(!message.equals(phase[0])||done>=next[0]){System.out.println("PROGRESS "+message+" "+done+"/"+total);phase[0]=message;next[0]=done+(512L<<20);}return true;};
    RemasteredPack.Extractor casc=(input,output,callback)->{
      try {
        for(String line:inventory){String[] fields=line.split("\\t");File file=new File(input,fields[0]);long size=Long.parseLong(fields[1]);
          need(file.isFile()&&file.length()==size&&sha(file).equals(fields[2]),"RAR output mismatch: "+fields[0]);++inputFiles[0];inputBytes[0]+=size;}
        need(Arrays.equals(Files.readAllBytes(new File(input,".build.info").toPath()),Files.readAllBytes(new File(reference,".build.info").toPath())),"Companion metadata changed");
        need(cache.listFiles()!=null&&cache.listFiles().length==0,"Compressed/extracted preparation survived the move-only handoff");
        System.out.println("PASS complete RAR output matches "+inputFiles[0]+" independently extracted files / "+inputBytes[0]+" bytes");
        String result=run(args[5],input.getAbsolutePath(),output.getAbsolutePath());need(result.contains("success=1"),"CASC import rejected the staged installation");System.out.println("PASS "+result);return 999;
      }catch(IOException e){throw e;}catch(Exception e){throw new IOException(e);}
    };
    RemasteredPack.Result result=RemasteredPack.install(root,RemasteredPack.archiveSource(selected,cache),casc,
        directory->Integer.parseInt(run(args[6],directory.getAbsolutePath())),progress);
    File generation=Hd2SpritePack.current(root);need(result.sprites==999&&Hd2SpritePack.enabled(root),"Full HD catalog was not activated");
    need(previous.isDirectory()&&!generation.equals(previous)&&!Arrays.equals(previousPointer,Files.readAllBytes(new File(root,"current").toPath())),"Atomic selection or previous generation retention failed");
    int files=0;long bytes=0;
    try(java.util.stream.Stream<Path> paths=Files.walk(expected.toPath())){
      for(Iterator<Path> it=paths.iterator();it.hasNext();){Path path=it.next();if(!Files.isRegularFile(path))continue;File actual=new File(generation,expected.toPath().relativize(path).toString());
        need(actual.isFile()&&actual.length()==Files.size(path)&&sha(actual).equals(sha(path.toFile())),"CASC generation mismatch: "+path.getFileName());++files;bytes+=actual.length();}
    }
    long actualCount;try(java.util.stream.Stream<Path> paths=Files.walk(generation.toPath())){actualCount=paths.filter(Files::isRegularFile).count();}
    need(actualCount==files+1&&new File(generation,"pack-info.txt").isFile(),"Unexpected generation files");
    for(File file:root.listFiles())need(!file.getName().startsWith("import-"),"Incoming installation survived commit");
    need(cache.listFiles()!=null&&cache.listFiles().length==0,"Archive cache survived commit");
    System.out.println("RESULT {\"passed\":true,\"volumes\":54,\"archiveFiles\":"+inputFiles[0]+",\"archiveBytes\":"+inputBytes[0]+",\"generationFiles\":"+files+",\"generationBytes\":"+bytes+",\"validatedSprites\":"+result.sprites+",\"downloadSuffixNames\":true,\"singleExpandedCopy\":true,\"previousGenerationPreserved\":true}");
  }
}
