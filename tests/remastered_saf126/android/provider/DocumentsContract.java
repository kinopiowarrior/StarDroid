package android.provider;
import android.net.Uri;
public final class DocumentsContract {
  public static String getTreeDocumentId(Uri tree) { return tree.id; }
  public static Uri buildDocumentUriUsingTree(Uri tree,String id) { return new Uri(id,false); }
  public static Uri buildChildDocumentsUriUsingTree(Uri tree,String id) { return new Uri(id,true); }
  public static final class Document {
    public static final String COLUMN_DOCUMENT_ID="id",COLUMN_DISPLAY_NAME="name",COLUMN_MIME_TYPE="mime",COLUMN_SIZE="size",MIME_TYPE_DIR="directory";
  }
}
