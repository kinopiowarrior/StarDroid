package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

/** Independent limits, integrity, grouping and lifetime tests for production Java code. */
public final class ArchiveImports128Test {
  interface Action {void run()throws Exception;}
  static final LinkedHashMap<String,Boolean> cases=new LinkedHashMap<>();
  static int checks, failures;
  static Path fixtures,work;
  static final ArchiveImports.Limits NORMAL=new ArchiveImports.Limits(32L<<20,32L<<20,8L<<20,10000);
  static final ArchiveImports.Filter ALL=(name,size)->true;
  static final ArchiveImports.Filter MAPS=(name,size)->name.toLowerCase(Locale.ROOT).endsWith(".scx");
  static final ArchiveImports.Progress GO=(message,done,total)->true;
  static void need(boolean condition,String message){checks++;if(!condition)throw new AssertionError(message);}
  static void test(String name,Action action)throws Exception{try{action.run();cases.put(name,true);System.out.println("PASS "+name);}catch(Exception|AssertionError e){failures++;cases.put(name,false);System.out.println("FAIL "+name+": "+e);e.printStackTrace(System.out);}}
  static void rejects(Action action)throws Exception{boolean failed=false;try{action.run();}catch(IOException expected){failed=true;}need(failed,"Expected IOException");}
  static void clean()throws Exception{need(work.toFile().list().length==0,"Temporary files leaked: "+Arrays.toString(work.toFile().list()));}
  static final class Source implements ArchiveImports.Source {
    final String name;final byte[] bytes;int opens,closes;boolean failOpen,failRead;
    Source(String name,byte[] bytes){this.name=name;this.bytes=bytes;}
    public String name(){return name;}
    public InputStream open()throws IOException{
      opens++;if(failOpen)throw new IOException("Provider access lost");
      return new FilterInputStream(new ByteArrayInputStream(bytes)){public int read(byte[] b,int o,int l)throws IOException{if(failRead)throw new IOException("Provider disconnected");return super.read(b,o,l);}public void close()throws IOException{closes++;super.close();}};
    }
  }
  static Source source(String fixture)throws Exception{return new Source(fixture,Files.readAllBytes(fixtures.resolve(fixture)));}
  static List<ArchiveImports.Group> groups(ArchiveImports.Source...source)throws Exception{return ArchiveImports.groups(Arrays.asList(source));}
  static ArchiveImports.Prepared prepare(Source source,ArchiveImports.Limits limits,ArchiveImports.Filter filter,ArchiveImports.Progress progress)throws Exception{
    List<ArchiveImports.Group> groups=groups(source);need(groups.size()==1,"One source did not form one group");
    return ArchiveImports.prepare(groups.get(0),work.toFile(),limits,filter,progress);
  }
  static byte[] rar(String path,String text){return rarRows(path+"\t"+Base64.getEncoder().encodeToString(text.getBytes(StandardCharsets.UTF_8))+"\n");}
  static byte[] rarRows(String rows){byte[] body=rows.getBytes(StandardCharsets.UTF_8),out=new byte[8+body.length];byte[] magic={82,97,114,33,26,7,1,0};System.arraycopy(magic,0,out,0,8);System.arraycopy(body,0,out,8,body.length);return out;}
  static void archiveFailure(String name)throws Exception{Source input=source(name);rejects(()->{try(ArchiveImports.Prepared unused=prepare(input,NORMAL,MAPS,GO)) {}});need(input.opens==input.closes,"Input stream leaked on "+name);clean();}
  public static void main(String[] args)throws Exception {
    fixtures=Paths.get(args[0]);work=Paths.get(args[1]);Files.createDirectories(work);
    test("stored ZIP selection, names, data and cleanup",()->{
      Source input=source("stored.zip");File extracted;
      try(ArchiveImports.Prepared p=prepare(input,NORMAL,MAPS,GO)){
        need(p.archive,"ZIP reported raw");need(p.files.size()==1,"Filter did not select one map");
        ArchiveImports.Entry e=p.files.get(0);need(e.name.equals("Outer/Map.scx"),"Logical path changed");
        need(e.size==7&&new String(Files.readAllBytes(e.file.toPath()),StandardCharsets.UTF_8).equals("map-one"),"Extracted bytes differ");extracted=e.file;
      }
      need(!extracted.exists(),"Prepared.close left data");need(input.opens==1&&input.closes==1,"Source was reread or leaked");clean();
    });
    test("deflated ZIP and Unicode nested name",()->{try(ArchiveImports.Prepared p=prepare(source("deflated.zip"),NORMAL,MAPS,GO)){need(p.files.size()==1&&p.files.get(0).name.equals("maps/日本語.scx"),"Unicode name lost");need(p.files.get(0).size==700,"Deflate size mismatch");}clean();});
    test("backslashes normalized",()->{try(ArchiveImports.Prepared p=prepare(source("backslash.zip"),NORMAL,MAPS,GO)){need(p.files.get(0).name.equals("Maps/Case.SCX"),"Backslash path not normalized");}clean();});
    test("ZIP64 central directory",()->{try(ArchiveImports.Prepared p=prepare(source("zip64.zip"),NORMAL,ALL,GO)){need(p.files.size()==1&&p.files.get(0).size==9,"ZIP64 payload mismatch");}clean();});
    test("ZIP detected by bytes despite renamed extension",()->{Source input=source("stored.zip");try(ArchiveImports.Prepared p=prepare(new Source("renamed.bin",input.bytes),NORMAL,MAPS,GO)){need(p.archive&&p.files.size()==1,"Content sniff missed ZIP");}clean();});
    test("raw file passthrough",()->{Source input=new Source("single.scx","raw-map".getBytes(StandardCharsets.UTF_8));try(ArchiveImports.Prepared p=prepare(input,NORMAL,MAPS,GO)){need(!p.archive&&p.files.size()==1,"Raw map failed");need(p.files.get(0).name.equals("single.scx"),"Raw name lost");}need(input.opens==input.closes,"Raw source leaked");clean();});
    test("empty archive and filtered archive",()->{for(String name:new String[]{"empty.zip","ignored.zip"})try(ArchiveImports.Prepared p=prepare(source(name),NORMAL,MAPS,GO)){need(p.archive&&p.files.isEmpty(),"Empty selection failed");}clean();});
    for(String name:new String[]{"traversal.zip","absolute.zip","drive.zip","dot.zip","empty-component.zip","ignored-traversal.zip","case-duplicate.zip","slash-duplicate.zip","directory-collision.zip","reverse-directory-collision.zip","unicode-duplicate.zip","symlink.zip","fifo.zip","bad-crc.zip","ignored-crc.zip","truncated.zip","encrypted.zip","bzip.zip"})test("reject "+name,()->archiveFailure(name));
    test("compressed limit and cleanup",()->{rejects(()->{try(ArchiveImports.Prepared p=prepare(source("stored.zip"),new ArchiveImports.Limits(32,1<<20,1<<20,100),ALL,GO)) {}});clean();});
    test("per-file limit and cleanup",()->{rejects(()->{try(ArchiveImports.Prepared p=prepare(source("oversized.zip"),new ArchiveImports.Limits(1<<20,1<<20,1024,100),ALL,GO)) {}});clean();});
    test("aggregate expanded limit",()->{rejects(()->{try(ArchiveImports.Prepared p=prepare(source("aggregate.zip"),new ArchiveImports.Limits(1<<20,4096,4096,100),ALL,GO)) {}});clean();});
    test("entry count limit includes ignored entries",()->{rejects(()->{try(ArchiveImports.Prepared p=prepare(source("entry-limit.zip"),new ArchiveImports.Limits(1<<20,1<<20,1<<20,4),(n,s)->false,GO)) {}});clean();});
    test("more than 2000 maps",()->{try(ArchiveImports.Prepared p=prepare(source("many-maps.zip"),NORMAL,MAPS,GO)){need(p.files.size()==2501,"Large map collection truncated");}clean();});
    test("cancel while copying",()->{Source input=source("stored.zip");rejects(()->{try(ArchiveImports.Prepared p=prepare(input,NORMAL,ALL,(m,d,t)->false)) {}});need(input.opens==input.closes,"Cancelled source leaked");clean();});
    test("filter exception cleanup",()->{rejects(()->{try(ArchiveImports.Prepared p=prepare(source("stored.zip"),NORMAL,(n,s)->{throw new IOException("Filter failure");},GO)) {}});clean();});
    test("provider open failure cleanup",()->{Source input=source("stored.zip");input.failOpen=true;rejects(()->{try(ArchiveImports.Prepared p=prepare(input,NORMAL,ALL,GO)) {}});clean();});
    test("declared archive with wrong contents",()->{for(String name:new String[]{"wrong.zip","wrong.rar"})rejects(()->{try(ArchiveImports.Prepared p=prepare(new Source(name,new byte[]{1,2,3,4}),NORMAL,ALL,GO)) {}});clean();});
    test("shuffled part volumes group once in numeric order",()->{
      Source p1=new Source("Data.part01.rar",rar("one.scx","one")),p2=new Source("Data.part02.rar",rar("two.scx","two")),p3=new Source("Data.part03.rar",rar("three.scx","three"));
      List<ArchiveImports.Group> g=groups(p3,p1,p2);need(g.size()==1&&g.get(0).sources.size()==3,"Parts did not group");
      need(g.get(0).volumeNames.get(0).equalsIgnoreCase("Data.part01.rar")&&g.get(0).volumeNames.get(2).equalsIgnoreCase("Data.part03.rar"),"Parts not sorted numerically");
      try(ArchiveImports.Prepared p=ArchiveImports.prepare(g.get(0),work.toFile(),NORMAL,MAPS,GO)){need(p.archive&&p.files.size()==3,"Native group route lost entries");need(NativeArchive.lastVolumes.size()==3,"Native reader lacks volumes");}clean();
    });
    test("download suffix normalized for part grouping",()->{List<ArchiveImports.Group> g=groups(new Source("Data.part02(1).rar",rar("two.scx","two")),new Source("Data.part01 (2).rar",rar("one.scx","one")));need(g.size()==1&&g.get(0).sources.size()==2,"Download suffix split one archive");need(!g.get(0).volumeNames.get(0).contains("("),"Download suffix retained");});
    test("legacy RAR and r00 volumes",()->{List<ArchiveImports.Group> g=groups(new Source("maps.r01",rar("c.scx","c")),new Source("maps.rar",rar("a.scx","a")),new Source("maps.r00",rar("b.scx","b")));need(g.size()==1&&g.get(0).sources.size()==3,"Legacy set not grouped");need(g.get(0).volumeNames.get(0).equals("maps.rar")&&g.get(0).volumeNames.get(2).equals("maps.r01"),"Legacy set order wrong");});
    test("missing first part rejected",()->rejects(()->groups(new Source("Data.part02.rar",new byte[0]))));
    test("missing middle part rejected",()->rejects(()->groups(new Source("Data.part01.rar",new byte[0]),new Source("Data.part03.rar",new byte[0]))));
    test("orphan legacy part rejected",()->rejects(()->groups(new Source("Data.r00",new byte[0]))));
    test("duplicate volume aliases rejected",()->rejects(()->groups(new Source("Data.part01.rar",new byte[0]),new Source("data.part01(1).rar",new byte[0]))));
    test("independent raw and archives stay separate",()->{List<ArchiveImports.Group> g=groups(new Source("one.rar",rar("one.scx","one")),new Source("two.scx",new byte[]{1}),new Source("three.rar",rar("three.scx","three")));need(g.size()==3,"Unrelated selections grouped");});
    test("RAR magic detected with wrong extension",()->{int old=NativeArchive.calls;try(ArchiveImports.Prepared p=prepare(new Source("renamed.bin",rar("nested/map.scx","rar-data")),NORMAL,MAPS,GO)){need(p.archive&&p.files.size()==1&&NativeArchive.calls==old+1,"RAR signature did not route to decoder");need(NativeArchive.maxExpanded==NORMAL.maxExpanded&&NativeArchive.maxFile==NORMAL.maxFile&&NativeArchive.maxEntries==NORMAL.maxEntries,"Native safety limits lost");}clean();});
    test("RAR native failure removes partial output",()->{rejects(()->{try(ArchiveImports.Prepared p=prepare(new Source("bad.rar",rarRows("map.scx\t"+Base64.getEncoder().encodeToString(new byte[]{1})+"\nFAIL\n")),NORMAL,MAPS,GO)) {}});clean();});
    test("RAR filter callback",()->{Source input=new Source("sample.rar",rarRows("map.scx\tAQ==\nignored.txt\tAg==\n"));try(ArchiveImports.Prepared p=prepare(input,NORMAL,MAPS,GO)){need(p.files.size()==1&&p.files.get(0).name.equals("map.scx"),"RAR filter not applied");}clean();});
    test("provider read failure closes input and clears stage",()->{Source input=source("stored.zip");input.failRead=true;rejects(()->{try(ArchiveImports.Prepared p=prepare(input,NORMAL,ALL,GO)) {}});need(input.opens==1&&input.closes==1,"Broken provider stream leaked");clean();});
    test("cancel during ZIP extraction",()->{rejects(()->{try(ArchiveImports.Prepared p=prepare(source("stored.zip"),NORMAL,ALL,(m,d,t)->!m.startsWith("Reading"))) {}});clean();});
    test("cancel during native RAR callback",()->{rejects(()->{try(ArchiveImports.Prepared p=prepare(new Source("cancel.rar",rar("map.scx","data")),NORMAL,ALL,(m,d,t)->!m.startsWith("Reading"))) {}});clean();});
    test("native callback IOException cleans stage",()->{rejects(()->{try(ArchiveImports.Prepared p=prepare(new Source("cancel.rar",rar("map.scx","data")),NORMAL,ALL,(m,d,t)->{if(m.startsWith("Reading"))throw new IOException("Callback disconnected");return true;})) {}});clean();});
    test("native filter IOException cleans stage",()->{rejects(()->{try(ArchiveImports.Prepared p=prepare(new Source("filter.rar",rar("map.scx","data")),NORMAL,(n,s)->{throw new IOException("Filter unavailable");},GO)) {}});clean();});
    test("thread interrupt cancels import without leaked input",()->{Source input=source("stored.zip");try{Thread.currentThread().interrupt();rejects(()->{try(ArchiveImports.Prepared p=prepare(input,NORMAL,ALL,GO)) {}});}finally{Thread.interrupted();}need(input.opens==input.closes,"Interrupted source leaked");clean();});
    test("runtime callback failure still clears stage",()->{boolean caught=false;try(ArchiveImports.Prepared p=prepare(source("stored.zip"),NORMAL,(n,s)->{throw new IllegalStateException("Provider failure");},GO)){}catch(IllegalStateException e){caught=true;}need(caught,"Runtime callback failure hidden");clean();});
    test("unsafe selected names rejected before opening",()->{for(String n:new String[]{"../maps.zip","/maps.zip","C:maps.zip","maps/child.zip","maps\\child.zip","bad\u0001.zip"}){Source input=new Source(n,new byte[0]);rejects(()->groups(input));need(input.opens==0,"Unsafe name opened a source");}});
    test("invalid limits rejected",()->{for(long[] v:new long[][]{{0,1,1,1},{1,0,1,1},{1,1,-1,1},{1,1,1,0}}){boolean caught=false;try{new ArchiveImports.Limits(v[0],v[1],v[2],(int)v[3]);}catch(IllegalArgumentException e){caught=true;}need(caught,"Nonpositive limit accepted");}});
    test("empty and excessive selected file lists rejected",()->{rejects(()->ArchiveImports.groups(Collections.emptyList()));List<Source> list=new ArrayList<>();for(int i=0;i<10001;i++)list.add(new Source(i+".scx",new byte[0]));rejects(()->ArchiveImports.groups(list));});
    test("legacy RAR r99 to s00 transition",()->{List<Source> list=new ArrayList<>();list.add(new Source("data.rar",new byte[0]));for(int i=0;i<100;i++)list.add(new Source(String.format(Locale.ROOT,"data.r%02d",i),new byte[0]));list.add(new Source("data.s00",new byte[0]));Collections.reverse(list);List<ArchiveImports.Group> g=ArchiveImports.groups(list);need(g.size()==1&&g.get(0).sources.size()==102,"Legacy transition split the group");need(g.get(0).volumeNames.get(101).equals("data.s00"),"Legacy numeric order wrong");});
    test("modern unpadded volumes sort numerically",()->{List<Source> list=new ArrayList<>();for(int i=1;i<=12;i++)list.add(new Source("data.part"+i+".rar",new byte[0]));Collections.reverse(list);List<ArchiveImports.Group> g=ArchiveImports.groups(list);need(g.size()==1&&g.get(0).volumeNames.get(9).equals("data.part10.rar"),"Modern volume order is lexical");});
    test("staging cleanup does not follow injected symlink",()->{Path outside=Files.createTempDirectory(work.getParent(),"outside-");Path sentinel=outside.resolve("sentinel");Files.write(sentinel,new byte[]{42});ArchiveImports.Prepared p=prepare(source("stored.zip"),NORMAL,ALL,GO);Path parent=p.files.get(0).file.toPath().getParent();Files.createSymbolicLink(parent.resolve("linked"),outside);p.close();need(Files.readAllBytes(sentinel)[0]==42,"Cleanup followed a symlink outside staging");Files.delete(sentinel);Files.delete(outside);clean();});
    test("first staging removes abandoned directory without touching active work",()->{Path cache=work.resolve("new-cache");Files.createDirectories(cache.resolve("archive-import-abandoned/nested"));Files.write(cache.resolve("archive-import-abandoned/nested/partial"),new byte[]{1});Source first=source("stored.zip"),second=source("deflated.zip");try(ArchiveImports.Prepared p=ArchiveImports.prepare(groups(first).get(0),cache.toFile(),NORMAL,MAPS,GO)){need(!Files.exists(cache.resolve("archive-import-abandoned")),"Abandoned staging retained");try(ArchiveImports.Prepared q=ArchiveImports.prepare(groups(second).get(0),cache.toFile(),NORMAL,MAPS,GO)){need(p.files.get(0).file.isFile(),"Second operation deleted active import");need(q.files.size()==1,"Second operation failed");}}need(cache.toFile().list().length==0,"Nested cache leaked staging");Files.delete(cache);clean();});
    test("Prepared close is idempotent",()->{ArchiveImports.Prepared p=prepare(source("stored.zip"),NORMAL,ALL,GO);p.close();p.close();clean();});
    System.out.println("RESULT {\"passed\":"+(failures==0)+",\"checks\":"+checks+",\"cases\":"+cases.size()+",\"failures\":"+failures+"}");
    if(failures>0)throw new AssertionError(failures+" cases failed");
  }
}
