package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;
import java.util.stream.Stream;

/** Real Java/JNI regression for trusted Android cache aliases and untrusted descendants. */
public final class ArchiveCacheAlias129Test {
  interface Action { void run() throws Exception; }
  static Path fixtures,work,corrupt,traversal,zip;
  static int checks,cases,failures,sequence;
  static final ArchiveImports.Limits LIMITS=new ArchiveImports.Limits(32L<<20,32L<<20,16L<<20,10000);
  static final ArchiveImports.Progress GO=(message,done,total)->true;
  static final ArchiveImports.Filter ALL=(name,size)->true;
  static final NativeArchive.Callback NATIVE=new NativeArchive.Callback(){
    public boolean accept(String name,long size){return true;}
    public boolean progress(long done,long total){return true;}
  };
  static void need(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static void test(String name,Action action){cases++;try{action.run();System.out.println("PASS "+name);}catch(Exception|AssertionError error){failures++;System.out.println("FAIL "+name+": "+error);error.printStackTrace(System.out);}}
  static Path fresh(String label)throws IOException {Path path=work.resolve((++sequence)+"-"+label);Files.createDirectories(path);return path;}
  static final class Cache {
    final Path root,real,alias;
    Cache(String label,boolean existing)throws IOException {
      root=fresh(label);Path data=Files.createDirectories(root.resolve("data/data"));
      Files.createDirectories(root.resolve("data/user"));
      Files.createSymbolicLink(root.resolve("data/user/0"),data);
      real=data.resolve("org.openbw.androidtest/cache");alias=root.resolve("data/user/0/org.openbw.androidtest/cache");
      if(existing)Files.createDirectories(real);
    }
  }
  static ArchiveImports.Source source(Path path,String name){return new ArchiveImports.Source(){
    public String name(){return name;}
    public InputStream open()throws IOException{return Files.newInputStream(path);}
  };}
  static ArchiveImports.Prepared prepare(File cache,List<ArchiveImports.Source> inputs,ArchiveImports.Progress progress)throws IOException {
    List<ArchiveImports.Group> groups=ArchiveImports.groups(inputs);need(groups.size()==1,"Expected one archive group");
    return ArchiveImports.prepare(groups.get(0),cache,LIMITS,ALL,progress);
  }
  static ArchiveImports.Prepared prepare(File cache,String name,ArchiveImports.Progress progress)throws IOException {
    return prepare(cache,Arrays.asList(source(fixtures.resolve(name),name)),progress);
  }
  static void empty(Path cache)throws IOException {try(Stream<Path> files=Files.list(cache)){need(files.count()==0,"Private staging leaked at "+cache);}}
  static String sha(Path file)throws Exception {MessageDigest digest=MessageDigest.getInstance("SHA-256");try(InputStream in=Files.newInputStream(file)){byte[] b=new byte[4096];for(int n;(n=in.read(b))>=0;)if(n>0)digest.update(b,0,n);}StringBuilder text=new StringBuilder();for(byte b:digest.digest())text.append(String.format(Locale.ROOT,"%02x",b&255));return text.toString();}
  static Map<String,String> expected=new LinkedHashMap<>();
  static void verified(ArchiveImports.Prepared prepared,Path canonical)throws Exception {
    need(prepared.archive&&prepared.files.size()==expected.size(),"Wrong RAR file count");
    for(ArchiveImports.Entry entry:prepared.files){
      need(entry.file.toPath().startsWith(canonical),"Staging retained the trusted alias: "+entry.file);
      need(entry.file.getAbsoluteFile().equals(entry.file.getCanonicalFile()),"Extracted path is not canonical");
      need(sha(entry.file.toPath()).equals(expected.get(entry.name)),"Extracted file differs: "+entry.name);
    }
  }
  static void rejects(Action action,String expectedError)throws Exception {
    boolean failed=false;
    try{action.run();}catch(IOException error){failed=true;if(expectedError!=null)need(error.getMessage().contains(expectedError),"Wrong rejection: "+error.getMessage());}
    need(failed,"Unsafe extraction unexpectedly succeeded");
  }
  static Path onlyStage(Path cache)throws IOException {
    try(Stream<Path> files=Files.list(cache)){Path[] stages=files.filter(p->p.getFileName().toString().startsWith("archive-import-")).toArray(Path[]::new);need(stages.length==1,"Expected one staging folder");return stages[0];}
  }
  static void direct(Path input,Path output)throws IOException {
    NativeArchive.extract(new String[]{input.toString()},output.toString(),32L<<20,16L<<20,10000,NATIVE);
  }
  static void summary(){System.out.println("RESULT {\"passed\":"+(failures==0)+",\"cases\":"+cases+",\"checks\":"+checks+",\"failures\":"+failures+"}");if(failures>0)throw new AssertionError(failures+" failed tests");}
  public static void main(String[] args)throws Exception {
    boolean baseline=args[0].equals("baseline");fixtures=Paths.get(args[1]);work=Paths.get(args[2]);Files.createDirectories(work);
    for(String line:Files.readAllLines(Paths.get(args[3]))){String[] fields=line.split("\\t");expected.put(fields[0],fields[1]);}
    corrupt=Paths.get(args[4]);traversal=Paths.get(args[5]);zip=Paths.get(args[6]);
    test("unchanged native decoder succeeds with a real cache path",()->{
      Cache cache=new Cache("plain",true);try(ArchiveImports.Prepared p=prepare(cache.real.toFile(),"rar5-solid.rar",GO)){verified(p,cache.real);}empty(cache.real);
    });
    if(baseline){
      test("delivered 1.6.2 reproduces the reported alias rejection",()->{
        Cache cache=new Cache("baseline-alias",true);
        rejects(()->{try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),"rar5-solid.rar",GO)){}},"Archive staging paths cannot contain links.");empty(cache.real);
      });summary();return;
    }
    test("trusted Android-style ancestor alias resolves before native extraction",()->{
      Cache cache=new Cache("android-alias",true);try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),"rar5-solid.rar",GO)){verified(p,cache.real);}empty(cache.real);
    });
    test("trusted cache itself may be a directory alias",()->{
      Cache cache=new Cache("cache-leaf",true);Path leaf=cache.root.resolve("cache-link");Files.createSymbolicLink(leaf,cache.real);
      try(ArchiveImports.Prepared p=prepare(leaf.toFile(),"rar4-solid.rar",GO)){verified(p,cache.real);}empty(cache.real);
    });
    test("nonexistent cache is created beneath the resolved ancestor",()->{
      Cache cache=new Cache("missing-cache",false);need(!Files.exists(cache.real),"Cache already exists");
      try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),"rar5.rar",GO)){verified(p,cache.real);}empty(cache.real);
    });
    test("multiple trusted directory aliases resolve to one stage root",()->{
      Cache cache=new Cache("nested-alias",true);Path alias=cache.root.resolve("second-alias");Files.createSymbolicLink(alias,cache.root.resolve("data/user/0"));
      try(ArchiveImports.Prepared p=prepare(alias.resolve("org.openbw.androidtest/cache").toFile(),"rar5.rar",GO)){verified(p,cache.real);}empty(cache.real);
    });
    test("split solid RAR parts import through the trusted cache alias",()->{
      Cache cache=new Cache("split",true);List<ArchiveImports.Source> parts=new ArrayList<>();
      for(int i=5;i>=1;i--){String name="rar5-solid-volume.part"+i+".rar";parts.add(source(fixtures.resolve(name),name));}
      try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),parts,GO)){verified(p,cache.real);}empty(cache.real);
    });
    test("alias and real-path imports keep active stages and clean only abandoned stages",()->{
      Cache cache=new Cache("active-stages",true);Path stale=Files.createDirectory(cache.real.resolve("archive-import-abandoned"));Files.write(stale.resolve("old"),new byte[]{1});
      try(ArchiveImports.Prepared first=prepare(cache.alias.toFile(),"rar5.rar",GO)){
        need(!Files.exists(stale),"Abandoned stage survived");verified(first,cache.real);
        try(ArchiveImports.Prepared second=prepare(cache.real.toFile(),"rar4.rar",GO)){verified(second,cache.real);verified(first,cache.real);}
        verified(first,cache.real);
      }empty(cache.real);
    });
    test("cancellation through the alias removes partial staging",()->{
      Cache cache=new Cache("cancel",true);rejects(()->{try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),"rar5-solid.rar",(m,d,t)->!(m.startsWith("Reading")&&d>0))){}},"cancel");empty(cache.real);
    });
    test("corrupt RAR through alias still fails CRC and clears staging",()->{
      Cache cache=new Cache("crc",true);rejects(()->{try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),Arrays.asList(source(corrupt,"bad.rar")),GO)){}},"checksum");empty(cache.real);
    });
    test("archive traversal remains rejected after root canonicalization",()->{
      Cache cache=new Cache("traversal",true);rejects(()->{try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),Arrays.asList(source(traversal,"bad.rar")),GO)){}},"path");empty(cache.real);
    });
    test("RAR symlink member remains rejected through a valid alias",()->{
      Cache cache=new Cache("member-link",true);rejects(()->{try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),"symlink-rar5.rar",GO)){}},"links");empty(cache.real);
    });
    test("untrusted staged input link remains rejected without touching its target",()->{
      Cache cache=new Cache("input-swap",true);Path external=cache.root.resolve("outside.rar");Files.copy(fixtures.resolve("rar5.rar"),external);String before=sha(external);final boolean[] swapped={false};
      rejects(()->{try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),"rar5.rar",(message,done,total)->{
        if(message.startsWith("Checking")&&!swapped[0]){Path input=onlyStage(cache.real).resolve("input/rar5.rar");Files.delete(input);Files.createSymbolicLink(input,external);swapped[0]=true;}return true;
      })){}},"cannot contain links");need(swapped[0],"Input link injection did not run");need(sha(external).equals(before),"External input changed");empty(cache.real);
    });
    test("untrusted staged output link remains rejected and external sentinel survives",()->{
      Cache cache=new Cache("output-swap",true);Path outside=Files.createDirectory(cache.root.resolve("outside"));Path sentinel=Files.write(outside.resolve("sentinel"),new byte[]{1,2,3});final boolean[] swapped={false};
      rejects(()->{try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),"rar5.rar",(message,done,total)->{
        if(message.startsWith("Checking")&&!swapped[0]){Path output=onlyStage(cache.real).resolve("files");Files.delete(output);Files.createSymbolicLink(output,outside);swapped[0]=true;}return true;
      })){}},"cannot contain links");need(swapped[0],"Output link injection did not run");need(Arrays.equals(Files.readAllBytes(sentinel),new byte[]{1,2,3}),"External sentinel changed");try(Stream<Path> files=Files.list(outside)){need(files.count()==1,"Untrusted output target received files");}empty(cache.real);
    });
    test("direct native API still rejects an uncanonicalized input ancestor",()->{
      Cache cache=new Cache("native-input-ancestor",true);Path input=cache.real.resolve("valid.rar");Files.copy(fixtures.resolve("rar5.rar"),input);Path output=Files.createDirectory(cache.root.resolve("output"));
      rejects(()->direct(cache.alias.resolve("valid.rar"),output),"cannot contain links");empty(output);need(Files.isRegularFile(input),"Input was removed");
    });
    test("direct native API still rejects an uncanonicalized output ancestor",()->{
      Cache cache=new Cache("native-output-ancestor",true);Path input=cache.root.resolve("valid.rar");Files.copy(fixtures.resolve("rar5.rar"),input);Path output=Files.createDirectory(cache.real.resolve("output"));
      rejects(()->direct(input,cache.alias.resolve("output")),"cannot contain links");empty(output);
    });
    test("direct native API still rejects a linked input file",()->{
      Path root=fresh("native-input-leaf");Path input=root.resolve("link.rar");Files.createSymbolicLink(input,fixtures.resolve("rar5.rar"));Path output=Files.createDirectory(root.resolve("output"));
      rejects(()->direct(input,output),"cannot contain links");empty(output);
    });
    test("direct native API still rejects a linked output directory",()->{
      Path root=fresh("native-output-leaf");Path output=Files.createDirectory(root.resolve("output"));Path link=root.resolve("link");Files.createSymbolicLink(link,output);
      rejects(()->direct(fixtures.resolve("rar5.rar"),link),"cannot contain links");empty(output);
    });
    test("ZIP staging also resolves only the trusted cache root",()->{
      Cache cache=new Cache("zip",true);try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),Arrays.asList(source(zip,"maps.zip")),GO)){
        need(p.archive&&p.files.size()==1,"Wrong ZIP output");ArchiveImports.Entry entry=p.files.get(0);need(entry.file.toPath().startsWith(cache.real),"ZIP stage retained alias");need(Arrays.equals(Files.readAllBytes(entry.file.toPath()),new byte[]{1,10,20,30}),"ZIP payload changed");
      }empty(cache.real);
    });
    test("direct file staging also resolves only the trusted cache root",()->{
      Cache cache=new Cache("direct",true);Path input=Files.write(cache.root.resolve("map.scx"),new byte[]{1,10,20,30});try(ArchiveImports.Prepared p=prepare(cache.alias.toFile(),Arrays.asList(source(input,"map.scx")),GO)){
        need(!p.archive&&p.files.size()==1,"Wrong direct output");need(p.files.get(0).file.toPath().startsWith(cache.real),"Direct stage retained alias");need(Arrays.equals(Files.readAllBytes(p.files.get(0).file.toPath()),new byte[]{1,10,20,30}),"Direct payload changed");
      }empty(cache.real);
    });summary();
  }
}
