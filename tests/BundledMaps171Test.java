package org.openbw.androidtest;

import android.content.res.AssetManager;
import java.io.*;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;
import org.json.*;

/** Fresh installs and old hash-addressed collections, using the five original assets. */
public final class BundledMaps171Test {
  static int checks;
  static void check(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
  static File sidecar(File map,String suffix){return new File(map.getParentFile(),map.getName().substring(0,64)+suffix);}
  static String sha(File file)throws Exception {
    MessageDigest digest=MessageDigest.getInstance("SHA-256");digest.update(Files.readAllBytes(file.toPath()));
    StringBuilder result=new StringBuilder();for(byte b:digest.digest())result.append(String.format(Locale.ROOT,"%02x",b&255));return result.toString();
  }
  static File bundled(JSONObject spec,File assets,File files,File cache)throws Exception {
    try(InputStream in=new FileInputStream(new File(assets,"ums/"+spec.getString("filename")))) {
      return NativeMaps.installBundled(in,spec.getString("filename"),spec.getString("sha256"),spec.getLong("bytes"),files,cache);
    }
  }
  static File imported(JSONObject spec,File assets,File files,File cache)throws Exception {
    List<NativeMaps.Staged> staged=NativeMaps.stage(new FileInputStream(new File(assets,"ums/"+spec.getString("filename"))),spec.getString("filename"),cache);
    NativeMaps.Imported result=NativeMaps.importMaps(staged,files,map->{check(sha(map).equals(spec.getString("sha256")),"Import payload differs");},(done,total)->{});
    check(result.accepted==1&&result.rejected==0,"Explicit import rejected");
    check(result.collection.contains(result.first),"Explicitly imported original remains hidden");
    return result.first;
  }
  static void aliases(File map,String... names)throws Exception {
    Files.write(sidecar(map,".name").toPath(),names[0].getBytes("UTF-8"));
    try(DataOutputStream out=new DataOutputStream(new FileOutputStream(sidecar(map,".names112")))) {
      out.writeInt(0x4e533132);out.writeInt(names.length);for(String name:names)out.writeUTF(name);
    }
  }
  static boolean visible(File files,File map){return NativeMaps.list(files).contains(map);}
  static File dir(Path root,String name)throws Exception{return Files.createDirectory(root.resolve(name)).toFile();}
  public static void main(String[] args)throws Exception {
    File current=new File(args[0]),previous=new File(args[1]);
    JSONArray specs=new JSONObject(new String(Files.readAllBytes(new File(previous,"ums/manifest.json").toPath()),"UTF-8")).getJSONArray("maps");
    check(specs.length()==5,"Upgrade fixture must contain exactly five prior bundled maps");
    Path temp=Files.createTempDirectory("bundled-maps171-");
    try {
      File cache=dir(temp,"cache"),fresh=dir(temp,"fresh"),upgrade=dir(temp,"upgrade");
      BundledUmsMaps.install(new AssetManager(current),fresh,cache);
      check(NativeMaps.list(fresh).equals(Arrays.asList((File)null)),"Fresh install is not Weave-only");
      check(!new File(fresh,"melee-maps").exists(),"Fresh install copied a retired sample");
      check(NativeMapCatalog113.entries(fresh).size()==1&&NativeMapCatalog113.entries(fresh).get(0).name.equals("Weave"),"Weave catalog entry is missing or duplicated");
      List<File> installed=new ArrayList<>();Map<Path,byte[]> saved=new LinkedHashMap<>();
      for(int i=0;i<specs.length();i++) {
        JSONObject spec=specs.getJSONObject(i);File map=bundled(spec,previous,upgrade,cache);installed.add(map);
        check(map.isFile()&&!sidecar(map,".imported171").exists(),"Bundle granted explicit import provenance");
        check(sha(map).equals(spec.getString("sha256")),"Upgrade fixture bytes differ");
        // The catalog sidecar must remain untouched even for retired entries.
        Files.write(sidecar(map,".catalog113").toPath(),new byte[]{10,20,30});
        for(String suffix:new String[]{".scx",".name",".names112",".catalog113"}) {
          Path path=sidecar(map,suffix).toPath();saved.put(path,Files.readAllBytes(path));
        }
      }
      for(int n=0;n<3;n++) {
        BundledUmsMaps.install(new AssetManager(current),upgrade,cache);
        check(NativeMaps.list(upgrade).equals(Arrays.asList((File)null)),"An old sample remained visible/reappeared");
        check(NativeMapCatalog113.entries(upgrade).size()==1,"Catalog bypasses retirement filter");
      }
      for(Map.Entry<Path,byte[]> item:saved.entrySet())check(Arrays.equals(Files.readAllBytes(item.getKey()),item.getValue()),"Retirement changed save/replay map bytes or metadata");
      for(int i=0;i<specs.length();i++)check(NativeMaps.savedSourceName112(upgrade,installed.get(i)).equals(specs.getJSONObject(i).getString("filename")),"Old save source-name resolution lost");
      // Same-name/same-byte imports are deliberately restored with explicit provenance.
      JSONObject first=specs.getJSONObject(0);File restored=imported(first,previous,upgrade,cache);
      check(restored.equals(installed.get(0))&&sidecar(restored,".imported171").isFile(),"Reimport duplicated bytes or lost provenance");
      check(visible(upgrade,restored)&&NativeMaps.list(upgrade).size()==2,"Reimport did not persist through relisting");
      check(bundled(first,previous,upgrade,cache).equals(restored)&&visible(upgrade,restored),"Bundle overwrote explicit import choice");
      NativeMaps.delete113(upgrade,restored,restored.length(),restored.lastModified());
      check(!restored.exists()&&!sidecar(restored,".imported171").exists()&&sidecar(restored,".deleted113").isFile(),"Delete left stale explicit import provenance");
      check(bundled(first,previous,upgrade,cache)==null,"Deleted sample was reinstalled");
      restored=imported(first,previous,upgrade,cache);
      check(!sidecar(restored,".deleted113").exists()&&visible(upgrade,restored),"Reimport did not restore deleted original");
      // Conservative handling of pre-update imports whose origin was not recorded.
      File renamed=dir(temp,"renamed"),renameMap=bundled(first,previous,renamed,cache);
      aliases(renameMap,"My Defense.scx",first.getString("filename"));
      check(visible(renamed,renameMap),"Different display alias was retired");
      aliases(renameMap,first.getString("filename"),"My pack/"+first.getString("filename"));
      check(visible(renamed,renameMap),"ZIP member source path was retired");
      File modified=dir(temp,"modified"),changed=bundled(first,previous,modified,cache);
      byte[] original=Files.readAllBytes(changed.toPath()),different=original.clone();different[different.length/2]^=1;
      Files.write(changed.toPath(),different);
      check(visible(modified,changed)&&Arrays.equals(different,Files.readAllBytes(changed.toPath())),"Same-size modified bytes were hidden or changed");
      Files.write(changed.toPath(),Arrays.copyOf(original,original.length-1));
      check(visible(modified,changed),"Different-size map was hidden");
      File unknown=dir(temp,"unknown"),unknownMap=bundled(first,previous,unknown,cache);
      Files.delete(sidecar(unknownMap,".names112").toPath());
      check(!visible(unknown,unknownMap),"Legacy original-name-only sample was not retired");
      Files.delete(sidecar(unknownMap,".name").toPath());
      check(visible(unknown,unknownMap),"Missing provenance was treated as bundled");
      aliases(unknownMap,first.getString("filename"));Files.write(sidecar(unknownMap,".names112").toPath(),new byte[]{1,2,3});
      check(visible(unknown,unknownMap),"Corrupt source list fell back to stale original label");
      aliases(unknownMap,first.getString("filename"));Files.write(sidecar(unknownMap,".name").toPath(),new byte[8193]);
      check(visible(unknown,unknownMap),"Oversized legacy label was treated as proof of origin");
      aliases(unknownMap,first.getString("filename"));Files.write(sidecar(unknownMap,".names112").toPath(),new byte[262145]);
      check(visible(unknown,unknownMap),"Oversized source metadata was retired");
      aliases(unknownMap,first.getString("filename"));Files.delete(sidecar(unknownMap,".names112").toPath());
      File outside=new File(temp.toFile(),"external-names");Files.write(outside.toPath(),new byte[]{1});
      Files.createSymbolicLink(sidecar(unknownMap,".names112").toPath(),outside.toPath());
      check(visible(unknown,unknownMap)&&outside.length()==1,"Symlink source metadata was retired or changed");
      File linked=dir(temp,"linked"),linkedMap=bundled(first,previous,linked,cache);
      File outsideMap=new File(temp.toFile(),"external-map.scx");Files.copy(linkedMap.toPath(),outsideMap.toPath());Files.delete(linkedMap.toPath());
      Files.createSymbolicLink(linkedMap.toPath(),outsideMap.toPath());
      check(visible(linked,linkedMap)&&sha(outsideMap).equals(first.getString("sha256")),"Symlink map was retired or modified");
      File custom=dir(temp,"custom"),source=new File(cache,"personal.scx");Files.write(source.toPath(),new byte[]{4,3,2,1});
      File customMap=NativeMaps.install(new NativeMaps.Staged(source,first.getString("filename")),custom);
      check(visible(custom,customMap)&&!sidecar(customMap,".imported171").exists(),"Different content sharing sample name was affected");
      File official=new File(upgrade,"campaigns");official.mkdirs();File campaign=new File(official,"mission.scx");Files.write(campaign.toPath(),new byte[]{77,88});
      NativeMaps.list(upgrade);check(Arrays.equals(Files.readAllBytes(campaign.toPath()),new byte[]{77,88}),"Campaign storage was changed");
      check(cache.listFiles((d,n)->n.startsWith("map-import-")||n.startsWith("bundled-map-")).length==0,"Temporary imports leaked");
      System.out.println("PASS "+checks+" checks: fresh Weave-only inventory, five real legacy copies retired without deletion, retained saved-map lookup, explicit reimport, delete/reimport, renamed/custom/modified/missing/corrupt/symlink provenance preserved");
    } finally {
      try(java.util.stream.Stream<Path> paths=Files.walk(temp)){paths.sorted(Comparator.reverseOrder()).forEach(path->{try{Files.delete(path);}catch(IOException e){throw new UncheckedIOException(e);}});}
    }
  }
}
