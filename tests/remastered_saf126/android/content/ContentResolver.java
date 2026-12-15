package android.content;
import android.net.Uri;
import android.database.Cursor;
import java.io.InputStream;
import java.io.IOException;
public abstract class ContentResolver {
  public abstract Cursor query(Uri uri,String[] projection,String selection,String[] args,String order);
  public android.os.ParcelFileDescriptor openFileDescriptor(Uri uri,String mode) throws java.io.FileNotFoundException {return null;}
  public abstract InputStream openInputStream(Uri uri) throws IOException;
}
