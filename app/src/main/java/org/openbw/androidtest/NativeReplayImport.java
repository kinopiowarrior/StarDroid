package org.openbw.androidtest;

import java.io.*;
import java.util.*;

/** Replay archive admission; compressed containers never become owned replay files. */
final class NativeReplayImport {
  static final int MAX_COUNT=10000, MAX_ENTRIES=50000;
  static final long MAX_BATCH=8L*1024*1024*1024;

  static final class Result {
    int accepted,rejected,sourceFailures;
    File first;
    String failure="";
    String message() {
      String text=accepted==0?"No replays were imported.":accepted+(accepted==1?" replay imported.":" replays imported.");
      if(rejected>0)text+="\n"+rejected+(rejected==1?" replay could not be imported.":" replays could not be imported.");
      if(sourceFailures>0)text+="\n"+sourceFailures+(sourceFailures==1?" selected archive or file could not be read.":" selected archives or files could not be read.");
      if(!failure.isEmpty())text+="\n"+failure;
      return text;
    }
  }

  static boolean isReplay(String name) {
    return name!=null&&name.toLowerCase(Locale.ROOT).endsWith(".rep");
  }

  static Result run(List<? extends ArchiveImports.Source> sources,File cache,File files,
      NativeReplays.Validator validator,ArchiveImports.Progress progress) {
    Result result=new Result();
    ArrayList<ArchiveImports.Prepared> prepared=new ArrayList<>();
    try {
      if(sources.isEmpty())throw new IOException("No replay files were selected.");
      if(sources.size()>MAX_COUNT)throw new IOException("Import up to 10000 replays at once.");
      List<ArchiveImports.Group> groups=ArchiveImports.groups(sources);
      long totalBytes=0;int totalCount=0;
      // Finish extraction before committing anything, so a batch-limit failure is atomic.
      for(ArchiveImports.Group group:groups) {
        try {
          ArchiveImports.Prepared extracted=ArchiveImports.prepare(group,cache,
              new ArchiveImports.Limits(MAX_BATCH,MAX_BATCH,MAX_BATCH,MAX_ENTRIES),
              (name,size)-> {
                if(!isReplay(name))return false;
                if(size>NativeReplays.LIMIT)throw new IOException("Replay exceeds 128 MiB");
                return true;
              },progress);
          prepared.add(extracted);
          if(extracted.files.isEmpty())throw new IOException("No .rep replays in the selected file or archive.");
          for(ArchiveImports.Entry entry:extracted.files){totalBytes+=entry.size;totalCount++;}
        } catch(IOException failure) {
          result.sourceFailures++;result.failure=group.name+": "+problem(failure);
        }
        if(totalBytes>MAX_BATCH)throw new IOException("Replay pack exceeds 8 GiB.");
        if(totalCount>MAX_COUNT)throw new IOException("Import up to 10000 replays at once.");
      }
      NativeReplays store=new NativeReplays(files);
      for(ArchiveImports.Prepared extracted:prepared) {
        if(extracted.files.isEmpty())continue;
        try {
          List<File> imported=install(extracted,store,validator,progress);
          result.accepted+=imported.size();
          if(result.first==null&&!imported.isEmpty())result.first=imported.get(0);
        } catch(Exception failure) {
          result.rejected+=extracted.files.size();result.failure=problem(failure);
        }
      }
    } catch(Exception failure) {result.failure=problem(failure);}
    finally {for(ArchiveImports.Prepared extracted:prepared)extracted.close();}
    return result;
  }

  private static String problem(Exception failure) {
    String message=failure.getMessage();
    return message==null||message.trim().isEmpty()?failure.getClass().getSimpleName():message;
  }

  private static byte[] bytes(File file)throws IOException {
    if(!file.isFile()||file.length()<16||file.length()>NativeReplays.LIMIT)
      throw new IOException("Replay must be between 16 bytes and 128 MiB");
    try(InputStream in=new FileInputStream(file);ByteArrayOutputStream out=new ByteArrayOutputStream()) {
      byte[] block=new byte[65536];int n;
      while((n=in.read(block))!=-1) {
        if(n>NativeReplays.LIMIT-out.size())throw new IOException("Replay exceeds 128 MiB");
        out.write(block,0,n);
      }
      if(out.size()<16)throw new IOException("Replay is truncated");
      return out.toByteArray();
    }
  }

  private static void validate(ArchiveImports.Entry entry,byte[] data,NativeReplays.Validator validator)throws Exception {
    try {validator.check(data);}
    catch(Exception failure){throw new IOException(entry.name+": "+problem(failure),failure);}
  }

  /** Admit the complete group before writing any replay, then roll back only new files on failure. */
  static List<File> install(ArchiveImports.Prepared prepared,NativeReplays store,
      NativeReplays.Validator validator,ArchiveImports.Progress progress)throws Exception {
    if(validator==null)throw new IllegalArgumentException("Replay validator is required");
    if(prepared.files.isEmpty())throw new IOException("No .rep replays in the selected archive.");
    if(prepared.files.size()>MAX_COUNT)throw new IOException("Import up to 10000 replays at once.");
    long total=0;int count=0;
    for(ArchiveImports.Entry entry:prepared.files) {
      if(!isReplay(entry.name))throw new IOException("Choose a .rep replay, ZIP, or RAR archive.");
      total+=entry.size;if(total>MAX_BATCH)throw new IOException("Replay pack exceeds 8 GiB.");
      validate(entry,bytes(entry.file),validator);
      if(progress!=null&&!progress.update("Checking replays",++count,prepared.files.size()))throw new IOException("Import cancelled.");
    }
    synchronized(NativeReplays.class) {
      Set<File> previous=new HashSet<>(store.list());
      ArrayList<File> installed=new ArrayList<>();
      try {
        count=0;
        for(ArchiveImports.Entry entry:prepared.files) {
          // Keep native validation and persisted bytes identical even if a staged file changes.
          byte[] data=bytes(entry.file);validate(entry,data,validator);
          File saved=store.save(data,entry.name);installed.add(saved);
          if(progress!=null&&!progress.update("Importing replays",++count,prepared.files.size()))throw new IOException("Import cancelled.");
        }
        return installed;
      } catch(Exception failure) {
        for(File file:new LinkedHashSet<>(installed))if(!previous.contains(file)) {
          try{store.delete(file);}catch(IOException cleanup){failure.addSuppressed(cleanup);}
        }
        throw failure;
      }
    }
  }
}
