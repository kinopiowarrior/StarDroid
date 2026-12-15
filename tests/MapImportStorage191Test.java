package org.openbw.androidtest;

import java.io.*;
import java.lang.reflect.*;
import java.nio.file.*;
import java.util.*;

/** Production map worker and archive staging; synthetic payload admission isolates storage. */
public final class MapImportStorage191Test {
  static int checks;
  static void need(boolean condition,String message) {++checks;if(!condition)throw new AssertionError(message);}
  static MapImportState.Snapshot run(List<MapImportTask.Source> sources,File cache,File files) throws Exception {
    long ticket=MapImportState.begin(false,true);need(ticket>0,"ticket");
    GameDataOperation.Lease lease=GameDataOperation.begin("Map storage regression");need(lease!=null,"lease");
    MapImportTask.run(ticket,lease,sources,cache,files,MapFiles92Test.validator);
    MapImportState.Snapshot result=MapImportState.snapshot();
    need(!result.running&&!GameDataOperation.busy(),"worker must terminate and release lease");
    need(MapImportState.dismiss(ticket),"completion must dismiss");return result;
  }
  static MapImportTask.Source bytes(String name,byte[] data) {return MapImport92Test.bytes(name,data);}
  static MapImportTask.Source file(File path) {
    return new MapImportTask.Source(){public String name(){return path.getName();}public InputStream open()throws IOException{return new FileInputStream(path);}};
  }
  static void clean(File cache){need(cache.isDirectory()&&cache.list().length==0,"temporary staging leaked");}
  static void imported(MapImportState.Snapshot result,int count) {
    need(result.accepted==count&&result.rejected==0&&result.sourceFailures==0,"import counts: "+result.message);
    need(result.installed.size()==count,"installed collection");
  }
  static final class SpaceFile extends File {
    final long free; final boolean present;
    SpaceFile(long free,boolean present){super("/synthetic-space");this.free=free;this.present=present;}
    public boolean isDirectory(){return present;}
    public long getUsableSpace(){return free;}
  }
  static void space(long free,boolean present,long requested,String expected)throws Exception {
    Method method=ArchiveImports.class.getDeclaredMethod("requireSpace",File.class,long.class);method.setAccessible(true);
    try {method.invoke(null,new SpaceFile(free,present),requested);need(expected==null,"space should reject "+expected);}
    catch(InvocationTargetException error) {
      need(error.getCause() instanceof IOException,"space exception type");
      need(expected!=null&&error.getCause().getMessage().contains(expected),"space diagnostic: "+error.getCause());
    }
  }
  public static void main(String[] args)throws Exception {
    File root=new File(args[0]),fixtures=new File(args[1]);boolean baseline=args.length>2&&args[2].equals("baseline");
    root.mkdirs();need(root.getUsableSpace()>NativeMaps.STORAGE_RESERVE,"test host lacks required free space");
    File fresh=ImportStaging170.directory(new File(root,"no_backup"));File files=new File(root,"data");
    need(!fresh.exists()&&fresh.getUsableSpace()==0,"reproduce missing staging path on real filesystem");
    MapImportState.Snapshot result=run(Collections.singletonList(bytes("(8) Big Game Hunters.scm",new byte[]{1,2,3,4})),fresh,files);
    if(baseline) {
      need(result.accepted==0&&result.sourceFailures==1,"baseline fresh import must fail");
      need(result.message.contains("(8) Big Game Hunters.scm: Not enough storage to import maps."),"exact reported baseline failure");
      need(!fresh.exists()&&!files.exists(),"baseline rejects before preparing work");
      fresh.mkdirs();result=run(Collections.singletonList(bytes("Retry.scm",new byte[]{1,2,3,4})),fresh,files);
      imported(result,1);clean(fresh);
      System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"freshPathBugReproduced\":true,\"existingPathWorkaroundReproduced\":true}");return;
    }
    imported(result,1);clean(fresh);need(Arrays.equals(Files.readAllBytes(result.first.toPath()),new byte[]{1,2,3,4}),"directSCM bytes changed");
    File original=result.first;
    // No prior content import or settings screen is necessary, even if staging is removed between imports.
    Files.delete(fresh.toPath());result=run(Collections.singletonList(bytes("Direct.scx",new byte[]{1,5,6,7})),fresh,files);
    imported(result,1);clean(fresh);need(original.exists(),"prior map lost");
    File zipRoot=ImportStaging170.directory(new File(root,"zip-no-backup"));
    Map<String,byte[]> pack=new LinkedHashMap<>();pack.put("nested/First.scm",new byte[]{1,8,9});pack.put("nested/Second.scx",new byte[]{1,10,11});
    result=run(Collections.singletonList(bytes("Pack.zip",MapFiles92Test.zip(pack))),zipRoot,files);
    imported(result,2);clean(zipRoot);
    // Real production JNI decoder, including RAR4/RAR5 and Unicode map names.
    for(String name:new String[]{"rar4.rar","rar5.rar","rar5-solid.rar"}) {
      File rarRoot=ImportStaging170.directory(new File(root,name+"-no-backup"));
      result=run(Collections.singletonList(file(new File(fixtures,name))),rarRoot,files);imported(result,3);clean(rarRoot);
    }
    int before=NativeMaps.list(files).size();
    // A path collision is a filesystem error, not a false free-space error.
    File blocked=new File(root,"blocked");Files.write(blocked.toPath(),new byte[]{42});
    result=run(Collections.singletonList(bytes("Blocked.scm",new byte[]{1,12})),blocked,files);
    need(result.sourceFailures==1&&result.accepted==0&&!result.message.contains("Not enough storage"),"blocked staging misreported");
    need(Arrays.equals(Files.readAllBytes(blocked.toPath()),new byte[]{42}),"blocking file changed");
    // Fresh destination and unavailable destination remain separate from staging.
    File unavailable=new File(root,"unavailable-destination");Files.write(unavailable.toPath(),new byte[]{43});
    result=run(Collections.singletonList(bytes("No destination.scm",new byte[]{1,13})),fresh,unavailable);
    need(result.rejected==1&&result.message.contains("Cannot save maps."),"destination error lost");clean(fresh);
    need(Arrays.equals(Files.readAllBytes(unavailable.toPath()),new byte[]{43}),"destination file changed");
    result=run(Collections.singletonList(MapImport92Test.broken("Lost provider.scm",new IOException("Provider unavailable"))),fresh,files);
    need(result.sourceFailures==1&&result.message.contains("Provider unavailable"),"provider error lost");clean(fresh);
    Map<String,byte[]> bad=new LinkedHashMap<>();bad.put("Never installed.scx",new byte[]{1,14});bad.put("notes.txt",new byte[]{8,9,10});
    byte[] broken=MapFiles92Test.zip(bad);int last=-1;
    for(int i=0;i+46<broken.length;i++)if(broken[i]==80&&broken[i+1]==75&&broken[i+2]==1&&broken[i+3]==2)last=i;
    need(last>=0,"ZIP directory");broken[last+16]^=64;
    result=run(Collections.singletonList(bytes("Corrupt.zip",broken)),fresh,files);
    need(result.sourceFailures==1&&result.accepted==0,"corrupt archive partly installed");clean(fresh);
    need(NativeMaps.list(files).size()==before&&Arrays.equals(Files.readAllBytes(original.toPath()),new byte[]{1,2,3,4}),"failures changed existing map collection");
    // Preserve the shared reserve, unknown/zero-space fail-closed behavior, overflow protection and missing-folder distinction.
    long reserve=64L<<20;
    space(0,true,1,"0 MiB");space(-1,true,1,"free storage");space(0,false,1,"no longer available");
    space(reserve-1,true,1,"free storage");space(reserve,true,1,"free storage");
    space(reserve+65536,true,65536,null);space(Long.MAX_VALUE,true,Long.MAX_VALUE,"free storage");space(Long.MAX_VALUE,true,-1,"free storage");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"freshDirectScmScxZipRar\":true,\"actualJniRar\":true,\"storageGuardsPreserved\":true}");
  }
}
