package android.database;
public interface Cursor extends AutoCloseable {boolean moveToFirst();String getString(int index);int getColumnIndex(String name);void close();}
