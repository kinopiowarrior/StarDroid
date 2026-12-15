package org.openbw.androidtest;

import android.content.ContentResolver;
import android.database.Cursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.DocumentsContract;
import java.io.*;
import java.nio.file.*;
import java.util.*;

public final class RemasteredFolder207Test {
  private static final String ROOT = "primary:StarCraft";
  private static final String EXTERNAL = "com.android.externalstorage.documents";
  private static final RemasteredPack.Progress YES = (message, done, count) -> true;
  private static int checks;

  static void need(boolean condition, String why) {
    if (!condition) throw new AssertionError(why);
    checks++;
  }

  static final class Provider extends ContentResolver {
    final Map<String,List<String>> folders = new LinkedHashMap<>();
    final Map<String,File> payload = new HashMap<>();
    final Set<String> streams = new HashSet<>();
    final Uri tree;
    final File segment;
    boolean exposeMetadata = true, regular = true;
    int metadataQueries;
    Provider(Path source, String authority) throws Exception {
      tree = new Uri(ROOT, false, authority);
      segment = source.resolve("data.000").toFile();
      if (!segment.exists()) {
        try (RandomAccessFile out = new RandomAccessFile(segment, "rw")) {
          out.setLength(16 << 20); out.write(57); out.seek(out.length()-1); out.write(241);
        }
      }
      folders.put(ROOT, Arrays.asList("Data", "StarDat.mpq")); // Provider omits dotfile in listing.
      folders.put(ROOT+"/Data", Arrays.asList("Data", "Config"));
      folders.put(ROOT+"/Data/Data", Arrays.asList("data.000"));
      folders.put(ROOT+"/Data/Config", Arrays.asList("abc"));
      payload.put(ROOT+"/Data/Data/data.000", segment);
      for(String file:new String[]{".build.info","StarDat.mpq","Data/Config/abc"}) {
        Path flat=source.resolve(file.replace('/','-'));
        Files.write(flat, new byte[]{5,1,2,7}); payload.put(ROOT+"/"+file, flat.toFile());
      }
    }
    public Cursor query(Uri uri,String[] projection,String select,String[] args,String sort) {
      List<String> rows=new ArrayList<>();
      if (uri.children) {
        for (String child : folders.getOrDefault(uri.id,Collections.emptyList())) rows.add(uri.id+"/"+child);
      } else {
        metadataQueries++;
        if (exposeMetadata && payload.containsKey(uri.id)) rows.add(uri.id);
      }
      return new Cursor(){
        int pos=-1;
        public boolean moveToNext(){return ++pos<rows.size();}
        String id(){return rows.get(pos);}
        public String getString(int col){return col==0?id():col==1?id().substring(id().lastIndexOf('/')+1):
            folders.containsKey(id())?DocumentsContract.Document.MIME_TYPE_DIR:"application/octet-stream";}
        public boolean isNull(int col){return folders.containsKey(id());}
        public long getLong(int col){return payload.get(id()).length();}
        public void close(){}
      };
    }
    public InputStream openInputStream(Uri uri)throws IOException {
      streams.add(uri.id);return new FileInputStream(payload.get(uri.id));
    }
    public ParcelFileDescriptor openFileDescriptor(Uri uri,String mode)throws FileNotFoundException {
      need(mode.equals("r"),"Source descriptor must be read-only");
      return regular ? new ParcelFileDescriptor(payload.get(uri.id)) : null;
    }
    GameFolderDocuments199.Selection select(File view)throws IOException {
      return GameFolderDocuments199.select(this,tree,(m,n,total)->true,view);
    }
  }

