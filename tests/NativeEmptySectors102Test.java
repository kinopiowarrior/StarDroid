package org.openbw.androidtest;
import java.io.*;
import java.lang.reflect.*;
import java.nio.file.*;
public final class NativeEmptySectors102Test {
 public static void main(String[] args)throws Exception{
  File root=new File(args[0]);Method compact=NativeData.class.getDeclaredMethod("compactBlock",InputStream.class,RandomAccessFile.class,String.class,long.class,long.class,long.class,long.class,long.class,int.class,byte[].class);compact.setAccessible(true);int checks=0;
  for(String line:Files.readAllLines(new File(root,"rekey.tsv").toPath())){
   String[] a=line.split("\\t");String name=a[0];boolean valid=a[1].equals("1");byte[] body=Files.readAllBytes(new File(root,name+".wire").toPath()),prefix=Files.readAllBytes(new File(root,name+".prefix").toPath());File file=new File(root,name+".mpq");boolean okay=false;
   try(RandomAccessFile out=new RandomAccessFile(file,"rw")){out.setLength(0);out.write(prefix);compact.invoke(null,new ByteArrayInputStream(body),out,"staredit\\scenario.chk",Long.parseLong(a[2]),Long.parseLong(a[3]),(long)body.length,Long.parseLong(a[4]),Long.parseLong(a[5]),Integer.parseInt(a[6]),new byte[65536]);okay=true;}
   catch(InvocationTargetException error){if(!(error.getCause() instanceof IOException))throw error;}
   if(okay!=valid)throw new AssertionError(name+" expected valid="+valid);if(!valid)file.delete();checks++;
  }
  System.out.println("PASS "+checks+" production compactBlock sparse-sector cases");
 }
}
