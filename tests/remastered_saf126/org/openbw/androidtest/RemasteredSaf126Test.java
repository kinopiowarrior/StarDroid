package org.openbw.androidtest;
import android.content.ContentResolver;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

public final class RemasteredSaf126Test {
  static int checks=0,scenarios=0;
  static void check(boolean value,String message) { ++checks;if(!value)throw new AssertionError(message); }
  static final class Node {
    String id,name;boolean directory;Long size;byte[] bytes;List<Node> children=new ArrayList<>();
    Node(String i,String n,boolean d,Long s,byte[]b){id=i;name=n;directory=d;size=s;bytes=b;}
  }
  static final class Provider extends ContentResolver {
    Map<String,Node> nodes=new HashMap<>();Set<String> opened=new HashSet<>();boolean denied;
    Node root, data;int next;
    Provider(){root=dir(null,"root","StarCraft");data=dir(root,"data","DaTa");file(root,"info",".BUILD.INFO","build metadata",14L);file(root,"unrelated","StarCraft.exe","do not copy",11L);}
    Node dir(Node parent,String id,String name){Node n=new Node(id,name,true,null,null);nodes.put(id,n);if(parent!=null)parent.children.add(n);return n;}
    Node file(Node parent,String id,String name,String data,Long size){return file(parent,id,name,data.getBytes(StandardCharsets.UTF_8),size);}
    Node file(Node parent,String id,String name,byte[] data,Long size){Node n=new Node(id,name,false,size,data);nodes.put(id,n);parent.children.add(n);return n;}
    public Cursor query(Uri uri,String[]projection,String selection,String[]args,String order){
      if(denied)throw new SecurityException("revoked");
      List<Node> rows=nodes.get(uri.id).children;
      return new Cursor(){int index=-1;public boolean moveToNext(){return ++index<rows.size();}Node n(){return rows.get(index);}public String getString(int c){return c==0?n().id:c==1?n().name:n().directory?DocumentsContract.Document.MIME_TYPE_DIR:"binary";}public boolean isNull(int c){return n().size==null;}public long getLong(int c){return n().size;}public void close(){}};
    }
    public InputStream openInputStream(Uri uri){if(denied)throw new SecurityException("revoked");opened.add(uri.id);return new ByteArrayInputStream(nodes.get(uri.id).bytes);}
    void copy(Path to,RemasteredPack.Progress progress)throws IOException {Files.createDirectories(to);RemasteredDocuments.source(this,new Uri("root",false)).copyTo(to.toFile(),progress);}
  }
  interface Task {void run()throws Exception;}
  static void rejects(String name,Task task,String expected)throws Exception {++scenarios;try{task.run();throw new AssertionError("Accepted "+name);}catch(IOException error){check(error.getMessage().contains(expected),name+": "+error);}}
  static RemasteredPack.Progress yes=(m,d,t)->true;
  static Path path(Path root,String name){return root.resolve(name);}
  public static void main(String[]args)throws Exception {
    Path work=Path.of(args[0]);Files.createDirectories(work);
    {
      ++scenarios;Provider p=new Provider();Node c=p.dir(p.data,"config","ConFig");p.file(c,"payload","AABB","test payload",12L);Node d=p.dir(p.data,"segments","data");p.file(d,"zero",".residency",new byte[0],0L);
      Path out=path(work,"normal");p.copy(out,yes);
      check(Files.readString(out.resolve("Data/config/aabb")).equals("test payload"),"case normalized and full bytes");
      check(Files.readString(out.resolve(".build.info")).equals("build metadata"),"metadata normalized");
      check(Files.size(out.resolve("Data/data/.residency"))==0,"empty provider file accepted");
      check(!p.opened.contains("unrelated"),"unrelated installation files not read");
    }
    {
      ++scenarios;Provider p=new Provider();p.file(p.data,"unknown","data.000",new byte[524288],null);p.file(p.data,"providerzero","data.001",new byte[17],0L);
      List<Long> copyTotals=new ArrayList<>();Path out=path(work,"unknown");p.copy(out,(m,d,t)->{if(m.startsWith("Copying"))copyTotals.add(t);return true;});
      check(Files.size(out.resolve("Data/data.000"))==524288,"null size copies complete payload");check(Files.size(out.resolve("Data/data.001"))==17,"zero size may mean unknown");
      check(copyTotals.stream().allMatch(v->v==0),"unknown-size provider uses indeterminate progress");
    }
    Provider absent=new Provider();absent.root.children.remove(absent.nodes.get("info"));rejects("missing metadata",()->absent.copy(path(work,"missing"),yes),"containing Data and .build.info");
    Provider noData=new Provider();noData.root.children.remove(noData.data);rejects("missing Data",()->noData.copy(path(work,"missingdata"),yes),"containing Data and .build.info");
    Provider duplicateInfo=new Provider();duplicateInfo.file(duplicateInfo.root,"info2",".build.info","x",1L);rejects("duplicate metadata",()->duplicateInfo.copy(path(work,"dupeinfo"),yes),"Duplicate .build.info");
    Provider duplicateData=new Provider();duplicateData.dir(duplicateData.root,"data2","DATA");rejects("duplicate Data",()->duplicateData.copy(path(work,"dupedata"),yes),"Duplicate Data");
    for(String name:new String[]{"../outside","/outside","bad\\name","..","."}){
      Provider p=new Provider();p.file(p.data,"bad",name,"x",1L);rejects("invalid name "+name,()->p.copy(path(work,"bad"+scenarios),yes),"Invalid");
    }
    Provider dupe=new Provider();dupe.file(dupe.data,"a","Foo","a",1L);dupe.file(dupe.data,"b","fOO","b",1L);rejects("case collision",()->dupe.copy(path(work,"dupename"),yes),"Duplicate");
    Provider cycle=new Provider();cycle.data.children.add(new Node("data","loop",true,null,null));rejects("provider folder cycle",()->cycle.copy(path(work,"cycle"),yes),"folder structure");
    Provider deep=new Provider();Node n=deep.data;for(int i=0;i<18;++i)n=deep.dir(n,"deep"+i,"deep");rejects("excessive depth",()->deep.copy(path(work,"deep"),yes),"folder structure");
    Provider huge=new Provider();huge.file(huge.data,"huge","data.000","x",RemasteredPack.MAX_FILE+1);rejects("oversized file",()->huge.copy(path(work,"huge"),yes),"size limit");check(huge.opened.isEmpty(),"reject oversize before opening source");
    Provider aggregate=new Provider();for(int i=0;i<9;++i)aggregate.file(aggregate.data,"sum"+i,"data."+i,"x",RemasteredPack.MAX_FILE);rejects("oversized total",()->aggregate.copy(path(work,"aggregate"),yes),"size limit");
    Provider oversizedInfo=new Provider();oversizedInfo.nodes.get("info").bytes=new byte[1048577];oversizedInfo.nodes.get("info").size=null;rejects("unknown-size metadata bounded",()->oversizedInfo.copy(path(work,"unknowninfo"),yes),"size limit");
    Provider knownInfo=new Provider();knownInfo.nodes.get("info").size=1048577L;rejects("known-size metadata bounded",()->knownInfo.copy(path(work,"knowninfo"),yes),"Invalid .build.info");
    Provider truncated=new Provider();truncated.file(truncated.data,"short","data.000","x",2L);rejects("declared size mismatch",()->truncated.copy(path(work,"short"),yes),"incomplete");
    Provider cancel=new Provider();cancel.file(cancel.data,"payload","data.000",new byte[1048576],1048576L);rejects("cancel while copying",()->cancel.copy(path(work,"cancel"),(m,d,t)->d<300000),"cancelled");
    Provider cancelScan=new Provider();rejects("cancel while listing",()->cancelScan.copy(path(work,"cancelscan"),(m,d,t)->false),"cancelled");check(cancelScan.opened.isEmpty(),"listing cancellation opens no files");
    Provider revoked=new Provider();revoked.denied=true;rejects("revoked tree grant",()->revoked.copy(path(work,"revoked"),yes),"access was lost");
    System.out.println("{\"passed\":true,\"scenarios\":"+scenarios+",\"assertions\":"+checks+"}");
  }
}
