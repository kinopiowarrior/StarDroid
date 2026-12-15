package org.openbw.androidtest;

import java.io.File;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Immutable import status survives Activity recreation without retaining a View. */
final class MapImportState {
  static final class Snapshot {
    final long id, revision;
    final boolean running, multiplayer, expansion;
    final String message;
    final int accepted, rejected, sourceFailures, duplicates;
    final File first;
    final List<File> collection;
    final List<File> installed;
    Snapshot(long id,long revision,boolean running,boolean multiplayer,boolean expansion,
        String message,int accepted,int rejected,int sourceFailures,File first,List<File> collection) {
      this(id,revision,running,multiplayer,expansion,message,accepted,rejected,sourceFailures,first,collection,0,Collections.emptyList());
    }
    Snapshot(long id,long revision,boolean running,boolean multiplayer,boolean expansion,
        String message,int accepted,int rejected,int sourceFailures,File first,List<File> collection,int duplicates,List<File> installed) {
      this.id=id;this.revision=revision;this.running=running;
      this.multiplayer=multiplayer;this.expansion=expansion;this.message=message;
      this.accepted=accepted;this.rejected=rejected;this.sourceFailures=sourceFailures;this.first=first;
      this.collection=collection==null?null:Collections.unmodifiableList(new ArrayList<File>(collection));
      this.duplicates=duplicates;this.installed=Collections.unmodifiableList(new ArrayList<File>(installed));
    }
  }
  private static Snapshot current;
  private static long sequence;

  static synchronized long begin(boolean multiplayer,boolean expansion) {
    if(current!=null)return 0;
    long id=++sequence;
    current=new Snapshot(id,1,true,multiplayer,expansion,"Reading selected maps...",0,0,0,null,null);
    return id;
  }
  static synchronized Snapshot snapshot(){return current;}
  static synchronized void update(long id,String message) {
    if(current==null||current.id!=id||!current.running)return;
    current=new Snapshot(id,current.revision+1,true,current.multiplayer,current.expansion,
        message==null?"Reading selected maps...":message,0,0,0,null,null);
  }
  static synchronized void finish(long id,NativeMaps.Imported result,String failure,int sourceFailures) {
    if(current==null||current.id!=id||!current.running)return;
    int accepted=result==null?0:result.accepted,rejected=result==null?0:result.rejected;
    StringBuilder message=new StringBuilder();
    if(accepted>0)message.append(accepted).append(accepted==1?" map imported.":" maps imported.");
    else message.append("No maps were imported.");
    if(result!=null&&result.duplicates>0)message.append('\n').append(result.duplicates)
        .append(result.duplicates==1?" was already in the collection.":" were already in the collection.");
    if(rejected>0)message.append('\n').append(rejected).append(rejected==1?" map could not be imported.":" maps could not be imported.");
    if(sourceFailures>0)message.append('\n').append(sourceFailures).append(sourceFailures==1?" selected file could not be read.":" selected files could not be read.");
    String detail=failure==null?"":failure.trim();
    if(!detail.isEmpty())message.append("\n\n").append(detail);
    if(result!=null&&result.failure!=null&&!result.failure.trim().isEmpty()&&!result.failure.trim().equals(detail))
      message.append("\n\n").append(result.failure.trim());
    current=new Snapshot(id,current.revision+1,false,current.multiplayer,current.expansion,
        message.toString(),accepted,rejected,sourceFailures,result==null?null:result.first,result==null?null:result.collection,
        result==null?0:result.duplicates,result==null?Collections.emptyList():result.installed);
  }
  static synchronized boolean dismiss(long id) {
    if(current==null||current.id!=id||current.running)return false;
    current=null;return true;
  }
}
