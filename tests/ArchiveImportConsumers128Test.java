package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;

/** Production archive consumers; fixture payload validators intentionally isolate admission routing. */
public final class ArchiveImportConsumers128Test {
  static int checks;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static MapImportTask.Source source(String name,byte[] bytes) {
    return new MapImportTask.Source(){public String name(){return name;}public InputStream open(){return new ByteArrayInputStream(bytes);}};
  }
  static MapImportTask.Source file(File path) {
    return new MapImportTask.Source(){public String name(){return path.getName();}public InputStream open()throws IOException{return new FileInputStream(path);}};
  }
  static byte[] zip(Map<String,byte[]> entries)throws IOException {
    ByteArrayOutputStream bytes=new ByteArrayOutputStream();
    try(ZipOutputStream zip=new ZipOutputStream(bytes)) {
      for(Map.Entry<String,byte[]> entry:entries.entrySet()){zip.putNextEntry(new ZipEntry(entry.getKey()));zip.write(entry.getValue());zip.closeEntry();}
    }
    return bytes.toByteArray();
  }
  static byte[] corruptLastCrc(byte[] archive) {
    byte[] broken=archive.clone();int last=-1;
    for(int i=0;i+46<broken.length;i++)if(broken[i]==80&&broken[i+1]==75&&broken[i+2]==1&&broken[i+3]==2)last=i;
    if(last<0)throw new AssertionError("ZIP directory missing");broken[last+16]^=64;return broken;
  }
  static byte[] replay(int id) {byte[] bytes=new byte[32];bytes[0]=1;for(int i=1;i<bytes.length;i++)bytes[i]=(byte)(id+i*7);return bytes;}
  static NativeReplays.Validator replayValidator=bytes->{if(bytes[0]!=1)throw new IOException("Invalid replay fixture");};
  static NativeMaps.Validator mapValidator=map->{byte[] bytes=Files.readAllBytes(map.toPath());if(bytes.length<2||bytes[0]!=1)throw new IOException("Invalid map fixture");};
  static MapImportState.Snapshot maps(List<MapImportTask.Source> sources,File cache,File files)throws Exception {
    long ticket=MapImportState.begin(false,true);check(ticket>0,"Map ticket unavailable");
    GameDataOperation.Lease lease=GameDataOperation.begin("Test maps");check(lease!=null,"Map lease unavailable");
    MapImportTask.run(ticket,lease,sources,cache,files,mapValidator);
    MapImportState.Snapshot result=MapImportState.snapshot();check(!result.running&&!GameDataOperation.busy(),"Map worker did not terminate");
    check(MapImportState.dismiss(ticket),"Map result did not dismiss");return result;
  }
  static void empty(File cache){check(cache.list()!=null&&cache.list().length==0,"Archive staging leaked: "+Arrays.toString(cache.list()));}
  static void basic(File root)throws Exception {
    File cache=new File(root,"cache"),files=new File(root,"files");cache.mkdirs();files.mkdirs();
    Map<String,byte[]> pack=new LinkedHashMap<>();
    for(int i=0;i<2048;i++)pack.put("maps/Group "+(i/64)+"/Map "+i+".scx",new byte[]{1,(byte)i,(byte)(i>>>8),7});
    pack.put("readme.txt",new byte[1024]);
    MapImportState.Snapshot result=maps(Collections.singletonList(source("2048 maps.zip",zip(pack))),cache,files);
    check(result.accepted==2048&&result.rejected==0&&result.sourceFailures==0,"2048-map pack lost maps");
    check(result.collection.size()==2049,"Large map collection is incomplete");empty(cache);
    boolean sourcePath=false;for(File map:result.collection)if(map!=null&&NativeMaps.sourceNames112(map).contains("maps/Group 0/Map 0.scx"))sourcePath=true;
    check(sourcePath,"Archive map source path was lost");
    result=maps(Arrays.asList(source("Same.scx",new byte[]{1,4,8,12}),source("Same.scx",new byte[]{1,5,9,13})),cache,files);
    check(result.accepted==2&&result.collection.size()==2051,"Duplicate display names collapsed distinct maps");empty(cache);
    result=maps(Collections.singletonList(source("Renamed.scm",new byte[]{1,4,8,12})),cache,files);
    check(result.accepted==1&&result.collection.size()==2051,"Map hash dedup changed");empty(cache);
    Map<String,byte[]> partial=new LinkedHashMap<>();partial.put("Good.scx",new byte[]{1,22,33});partial.put("Bad.scx",new byte[]{0,22,33});
    result=maps(Collections.singletonList(source("Partial.zip",zip(partial))),cache,files);
    check(result.accepted==1&&result.rejected==1&&result.sourceFailures==0,"Existing per-map partial admission changed");empty(cache);

    partial.clear();partial.put("Not committed.scx",new byte[]{1,66,77});partial.put("ignored.txt",new byte[]{7,8,9});
    int priorMaps=NativeMaps.list(files).size();
    result=maps(Collections.singletonList(source("CRC failure.zip",corruptLastCrc(zip(partial)))),cache,files);
    check(result.accepted==0&&result.sourceFailures==1&&NativeMaps.list(files).size()==priorMaps,"Late archive CRC failure installed maps");empty(cache);

    NativeReplays store=new NativeReplays(files);Map<String,byte[]> replays=new LinkedHashMap<>();
    replays.put("nested/First.rep",replay(1));replays.put("other/Second.REP",replay(2));replays.put("notes.txt",new byte[4096]);
    List<String> progress=new ArrayList<>();
    NativeReplayImport.Result imported=NativeReplayImport.run(Collections.singletonList(source("Replays.zip",zip(replays))),cache,files,replayValidator,(message,done,total)->{progress.add(message);return true;});
    check(imported.accepted==2&&imported.rejected==0&&imported.sourceFailures==0,"ZIP replay admission failed");
    check(store.list().size()==2&&imported.first!=null,"Imported replay missing");check(progress.contains("Checking replays")&&progress.contains("Importing replays"),"Replay progress stages missing");empty(cache);
    imported=NativeReplayImport.run(Arrays.asList(source("Same.rep",replay(3)),source("Same.rep",replay(4))),cache,files,replayValidator,null);
    check(imported.accepted==2&&store.list().size()==4,"Same-name direct replay lost");empty(cache);
    imported=NativeReplayImport.run(Collections.singletonList(source("Renamed.rep",replay(1))),cache,files,replayValidator,null);
    check(imported.accepted==1&&store.list().size()==4,"Replay hash dedup changed");empty(cache);
    byte[] bad=replay(9);bad[0]=0;replays.clear();replays.put("new.rep",replay(5));replays.put("broken.rep",bad);
    imported=NativeReplayImport.run(Collections.singletonList(source("Invalid member.zip",zip(replays))),cache,files,replayValidator,null);
    check(imported.accepted==0&&imported.rejected==2&&store.list().size()==4,"Invalid replay archive partially committed");check(imported.failure.contains("broken.rep"),"Invalid replay name not reported");empty(cache);
    replays.clear();replays.put("existing.rep",replay(1));replays.put("new.rep",replay(6));replays.put("never.rep",replay(7));
    Map<File,byte[]> beforeCancel=new LinkedHashMap<>();for(File saved:store.list())beforeCancel.put(saved,store.read(saved));
    imported=NativeReplayImport.run(Collections.singletonList(source("Cancel.zip",zip(replays))),cache,files,replayValidator,(message,done,total)->!message.equals("Importing replays")||done<2);
    check(imported.accepted==0&&store.list().size()==4,"Cancelled replay commit did not roll back new files");
    for(Map.Entry<File,byte[]> saved:beforeCancel.entrySet())check(Arrays.equals(store.read(saved.getKey()),saved.getValue()),"Rollback changed preexisting replay");empty(cache);
    replays.clear();replays.put("No commit.rep",replay(8));replays.put("ignored.txt",new byte[]{7,8,9});
    imported=NativeReplayImport.run(Collections.singletonList(source("Late CRC.zip",corruptLastCrc(zip(replays)))),cache,files,replayValidator,null);
    check(imported.accepted==0&&imported.sourceFailures==1&&store.list().size()==4,"Ignored member CRC failure partially installed replay archive");empty(cache);
    imported=NativeReplayImport.run(Collections.singletonList(source("Empty.zip",zip(Collections.singletonMap("readme.txt",new byte[]{1})))),cache,files,replayValidator,null);
    check(imported.accepted==0&&imported.sourceFailures==1,"Empty replay archive reported success");empty(cache);
  }
  public static void main(String[] args)throws Exception {
    File root=new File(args[0]);root.mkdirs();
    if(args.length>1&&!args[1].equals("-"))System.load(new File(args[1]).getAbsolutePath());
    if(args.length>2) {
      int expectedMaps=Integer.parseInt(args[2]),expectedReplays=Integer.parseInt(args[3]);
      File cache=new File(root,"cache"),files=new File(root,"files");cache.mkdirs();files.mkdirs();
      List<MapImportTask.Source> sources=new ArrayList<>();for(int i=4;i<args.length;i++)sources.add(file(new File(args[i])));
      MapImportState.Snapshot maps=maps(sources,cache,files);check(maps.accepted==expectedMaps,"RAR map count: "+maps.message);empty(cache);
      NativeReplayImport.Result replay=NativeReplayImport.run(sources,cache,files,replayValidator,null);check(replay.accepted==expectedReplays,"RAR replay count: "+replay.message());empty(cache);
    } else basic(root);
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+"}");
  }
}
