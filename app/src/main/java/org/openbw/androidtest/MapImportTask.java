package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.HashSet;
import java.util.Set;

/** Import worker; completion and mutation ownership never depend on an Activity callback. */
final class MapImportTask {
  interface Source extends ArchiveImports.Source {
    String name();
    InputStream open() throws IOException;
  }
  private static String problem(Exception error) {
    String message=error.getMessage();
    return message==null||message.trim().isEmpty()?error.getClass().getSimpleName():message;
  }
  private static void progress(long ticket,GameDataOperation.Lease lease,String message) {
    MapImportState.update(ticket,message);GameDataOperation.update(lease,message);
  }
  static void run(long ticket,GameDataOperation.Lease lease,List<? extends ArchiveImports.Source> sources,File cache,
      File files,NativeMaps.Validator validator) {
    ArrayList<NativeMaps.Staged> maps=new ArrayList<NativeMaps.Staged>();
    ArrayList<ArchiveImports.Prepared> prepared=new ArrayList<ArchiveImports.Prepared>();
    NativeMaps.Imported result=null;String failure="";int sourceFailures=0;
    try {
      if(sources.isEmpty())throw new IOException("No map files were selected.");
      if(sources.size()>NativeMaps.MAX_COUNT)throw new IOException("Import up to 10000 maps at once.");
      List<ArchiveImports.Group> groups=ArchiveImports.groups(sources);
      long totalMapBytes=0;int index=0;
      for(ArchiveImports.Group group:groups) {
        final String label=(++index)+" / "+groups.size()+": "+group.name;
        progress(ticket,lease,"Reading "+label);
        try {
          // prepare creates the private work root before checking free space on
          // its actual staging directory, including a check before every write.
          // Probing archive-work here reports zero on a fresh installation,
          // because that directory does not exist until prepare creates it.
          final Set<String> found=new HashSet<>();
          ArchiveImports.Prepared extracted=ArchiveImports.prepare(group,cache,
              new ArchiveImports.Limits(NativeMaps.MAX_BATCH,NativeMaps.MAX_BATCH,NativeMaps.MAX_BATCH,NativeMaps.MAX_ENTRIES),
              (name,size)-> {
                if(!NativeMaps.isMap(name))return false;
                if(size>NativeMaps.MAX_MAP)throw new IOException("Map exceeds 64 MB.");
                found.add(name);
                if(found.size()>NativeMaps.MAX_COUNT)throw new IOException("Import up to 10000 maps at once.");
                return true;
              },
              (message,bytes,total)-> {
                progress(ticket,lease,"Reading "+label+"\n"+
                    String.format(Locale.ROOT,"%.1f MB read - %d maps found",bytes/(1024.0*1024.0),found.size()));
                return true;
              });
          prepared.add(extracted);
          if(extracted.files.isEmpty())throw new IOException("No .scm or .scx maps in the selected file or archive.");
          for(ArchiveImports.Entry entry:extracted.files) {
            if(!NativeMaps.isMap(entry.name)||entry.size>NativeMaps.MAX_MAP)throw new IOException("Map exceeds 64 MB.");
          }
          for(ArchiveImports.Entry entry:extracted.files) {
            maps.add(new NativeMaps.Staged(entry.file,new File(entry.name.replace('\\','/')).getName(),entry.name));
            totalMapBytes+=entry.size;
          }
        } catch(Exception e) {
          sourceFailures++;failure=group.name+": "+problem(e);
        }
        if(totalMapBytes>NativeMaps.MAX_BATCH)throw new IOException("Map pack exceeds 8 GiB.");
        if(maps.size()>NativeMaps.MAX_COUNT)throw new IOException("Import up to 10000 maps at once.");
      }
      if(!maps.isEmpty()) {
        progress(ticket,lease,"Checking and importing maps...\n0 / "+maps.size());
        result=NativeMaps.importMaps(maps,files,validator,
            (done,count)->progress(ticket,lease,"Checking and importing maps...\n"+done+" / "+count));
      }
    } catch(Exception e) {failure=problem(e);}
    finally {
      for(NativeMaps.Staged map:maps)map.file.delete();
      for(ArchiveImports.Prepared extracted:prepared)extracted.close();
      MapImportState.finish(ticket,result,failure,sourceFailures);
      MapImportState.Snapshot state=MapImportState.snapshot();
      GameDataOperation.finish(lease,state!=null&&state.id==ticket?state.message:failure);
    }
  }
}
