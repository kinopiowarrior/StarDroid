package android.os;
import java.io.*;
public final class ParcelFileDescriptor implements Closeable {
  private final RandomAccessFile file;
  public ParcelFileDescriptor(File source) throws FileNotFoundException {file=new RandomAccessFile(source,"r");}
  public long getStatSize(){try{return file.length();}catch(IOException error){return -1;}}
  public int getFd(){
    try {
      java.lang.reflect.Field fd=FileDescriptor.class.getDeclaredField("fd");
      fd.setAccessible(true);
      return fd.getInt(file.getFD());
    } catch(Exception error){throw new AssertionError(error);}
  }
  public void close() throws IOException {file.close();}
}
