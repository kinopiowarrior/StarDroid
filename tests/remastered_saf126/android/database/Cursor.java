package android.database;
public interface Cursor extends AutoCloseable {
  boolean moveToNext(); String getString(int index); boolean isNull(int index);
  long getLong(int index); void close();
}
