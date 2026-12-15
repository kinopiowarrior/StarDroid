package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;

/** Actual uploaded ZIPs pass through the production import worker unchanged. */
public final class EudPacks96Test {
  static int checks;
  static void need(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
  static String hash(byte[] bytes)throws Exception {
    StringBuilder s=new StringBuilder();
    for(byte b:MessageDigest.getInstance("SHA-256").digest(bytes))s.append(String.format(Locale.ROOT,"%02x",b&255));
    return s.toString();
  }
  public static void main(String[] args)throws Exception {
    Path maps=Paths.get(args[0]),temp=Files.createTempDirectory("eud96-import-");
    Map<String,byte[]> scenarios=new HashMap<>();Set<String> originals=new HashSet<>();
    try(java.util.stream.Stream<Path> paths=Files.list(maps)){
      for(Path p:(Iterable<Path>)paths.filter(x->x.toString().endsWith(".scx"))::iterator){
        String digest=hash(Files.readAllBytes(p));originals.add(digest);
        byte[] chk=Files.readAllBytes(p.resolveSibling(p.getFileName().toString().replace(".scx",".chk")));
        NativeMapCheck.validate(chk);NativeMapInfo info=NativeMapInfo.parse(chk);
        need(!info.eudWarning.isEmpty(),"Original EUD map not detected: "+p);
        need(info.unsupportedFeatures.isEmpty(),"Map blocked before runtime: "+p);
        need(!info.title.isEmpty()&&info.width>0&&info.height>0,"Missing map metadata");
        need(info.sections.containsKey("MTXM"),"Missing map preview terrain");
        scenarios.put(digest,chk);
      }
    }
    need(originals.size()==5,"Expected all five original maps");
    File cache=Files.createDirectory(temp.resolve("cache")).toFile();
    File files=Files.createDirectory(temp.resolve("files")).toFile();
    List<MapImportTask.Source> sources=new ArrayList<>();
    for(int i=1;i<args.length;i++){
      final File file=new File(args[i]);
      sources.add(new MapImportTask.Source(){public String name(){return file.getName();}
        public InputStream open()throws IOException{return new FileInputStream(file);}});
    }
    try {
      for(boolean multiplayer:new boolean[]{false,true}){
        long ticket=MapImportState.begin(multiplayer,true);
        GameDataOperation.Lease lease=GameDataOperation.begin("Importing maps");
        need(ticket!=0&&lease!=null,"Import could not begin");
        MapImportTask.run(ticket,lease,sources,cache,files,map->{
          String digest=hash(Files.readAllBytes(map.toPath()));
          need(originals.contains(digest),"Staging changed original archive bytes");
          NativeMapCheck.validate(scenarios.get(digest));
        });
        MapImportState.Snapshot state=MapImportState.snapshot();
        need(state!=null&&!state.running,"Import completion remained stuck");
        need(state.accepted==5&&state.rejected==0&&state.sourceFailures==0,"Original pack import failed");
        need(state.multiplayer==multiplayer,"Import changed the originating screen");
        need(state.message.equals("5 maps imported."),"Incorrect completion count");
        need(!GameDataOperation.busy(),"Import retained mutation lease");
        need(state.collection.size()==6,"Original map deduplication failed");
        for(File file:state.collection)if(file!=null)
          need(originals.contains(hash(Files.readAllBytes(file.toPath()))),"Installed map was rewritten");
        need(cache.list().length==0,"Staged map temporary files remained");
        need(MapImportState.dismiss(ticket),"Finished popup cannot be dismissed");
      }
      System.out.println("RESULT {\"checks\":"+checks+",\"maps\":5,\"packs\":"+sources.size()+",\"soloImport\":true,\"multiplayerImport\":true,\"deduplicated\":true,\"originalArchivesPreserved\":true}");
    } finally {
      try(java.util.stream.Stream<Path> paths=Files.walk(temp)){
        paths.sorted(Comparator.reverseOrder()).forEach(p->{try{Files.delete(p);}catch(IOException e){throw new UncheckedIOException(e);}});
      }
    }
  }
}
