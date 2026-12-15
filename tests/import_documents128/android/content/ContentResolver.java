package android.content;
import android.net.Uri;import android.database.Cursor;import java.io.*;import java.util.*;
public abstract class ContentResolver {
 public abstract Cursor query(Uri uri,String[] projection,String selection,String[] args,String order);
 public abstract InputStream openInputStream(Uri uri)throws IOException;
 public OutputStream openOutputStream(Uri uri,String mode)throws IOException{return new ByteArrayOutputStream();}
 public abstract List<UriPermission> getPersistedUriPermissions();
 public abstract void takePersistableUriPermission(Uri uri,int flags);
 public abstract void releasePersistableUriPermission(Uri uri,int flags);
}
