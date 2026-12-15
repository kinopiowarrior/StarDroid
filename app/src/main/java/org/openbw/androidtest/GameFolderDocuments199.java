package org.openbw.androidtest;

import android.content.ContentResolver;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import java.io.IOException;
import java.io.File;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/** Discover a complete installation or classic game files within the selected tree. */
final class GameFolderDocuments199 {
  private static final String[] COLUMNS = {
    DocumentsContract.Document.COLUMN_DOCUMENT_ID,
    DocumentsContract.Document.COLUMN_DISPLAY_NAME,
    DocumentsContract.Document.COLUMN_MIME_TYPE,
    DocumentsContract.Document.COLUMN_SIZE
  };
  private static final class Entry {
    String id, name;
    boolean directory;
    long size;
  }
  static final class Selection {
    final RemasteredPack.Source installation;
    final List<ArchiveImports.FolderSource> files;
    Selection(RemasteredPack.Source installation,List<ArchiveImports.FolderSource> files) {
      this.installation=installation;this.files=files;
    }
  }
  private final ContentResolver resolver;
  private final Uri tree;
  private final ArchiveImports.Progress progress;
  private final Set<String> visited=new HashSet<>();
  private final List<RemasteredPack.Source> installations=new ArrayList<>();
  private File privateView;
  private boolean missingBuildInfo;
  private final List<ArchiveImports.FolderSource> files=new ArrayList<>();
  private int entries;