  public static void main(String[] args)throws Exception {
    Path work=Paths.get(args[0]); Files.createDirectories(work);
    Path source=Files.createTempDirectory(work,"owner-");
    File view=work.resolve("private-input-view").toFile();
    Provider unsupported=new Provider(source,"opaque");
    try {unsupported.select(view); throw new AssertionError("Silently routed to Classic");}
    catch(IOException e){need(e.getMessage().contains("did not expose .build.info"),"Actionable hidden metadata error");}
    need(unsupported.metadataQueries==0,"Opaque providers never receive invented document IDs");
    Provider p=new Provider(source,EXTERNAL);
    p.exposeMetadata=false;
    try {p.select(view);throw new AssertionError("Silent fallback to adjacent StarDat.mpq");}
    catch(IOException e){need(e.getMessage().contains(".build.info"),"Explicit missing Remastered metadata");}
    p.exposeMetadata=true;
    GameFolderDocuments199.Selection selection=p.select(view);
    need(selection.installation!=null && selection.files.isEmpty(),"Hidden metadata picks only complete install");
    String segmentName="Data/data/data.000";
    for(boolean direct:new boolean[]{true,false}) {
      p.regular=direct;p.streams.clear();
      File stage=Files.createTempDirectory(work,"stage").toFile();
      try(RemasteredPack.SourceView opened=selection.installation.open(stage,YES)){
        File mapped=new File(opened.directory,segmentName);
        need(direct==Files.isSymbolicLink(mapped.toPath()),"Seekable source alias / stream fallback");
        need(new File(opened.directory,".build.info").length()==4,"Metadata is readable by the extractor");
        need(new File(opened.directory,"Data/config/abc").length()==4,"Metadata copied onto selected volume");
        need(direct==!new File(stage,segmentName).exists(),"16 MiB source segment takes no staging space on direct path");
        need(direct==!p.streams.contains(ROOT+"/Data/Data/data.000"),"Direct source avoids whole-file stream");
        try(RandomAccessFile nativeConsumer=new RandomAccessFile(mapped,"r")) {
          need(nativeConsumer.read()==57,"Native reader can access start");
          nativeConsumer.seek(nativeConsumer.length()-1);
          need(nativeConsumer.read()==241,"Native reader can seek to end");
        }
      }
      need(!view.exists() && p.segment.length()==16<<20,"Close only removes temporary aliases");
    }
    p.regular=true;
    File stage=Files.createTempDirectory(work,"cancel").toFile();
    try {selection.installation.open(stage,(m,n,t)->!m.startsWith("Copying"));throw new AssertionError("Missing cancellation");}
    catch(IOException e){need(e.getMessage().contains("cancel"),"Cancelled after opening segment");}
    need(!view.exists() && p.segment.isFile(),"Cancellation releases source view and preserves source");
    File graphics=work.resolve("graphics").toFile();
    RemasteredPack.Extractor extract=(input,output,progress)->{
      need(Files.isSymbolicLink(new File(input,segmentName).toPath()),"Native extraction consumes the granted view");
      Files.createDirectories(new File(output,"sd/tileset").toPath());
      Files.write(new File(output,"sd/tileset/platform.spk").toPath(),new byte[]{1});
      Files.write(new File(output,"locale-info149.json").toPath(),new byte[]{123,125});
      Files.write(new File(output,"main_122.anim").toPath(),new byte[]{1});
      return 1;
    };
    RemasteredPack.Result installed=RemasteredPack.install(graphics,selection.installation,extract,
        path->new File(path,"main_122.anim").isFile()?1:0,YES);
    need(installed.summary().contains("1 sprite animation"),"Success explicitly lists installed graphics");
    need(Hd2SpritePack.installedCount(graphics,Collections.singleton("main_122.anim"))==1,"Installed indicator sees committed generation");
    File prior=Hd2SpritePack.current(graphics);
    try {
      RemasteredPack.install(graphics,selection.installation,(input,output,progress)->{throw new IOException("Bad CASC");},path->0,YES);
      throw new AssertionError("Native failure hidden");
    }catch(IOException expected){need(expected.getMessage().equals("Bad CASC"),"Native error returned to UI");}
    need(prior.equals(Hd2SpritePack.current(graphics)) && !view.exists(),"Failure retains previous generation and closes source");
    System.out.println("PASS "+checks+" hidden-metadata, source capability, byte parity, random access, streaming fallback and cleanup checks");
  }
}
