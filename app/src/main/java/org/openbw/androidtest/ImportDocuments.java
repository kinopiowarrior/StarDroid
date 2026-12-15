package org.openbw.androidtest;

import android.content.ClipData;
import android.content.ContentResolver;
import android.content.Intent;
import android.content.UriPermission;
import android.database.Cursor;
import android.net.Uri;
import android.provider.OpenableColumns;
import java.io.*;
import java.util.*;

/** URI selection and read-grant ownership shared by all archive pickers. */
final class ImportDocuments {
  static List<Uri> selected(Intent data) {
    LinkedHashSet<Uri> result=new LinkedHashSet<>();
    if(data!=null) {
      ClipData clips=data.getClipData();
      if(clips!=null)for(int i=0;i<clips.getItemCount();i++) {
        Uri uri=clips.getItemAt(i).getUri();if(uri!=null)result.add(uri);
      }
      if(result.isEmpty()&&data.getData()!=null)result.add(data.getData());
    }
    return new ArrayList<>(result);
  }
  static List<ArchiveImports.Source> sources(ContentResolver resolver,List<Uri> uris) {
    ArrayList<ArchiveImports.Source> result=new ArrayList<>();
    for(Uri uri:uris)result.add(new ArchiveImports.Source() {
      String name;
      public String name() {
        if(name!=null)return name;
        try(Cursor cursor=resolver.query(uri,new String[]{OpenableColumns.DISPLAY_NAME},null,null,null)) {
          if(cursor!=null&&cursor.moveToFirst())name=cursor.getString(0);
        }catch(RuntimeException ignored) { }
        if(name==null||name.isEmpty())name="Selected file";
        return name;
      }
      public InputStream open()throws IOException {
        try {return resolver.openInputStream(uri);}
        catch(SecurityException unavailable){throw new IOException("File access was lost. Select the files again.",unavailable);}
      }
    });
    return result;
  }
  static final class Grants implements AutoCloseable {
    private final ContentResolver resolver;
    private final List<Uri> acquired;
    private boolean closed;
    Grants(ContentResolver resolver,List<Uri> acquired){this.resolver=resolver;this.acquired=acquired;}
    public synchronized void close() {
      if(closed)return;closed=true;
      for(Uri uri:acquired)try {resolver.releasePersistableUriPermission(uri,Intent.FLAG_GRANT_READ_URI_PERMISSION);}
      catch(RuntimeException unavailable) { }
    }
  }
  static Grants acquire(ContentResolver resolver,List<Uri> selected) {
    Set<Uri> held=new HashSet<>();
    try {for(UriPermission permission:resolver.getPersistedUriPermissions())if(permission.isReadPermission())held.add(permission.getUri());}
    catch(RuntimeException unavailable) { return new Grants(resolver,new ArrayList<Uri>()); }
    List<Uri> acquired=new ArrayList<>();
    for(Uri uri:new LinkedHashSet<>(selected)) {
      if(held.contains(uri))continue;
      try {resolver.takePersistableUriPermission(uri,Intent.FLAG_GRANT_READ_URI_PERMISSION);acquired.add(uri);held.add(uri);}
      catch(RuntimeException temporaryGrantOnly) { }
    }
    return new Grants(resolver,acquired);
  }
  private ImportDocuments() {}
}