  private GameFolderDocuments199(ContentResolver resolver,Uri tree,ArchiveImports.Progress progress) {
    this.resolver=resolver;this.tree=tree;this.progress=progress;
  }
  static Selection select(ContentResolver resolver,Uri tree,ArchiveImports.Progress progress)throws IOException {
    return select(resolver, tree, progress, null);
  }
  static Selection select(ContentResolver resolver, Uri tree, ArchiveImports.Progress progress,
                          File privateView) throws IOException {
    GameFolderDocuments199 scan=new GameFolderDocuments199(resolver,tree,progress);
    scan.privateView=privateView;
    scan.collect(DocumentsContract.getTreeDocumentId(tree),"",0,null);

    GameImportSource1910.checkSources(scan.files,progress);
    if(scan.installations.size()>1)
      throw new IOException("More than one StarCraft installation was found. Select one installation folder.");
    // A CASC installation is complete on its own. Never merge a different set of
    // loose MPQs from a sibling/backup directory into the extracted generation.
    if(!scan.installations.isEmpty())
      return new Selection(scan.installations.get(0),new ArrayList<>());
    if (scan.missingBuildInfo)
      throw new IOException("Found StarCraft Data, but the file provider did not expose .build.info. Select the installation folder containing both, or import a ZIP containing Data and .build.info.");
    if(scan.files.isEmpty())
      throw new IOException("No supported game files were found. Select the StarCraft folder containing Data and .build.info, or the folder containing your MPQ files. If you selected Data, go back one folder.");
    return new Selection(null,scan.files);
  }
  private void collect(String id,String prefix,int depth, List<Entry> listed)throws IOException {
    if(depth>16||!visited.add(id))throw new IOException("Invalid installation folder structure.");
    ArchiveImports.check(progress,"Checking StarCraft folder…",entries,0);
    List<Entry> children=listed != null ? listed : children(id);
    Entry info=null,data=null;
    for(Entry entry:children) {
      if(!entry.directory&&entry.name.equalsIgnoreCase(".build.info"))info=entry;
      if(entry.directory&&entry.name.equalsIgnoreCase("Data"))data=entry;
    }
    List<Entry> contents = null;
    if (info == null && data != null) {
      contents = children(data.id);
      boolean segments = false, config = false;
      for (Entry child : contents) if (child.directory) {
        segments |= child.name.equalsIgnoreCase("data") || child.name.equalsIgnoreCase("darch");
        config |= child.name.equalsIgnoreCase("config");
      }
      if (segments && config) {
        String hidden = externalBuildInfoId(id);
        if (hidden != null) installations.add(RemasteredDocuments.source(resolver, tree, id, hidden, privateView));
        else missingBuildInfo = true;
        return;
      }
    }
    if(info!=null&&data!=null) {
      installations.add(RemasteredDocuments.source(resolver, tree, id, info.id, privateView));
      // The Remastered adapter validates and copies Data after discovery. It can
      // contain tens of thousands of files; do not enumerate it twice.
      return;
    }
    for(Entry entry:children) {
      String path=prefix+entry.name;
      if(entry.directory)collect(entry.id,path+"/",depth+1,entry == data ? contents : null);
      else if(GameContentImport.accept(path,0)) {
        final Entry file=entry;
        files.add(new ArchiveImports.FolderSource() {
          public String name(){return path;}
          public long size(){return file.size;}
          public InputStream open()throws IOException {
            try {return resolver.openInputStream(DocumentsContract.buildDocumentUriUsingTree(tree,file.id));}
            catch(SecurityException unavailable) {
              throw new IOException("Folder access was lost. Select the StarCraft folder again.",unavailable);
            }
          }
        });
        if(files.size()>GameContentImport.LIMITS.maxEntries)
          throw new IOException("The selected folder contains too many game files. Select a smaller folder.");
      }
    }
  }
  // The platform ExternalStorageProvider uses volume:path IDs. Restrict the explicit
  // lookup to this provider and the already granted directory. Other providers use opaque IDs.
  private String externalBuildInfoId(String parent) {
    if (!"com.android.externalstorage.documents".equals(tree.getAuthority()) || parent.indexOf(':') < 1)
      return null;
    String id = parent + (parent.endsWith(":") || parent.endsWith("/") ? "" : "/") + ".build.info";
    Uri document = DocumentsContract.buildDocumentUriUsingTree(tree, id);
    try (Cursor cursor = resolver.query(document, COLUMNS, null, null, null)) {
      if (cursor != null && cursor.moveToNext() && id.equals(cursor.getString(0))
          && ".build.info".equalsIgnoreCase(cursor.getString(1))
          && !DocumentsContract.Document.MIME_TYPE_DIR.equals(cursor.getString(2))) return id;
    } catch (IllegalArgumentException | SecurityException inaccessible) { /* Give folder-specific recovery instructions. */ }
    return null;
  }
  private List<Entry> children(String id)throws IOException {
    List<Entry> result=new ArrayList<>();Set<String> names=new HashSet<>();
    Uri uri=DocumentsContract.buildChildDocumentsUriUsingTree(tree,id);
    try(Cursor cursor=resolver.query(uri,COLUMNS,null,null,null)) {
      if(cursor==null)throw new IOException("Cannot read selected folder.");
      while(cursor.moveToNext()) {
        ArchiveImports.check(progress,"Checking StarCraft folder…",entries,0);
        Entry entry=new Entry();entry.id=cursor.getString(0);entry.name=cursor.getString(1);
        if(entry.id==null||entry.name==null||entry.name.indexOf('/')>=0||entry.name.indexOf('\\')>=0)
          throw new IOException("Invalid file name in selected folder.");
        String name=RemasteredPack.safePath(entry.name);
        if(!names.add(name))throw new IOException("Duplicate installation files.");
        entry.directory=DocumentsContract.Document.MIME_TYPE_DIR.equals(cursor.getString(2));
        entry.size=cursor.isNull(3)?-1:cursor.getLong(3);
        if(entry.size<=0)entry.size=-1;
        if(++entries>RemasteredPack.MAX_ENTRIES)throw new IOException("The selected folder contains too many files.");
        result.add(entry);
      }
    } catch(SecurityException unavailable) {
      throw new IOException("Folder access was lost. Select the StarCraft folder again.",unavailable);
    }
    return result;
  }
}
