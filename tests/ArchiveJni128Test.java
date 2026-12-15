package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;

/** Actual production Java -> JNI -> native UnRAR boundary, not a decoder double. */
public final class ArchiveJni128Test {
  interface Action{void run()throws Exception;}
  static Path fixtures,work;static int cases,checks,failures;
  static final ArchiveImports.Limits LIMITS=new ArchiveImports.Limits(32L<<20,32L<<20,16L<<20,10000);
  static final ArchiveImports.Progress GO=(m,d,t)->true;
  static final ArchiveImports.Filter ALL=(n,s)->true;
  static final Map<String,String> expected=new LinkedHashMap<>();
  static void need(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static void test(String name,Action action){cases++;try{action.run();System.out.println("PASS "+name);}catch(Exception|AssertionError e){failures++;System.out.println("FAIL "+name+": "+e);e.printStackTrace(System.out);}}
  static final class Source implements ArchiveImports.Source{final String name;final File file;int opens,closes;Source(String name,File file){this.name=name;this.file=file;}public String name(){return name;}public InputStream open()throws IOException{opens++;return new FilterInputStream(new FileInputStream(file)){public void close()throws IOException{closes++;super.close();}};}}
  static String hash(File file)throws Exception{MessageDigest digest=MessageDigest.getInstance("SHA-256");try(InputStream in=new FileInputStream(file)){byte[] b=new byte[4096];for(int n;(n=in.read(b))>=0;)if(n>0)digest.update(b,0,n);}StringBuilder out=new StringBuilder();for(byte b:digest.digest())out.append(String.format(Locale.ROOT,"%02x",b&255));return out.toString();}
  static void clean(){need(work.toFile().list().length==0,"Temporary files leaked: "+Arrays.toString(work.toFile().list()));}
  static ArchiveImports.Prepared prepare(List<Source> sources,ArchiveImports.Filter filter,ArchiveImports.Progress progress)throws IOException{List<ArchiveImports.Group> groups=ArchiveImports.groups(sources);need(groups.size()==1,"One archive became several groups");return ArchiveImports.prepare(groups.get(0),work.toFile(),LIMITS,filter,progress);}
  static List<Source> source(String name){return Arrays.asList(new Source(name,fixtures.resolve(name).toFile()));}
  static void rejects(Action action,String contains)throws Exception{boolean caught=false;try{action.run();}catch(IOException e){caught=true;if(contains!=null)need(e.getMessage().contains(contains),"Expected original callback message, received: "+e);}need(caught,"Invalid import succeeded");clean();}
  public static void main(String[] args)throws Exception{
    fixtures=Paths.get(args[0]);work=Paths.get(args[1]);Files.createDirectories(work);
    for(String row:Files.readAllLines(Paths.get(args[2]),StandardCharsets.UTF_8)){String[] f=row.split("\\t");expected.put(f[0],f[1]);}
    for(String row:Files.readAllLines(Paths.get(args[3]),StandardCharsets.UTF_8)){String[] f=row.split("\\t");test("actual "+f[0]+" extraction SHA and cleanup",()->{List<Source> sources=new ArrayList<>();for(int i=1;i<f.length;i++)sources.add(new Source(f[i],fixtures.resolve(f[i]).toFile()));Collections.reverse(sources);try(ArchiveImports.Prepared p=prepare(sources,ALL,GO)){need(p.archive&&p.files.size()==expected.size(),"RAR output file count differs");for(ArchiveImports.Entry e:p.files)need(hash(e.file).equals(expected.get(e.name)),"RAR output digest/path differs: "+e.name);}for(Source s:sources)need(s.opens==1&&s.closes==1,"Source opened twice or leaked");clean();});}
    test("RAR5 solid filtered entries still preserve dictionary",()->{try(ArchiveImports.Prepared p=prepare(source("rar5-solid.rar"),(n,s)->n.endsWith(".scx"),GO)){need(p.files.size()==2,"Unexpected selected map count");for(ArchiveImports.Entry e:p.files)need(hash(e.file).equals(expected.get(e.name)),"Filtered solid decode changed bytes");}clean();});
    test("JNI accept IOException preserves Java exception and cleans partial stage",()->{final int[] count={0};rejects(()->{try(ArchiveImports.Prepared p=prepare(source("rar5.rar"),(n,s)->{if(++count[0]>1)throw new IOException("accept-marker-128");return true;},GO)){}},"accept-marker-128");need(count[0]==2,"Accept callback exception was ignored");});
    test("JNI progress IOException preserves Java exception and cleans stage",()->rejects(()->{try(ArchiveImports.Prepared p=prepare(source("rar5.rar"),ALL,(m,d,t)->{if(m.startsWith("Reading")&&d>0)throw new IOException("progress-marker-128");return true;})){}},"progress-marker-128"));
    test("JNI progress cancellation cleans partial output",()->rejects(()->{try(ArchiveImports.Prepared p=prepare(source("rar5-solid.rar"),ALL,(m,d,t)->!(m.startsWith("Reading")&&d>0))){}},"cancel"));
    test("JNI runtime callback failure cleans partial output",()->{boolean caught=false;try(ArchiveImports.Prepared p=prepare(source("rar5.rar"),(n,s)->{throw new IllegalStateException("runtime-marker-128");},GO)){}catch(IllegalStateException e){caught=e.getMessage().equals("runtime-marker-128");}need(caught,"Runtime Java exception not preserved across JNI");clean();});
    test("missing final RAR volume fails without installing prefix",()->{List<Source> sources=new ArrayList<>();for(int i=1;i<=4;i++)sources.add(new Source("rar5-volume.part"+i+".rar",fixtures.resolve("rar5-volume.part"+i+".rar").toFile()));rejects(()->{try(ArchiveImports.Prepared p=prepare(sources,ALL,GO)){}},null);for(Source s:sources)need(s.opens==s.closes,"Missing-volume stream leaked");});
    test("real split RAR downloaded suffix normalization",()->{List<Source> sources=new ArrayList<>();for(int i=5;i>=1;i--)sources.add(new Source("renamed.part"+i+" ("+i+").rar",fixtures.resolve("rar5-volume.part"+i+".rar").toFile()));try(ArchiveImports.Prepared p=prepare(sources,ALL,GO)){need(p.files.size()==expected.size(),"Renamed split volumes failed");}clean();});
    for(String name:new String[]{"case-collision.rar","unicode-case-collision.rar","folder-case-collision.rar","symlink-rar5.rar","symlink-rar4.rar","hardlink-rar5.rar","encrypted-data.rar","encrypted-headers.rar"})test("real unsafe or unsupported "+name+" clears stage",()->rejects(()->{try(ArchiveImports.Prepared p=prepare(source(name),ALL,GO)){}},null));
    test("actual stored RAR CRC failure clears selected output",()->rejects(()->{try(ArchiveImports.Prepared p=prepare(Arrays.asList(new Source("corrupt.rar",work.getParent().resolve("corrupt.rar").toFile())),ALL,GO)){}},null));
    test("ignored RAR payload CRC failure still rejects archive",()->rejects(()->{try(ArchiveImports.Prepared p=prepare(Arrays.asList(new Source("corrupt.rar",work.getParent().resolve("corrupt.rar").toFile())),(n,s)->false,GO)){}},null));
    test("JNI rejection does not poison later valid import",()->{try(ArchiveImports.Prepared p=prepare(source("rar4-solid.rar"),ALL,GO)){need(p.files.size()==expected.size(),"Later import failed after rejection");}clean();});
    System.out.println("RESULT {\"passed\":"+(failures==0)+",\"checks\":"+checks+",\"cases\":"+cases+",\"failures\":"+failures+"}");if(failures>0)throw new AssertionError(failures+" cases failed");
  }
}
