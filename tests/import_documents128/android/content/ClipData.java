package android.content;
import android.net.Uri;import java.util.*;
public final class ClipData {private final List<Item> items=new ArrayList<>();public ClipData(Uri...uris){for(Uri uri:uris)items.add(new Item(uri));}public int getItemCount(){return items.size();}public Item getItemAt(int at){return items.get(at);}public static class Item {private final Uri uri;public Item(Uri uri){this.uri=uri;}public Uri getUri(){return uri;}}}
