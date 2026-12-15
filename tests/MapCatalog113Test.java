package org.openbw.androidtest;
import java.io.*;import java.nio.*;import java.nio.file.*;import java.security.*;import java.util.*;

/** Production catalog/import/deletion logic; synthetic CHKs are fixtures, not MPQ admission tests. */
public final class MapCatalog113Test {
  static int checks;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  interface Action {void run()throws Exception;}
  static void reject(Action action,String message)throws Exception {try{action.run();throw new AssertionError(message);}catch(IOException expected){checks++;}}
  static void section(ByteArrayOutputStream out,String name,byte[] value)throws Exception {out.write(name.getBytes("US-ASCII"));out.write(ByteBuffer.allocate(4).order(ByteOrder.LITTLE_ENDIAN).putInt(value.length).array());out.write(value);}
  static byte[] scenario(int n,int players,boolean custom,boolean eud)throws Exception {
    ByteArrayOutputStream out=new ByteArrayOutputStream();
    section(out,"DIM ",new byte[]{(byte)(64+n%64),0,64,0});section(out,"VER ",new byte[]{(byte)205,0});
    byte[] owners=new byte[12],units=new byte[36*players];Arrays.fill(owners,0,players,(byte)6);section(out,"OWNR",owners);
    for(int i=0;i<players;i++){int p=i*36;units[p+4]=64;units[p+6]=64;units[p+8]=(byte)214;units[p+16]=(byte)i;}
    section(out,"UNIT",units);
    if(custom||eud){byte[] trigger=new byte[2400];trigger[2372]=1;if(eud){trigger[4]=100;trigger[15]=15;}else trigger[320+26]=9;section(out,"TRIG",trigger);}
    section(out,"TST ",ByteBuffer.allocate(4).putInt(n).array());return out.toByteArray();
  }
  static File install(File files,File cache,String name,byte[] bytes,boolean catalog)throws Exception {
    List<NativeMaps.Staged> staged=NativeMaps.stage(new ByteArrayInputStream(bytes),name,cache);
    if(!catalog)return NativeMaps.install(staged.get(0),files,true);
    NativeMaps.Imported result=NativeMaps.importMaps(staged,files,NativeMapCatalog113.validator(map->Files.readAllBytes(map.toPath())),(d,t)->{});
    check(result.accepted==1&&result.rejected==0,"Import catalog admission failed");return result.first;
  }
  static File sidecar(File file,String suffix){return new File(file.getParentFile(),file.getName().replace(".scx",suffix));}
  public static void main(String[] args)throws Exception {
    File root=Files.createTempDirectory("maps113-").toFile(),files=new File(root,"files"),cache=new File(root,"cache");files.mkdirs();cache.mkdirs();
    try {
      byte[] one=scenario(1,4,false,false),two=scenario(2,2,true,false),three=scenario(3,8,true,true);
      File melee=install(files,cache,"Alpha.scx",one,true),ums=install(files,cache,"Bravo.scx",two,true),eud=install(files,cache,"Charlie.scx",three,true);
      check(NativeMapCatalog113.read(melee).melee&&!NativeMapCatalog113.read(melee).ums,"Melee classification");
      check(NativeMapCatalog113.read(ums).ums&&!NativeMapCatalog113.read(ums).eud,"UMS classification");
      check(NativeMapCatalog113.read(eud).eud,"EUD pre-load classification");
      List<NativeMapCatalog113.Entry> entries=NativeMapCatalog113.entries(files);
      check(NativeMapCatalog113.filter(entries,0,0).size()==4,"All includes app resource plus three imports");
      check(NativeMapCatalog113.filter(entries,1,0).equals(Arrays.asList(ums,eud)),"UMS excludes ordinary melee");
      check(NativeMapCatalog113.filter(entries,2,0).equals(Arrays.asList(eud)),"EUD filter");
      check(NativeMapCatalog113.filter(entries,3,0).equals(Arrays.asList(null,melee)),"Melee filter");
      check(NativeMapCatalog113.filter(entries,4,0).isEmpty(),"Complete classified maps are not unknown");
      check(NativeMapCatalog113.filter(entries,1,3).get(0).equals(eud)||NativeMapCatalog113.read(ums).bytes==NativeMapCatalog113.read(eud).bytes,"Size sorting");
      check(NativeMapCatalog113.filter(entries,1,5).get(0).equals(eud),"Player count sorting");
      check(NativeMapCatalog113.filter(entries,1,6).get(0).equals(eud),"Dimension sorting");
      long added=NativeMapCatalog113.read(ums).added;
      File duplicate=install(files,cache,"Renamed.scx",two,true);
      check(duplicate.equals(ums)&&NativeMaps.list(files).size()==4,"Duplicate import added a second copy");
      check(NativeMapCatalog113.read(ums).added==added,"Reimport changed date added");
      check(NativeMaps.sourceNames112(ums).contains("Bravo.scx")&&NativeMaps.sourceNames112(ums).contains("Renamed.scx"),"Catalog discarded authored scenario aliases");
      check(NativeMapCatalog113.read(ums).name.equals("Renamed"),"Renamed duplicate kept stale catalog label");
      java.lang.reflect.Field memory=NativeMapCatalog113.class.getDeclaredField("cache");memory.setAccessible(true);((Map<?,?>)memory.get(null)).clear();
      check(NativeMapCatalog113.pending(NativeMapCatalog113.entries(files))==0&&NativeMapCatalog113.read(ums).added==added,"Process restart lost cached classification/date added");
      File legacy=install(files,cache,"Legacy.scm",scenario(4,2,true,false),false);sidecar(legacy,".names112").delete();
      check(!NativeMapCatalog113.read(legacy).attempted,"Legacy file did not need indexing");
      final int[] reads={0},progress={0};NativeMapCatalog113.index(NativeMapCatalog113.entries(files),map->{reads[0]++;return Files.readAllBytes(map.toPath());},(d,t)->progress[0]=d);
      check(reads[0]==1&&progress[0]==1&&NativeMapCatalog113.read(legacy).classified,"Legacy lazy indexing");
      check(NativeMaps.sourceNames112(legacy).contains("Legacy.scm"),"Legacy .name alias was damaged");
      NativeMapCatalog113.index(NativeMapCatalog113.entries(files),map->{throw new AssertionError("Cache reopened map bytes");},(d,t)->{});
      // A separate, changed file invalidates its catalog and is rescanned just once.
      Files.write(legacy.toPath(),new byte[]{1,2,3});
      check(!NativeMapCatalog113.read(legacy).classified,"Changed map trusted stale metadata");
      NativeMapCatalog113.index(NativeMapCatalog113.entries(files),map->Files.readAllBytes(map.toPath()),(d,t)->{});
      check(!NativeMapCatalog113.read(legacy).classified&&NativeMapCatalog113.read(legacy).attempted,"Broken map did not become unclassified");
      check(NativeMapCatalog113.filter(NativeMapCatalog113.entries(files),4,0).contains(legacy),"Broken map is invisible");
      reject(()->NativeMapCatalog113.selected(files,ums,Arrays.asList(eud)),"Hidden map deletion was accepted");
      reject(()->NativeMapCatalog113.selected(files,null,Arrays.asList((File)null)),"Built-in Weave deletion was accepted");
      File outside=new File(root,"Original.scx");Files.write(outside.toPath(),one);
      reject(()->NativeMaps.delete113(files,outside,outside.length(),outside.lastModified()),"Original provider/source file was deleted");
      File symlink=new File(new File(files,"melee-maps"),String.join("",Collections.nCopies(64,"a"))+".scx");
      Files.createSymbolicLink(symlink.toPath(),outside.toPath());
      check(!NativeMaps.owns113(files,symlink),"Symlink treated as app-owned copy");
      reject(()->NativeMaps.delete113(files,symlink,outside.length(),outside.lastModified()),"Symlink target deletion allowed");Files.delete(symlink.toPath());
      NativeMapCatalog113.DeleteRequest selected=NativeMapCatalog113.selected(files,ums,NativeMaps.list(files));
      reject(()->NativeMapCatalog113.delete(files,selected),"Deletion executed before confirmation");
      check(selected.finalStep()&&selected.confirm(),"Single delete requires exactly one confirmation");
      NativeMapCatalog113.Deleted deleted=NativeMapCatalog113.delete(files,selected);
      check(deleted.count==1&&deleted.failed==0&&!ums.exists(),"Selected map remains installed");
      check(!sidecar(ums,".name").exists()&&!sidecar(ums,".names112").exists()&&!sidecar(ums,".catalog113").exists(),"Deleted metadata/aliases remain");
      check(sidecar(ums,".deleted113").isFile(),"Deletion did not suppress bundled reinstallation");
      String digest=ums.getName().substring(0,64);
      check(NativeMaps.installBundled(new ByteArrayInputStream(two),"Bravo.scx",digest,two.length,files,cache)==null&&!ums.exists(),"Deleted bundled map reappeared");
      install(files,cache,"Restored.scx",two,true);check(ums.isFile()&&!sidecar(ums,".deleted113").exists(),"Explicit reimport did not restore deleted map");
      reject(()->NativeMapCatalog113.delete(files,selected),"Old confirmation deleted a reimported map");
      NativeMapCatalog113.DeleteRequest all=NativeMapCatalog113.all(files);
      check(all.count()==4&&!all.finalStep()&&!all.confirm(),"All-delete skipped extra confirmation");
      reject(()->NativeMapCatalog113.delete(files,all),"First all-delete confirmation already deletes");
      check(melee.exists()&&ums.exists()&&eud.exists()&&legacy.exists(),"First all-delete removed a map");
      check(all.finalStep()&&all.confirm()&&!all.confirm(),"All-delete final confirmation is not one-shot");
      check(NativeMapCatalog113.delete(files,all).count==4&&NativeMaps.list(files).equals(Arrays.asList((File)null)),"All-delete left app map copies");
      check(outside.isFile()&&Arrays.equals(Files.readAllBytes(outside.toPath()),one),"Original file changed during delete-all");
      File stale=install(files,cache,"Changed.scx",one,true);NativeMapCatalog113.DeleteRequest request=NativeMapCatalog113.selected(files,stale,NativeMaps.list(files));request.confirm();Files.write(stale.toPath(),two);
      check(NativeMapCatalog113.delete(files,request).failed==1&&stale.exists(),"Stale confirmation removed changed content");
      File uncertain=new File(root,"uncertain");uncertain.mkdirs();
      byte[] protectedBytes=Arrays.copyOf(two,two.length+1);protectedBytes[protectedBytes.length-1]=1;
      File protectedMap=install(uncertain,cache,"Protected.scx",protectedBytes,true);
      check(NativeMapCatalog113.read(protectedMap).classified&&!NativeMapCatalog113.read(protectedMap).certain,"Protected trailing data was treated as certain");
      check(NativeMapCatalog113.filter(NativeMapCatalog113.entries(uncertain),4,0).equals(Arrays.asList(protectedMap)),"Uncertain protected map is not discoverable");
      File dates=new File(root,"dates");dates.mkdirs();
      File older=install(dates,cache,"Older.scx",two,false),newer=install(dates,cache,"Newer.scx",three,false);
      check(older.setLastModified(1600000000000L)&&newer.setLastModified(1700000000000L),"Date fixture setup");
      NativeMapCatalog113.index(NativeMapCatalog113.entries(dates),map->Files.readAllBytes(map.toPath()),(d,t)->{});
      check(NativeMapCatalog113.filter(NativeMapCatalog113.entries(dates),1,1).equals(Arrays.asList(newer,older)),"Newest date order");
      check(NativeMapCatalog113.filter(NativeMapCatalog113.entries(dates),1,2).equals(Arrays.asList(older,newer)),"Oldest date order");
      check(NativeMapCatalog113.filter(NativeMapCatalog113.entries(dates),1,4).get(0).equals(older),"Smallest file order");
      // A realistic large collection proves filtering/sorting never reparses map bytes.
      File bulk=new File(root,"bulk");bulk.mkdirs();long start=System.nanoTime();
      for(int i=0;i<2105;i++)install(bulk,cache,"Map "+String.format(Locale.ROOT,"%04d",i)+".scx",scenario(i+100,1+i%8,i%3!=0,i%3==2),true);
      List<NativeMapCatalog113.Entry> many=NativeMapCatalog113.entries(bulk);
      check(many.size()==2106&&NativeMapCatalog113.pending(many)==0,"Large collection missing metadata");
      check(NativeMapCatalog113.filter(many,1,0).size()==1403&&NativeMapCatalog113.filter(many,2,0).size()==701&&NativeMapCatalog113.filter(many,3,0).size()==703,"Large collection filter counts");
      long sortStart=System.nanoTime();for(int filter=0;filter<5;filter++)for(int sort=0;sort<7;sort++){List<File> view=NativeMapCatalog113.filter(many,filter,sort);check(view.size()<=2106,"Filter added entries");}
      long sortMs=(System.nanoTime()-sortStart)/1000000;
      NativeMapCatalog113.index(many,map->{throw new AssertionError("Filtering >2000 maps reopened archives");},(d,t)->{});
      if(args.length>0){NativeMapInfo actual=NativeMapInfo.parse(Files.readAllBytes(Paths.get(args[0])));check(actual.usesEud&&actual.umsRecommended(),"Caller EUD map classification differs");}
      System.out.println("CATALOG_RESULT {\"passed\":true,\"checks\":"+checks+",\"bulkMaps\":2105,\"filterSortPasses\":35,\"filterSortMilliseconds\":"+sortMs+",\"bulkMilliseconds\":"+(System.nanoTime()-start)/1000000+"}");
    }finally{try(java.util.stream.Stream<Path> paths=Files.walk(root.toPath())){paths.sorted(Comparator.reverseOrder()).forEach(p->{try{Files.delete(p);}catch(IOException ignored){}});}}
  }
}
