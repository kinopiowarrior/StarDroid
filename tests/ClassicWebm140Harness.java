package org.openbw.androidtest;
import android.graphics.*;
import java.io.*;
import java.lang.reflect.*;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.zip.CRC32;

public final class ClassicWebm140Harness {
  static int checks, frames, switches, metadataFiles;
  static final Canvas canvas = new Canvas();
  static final Paint paint = new Paint();
  static void need(boolean b,String m) { ++checks;if(!b)throw new AssertionError(m); }
  static Object field(Object o,String name)throws Exception {Field f=o.getClass().getDeclaredField(name);f.setAccessible(true);return f.get(o);}
  static void set(Object o,String name,Object value)throws Exception {Field f=o.getClass().getDeclaredField(name);f.setAccessible(true);f.set(o,value);}
  static void await(java.util.function.BooleanSupplier f,String m)throws Exception {long end=System.nanoTime()+TimeUnit.SECONDS.toNanos(10);while(!f.getAsBoolean()&&System.nanoTime()<end)Thread.sleep(2);need(f.getAsBoolean(),m);}
  static void drained()throws Exception {await(()->Hd2Movie.memoryStats136()[0]==0&&Hd2Movie.memoryStats136()[2]==0&&Hd2Movie.classicMemoryStats140()[0]==0&&Hd2Movie.classicMemoryStats140()[2]==0,"movie resources not released");}
  static void limits() {long[] h=Hd2Movie.memoryStats136(),s=Hd2Movie.classicMemoryStats140();need(h[0]<=h[1]&&h[2]<=h[3],"HD budget exceeded");need(s[0]<=s[1]&&s[2]<=s[3],"Classic budget exceeded");}
  static long crc(Bitmap b) {CRC32 crc=new CRC32();byte[]p=new byte[b.buffer.capacity()];b.buffer.duplicate().get(p);crc.update(p);return crc.getValue();}
  static void movie(NativeArt.Movie movie,long t)throws Exception {
    canvas.last=null;Hd2Movie original=(Hd2Movie)field(movie,"classicMovie140");
    need(original!=null,"CASC movie did not use original WebM");
    await(()->{movie.draw(canvas,0,0,movie.bitmap.getWidth(),movie.bitmap.getHeight(),t,false,paint);try {int interval=(Integer)field(original,"interval");return canvas.last!=null&&canvas.last.stamp==(t/interval)*interval;}catch(Exception e){throw new RuntimeException(e);}},"original frame not presented at "+t);
    need(original.displayWidth()==movie.bitmap.getWidth()&&original.displayHeight()==movie.bitmap.getHeight(),"original geometry changed");
    need(Hd2Movie.memoryStats136()[0]==0&&Hd2Movie.memoryStats136()[2]==0,"Classic used HD cache");limits();++frames;
  }
  static String[] table(byte[]b){int n=(b[0]&255)|((b[1]&255)<<8);String[]r=new String[n];for(int i=0;i<n;++i){int p=(b[2+i*2]&255)|((b[3+i*2]&255)<<8),e=p;while(e<b.length&&b[e]!=0)++e;r[i]=new String(b,p,e-p,java.nio.charset.StandardCharsets.ISO_8859_1);}return r;}
  static int portrait(byte[]data,String[]names,String prefix) {int n=data.length/12;for(int i=0;i<n;++i){int entry=NativeArt.u32(data,i*4)-1;if(entry>=0&&entry<names.length&&NativeArt.normal(names[entry]).startsWith(prefix+"/"))return i;}throw new AssertionError(prefix);}
  static void portraitFrame(NativePortrait p,boolean hd)throws Exception {
    canvas.last=null;await(()->{p.draw(canvas,0,0,60,56,0,true,true);try{if(hd)return field(p,"remastered")!=null&&((Hd2Movie)field(p,"remastered")).hasFrame()&&field(p,"movie")==null;NativeArt.Movie m=(NativeArt.Movie)field(p,"movie");if(m==null||field(m,"classicMovie140")==null)return false;Hd2Movie sd=(Hd2Movie)field(m,"classicMovie140");int interval=(Integer)field(sd,"interval");long time=((Double)field(p,"elapsed")).longValue();return sd.hasFrame()&&canvas.last!=null&&canvas.last.stamp==(time/interval)*interval;}catch(Exception e){throw new RuntimeException(e);}},"portrait presentation not ready");
    limits();++frames;
  }
  public static void main(String[] args)throws Exception {
    System.load(args[0]);Path pack=Paths.get(args[1]),source=pack.resolve("classic-webm");RemasteredArt.root=pack.toFile();ClassicMovies140.configure(pack.toFile());
    Hd2Movie.setMemoryLimits(0,0);RemasteredArt.selected=false;
    need(ClassicMovies140.file("../hd2/portrait/foo.webm")==null&&ClassicMovies140.file("glue/../mainmenu/exit.webm")==null,"unsafe movie path accepted");
    List<Path> all=new ArrayList<>();try(java.util.stream.Stream<Path> files=Files.walk(source)){files.filter(Files::isRegularFile).filter(p->p.toString().endsWith(".webm")).sorted().forEach(all::add);}
    need(all.size()>550,"original movie fixture incomplete");
    for(Path file:all){ClassicMovies140.Info info=ClassicMovies140.info(file.toFile());need(info.width>0&&info.height>0&&info.duration>0,"invalid original metadata");++metadataFiles;}
    List<String> records=new ArrayList<>();
    for(Path path:all)if(path.toString().contains("/glue/")){
      String logical=source.relativize(path).toString().replace(File.separatorChar,'/').replace(".webm",".smk");
      need(ClassicMovies140.file(logical).equals(path.toFile()),"logical animation not resolved");
      NativeArt.Movie m=new NativeArt.Movie(path.toFile(),logical);ClassicMovies140.Info info=ClassicMovies140.info(path.toFile());
      for(long t:new long[]{0,info.duration/2,info.duration-1}){canvas.last=null;movie(m,t);records.add(logical+"\t"+t+"\t"+crc(canvas.last));}
      m.close();drained();
    }
    byte[] data=Files.readAllBytes(Paths.get(args[2],"arr/portdata.dat"));String[] names=table(Files.readAllBytes(Paths.get(args[2],"arr/portdata.tbl")));
    for(String race:new String[]{"tmarine","pzealot","zhydra"}){
      int id=portrait(data,names,race);NativePortrait p=new NativePortrait(new NativeArt(),data,names);p.target(id,false);
      for(int turn=0;turn<8;++turn){
        RemasteredArt.selected=false;Hd2Movie.setMemoryLimits(0,0);p.refreshGraphics(new NativeArt());portraitFrame(p,false);
        need(field(p,"remastered")==null,"HD portrait selected in Classic");
        NativeArt.Movie m=(NativeArt.Movie)field(p,"movie");
        for(long t:new long[]{0,m.durationMs/2,m.durationMs-1}){set(p,"elapsed",(double)t);set(p,"lastTime",-1.0);portraitFrame(p,false);}
        RemasteredArt.selected=true;Hd2Movie.setMemoryLimits(32L<<20,64L<<20);p.refreshGraphics(new NativeArt());portraitFrame(p,true);++switches;
      }
      p.close();drained();
      RemasteredArt.selected=false;Hd2Movie.setMemoryLimits(0,0);NativeArt.originalSmk=true;
      NativePortrait legacy=new NativePortrait(new NativeArt(),data,names);legacy.target(id,false);legacy.draw(canvas,0,0,60,56,0,true,true);
      need(NativeBridge.classicFrames>0&&field((NativeArt.Movie)field(legacy,"movie"),"classicMovie140")==null,"existing SMK did not retain priority");legacy.close();NativeArt.originalSmk=false;drained();
    }
    NativeArt.Movie pressure=new NativeArt.Movie(ClassicMovies140.file("glue/mainmenu/multi.smk"),"glue/mainmenu/multi.smk");movie(pressure,0);Hd2Movie.discardResources();drained();movie(pressure,0);
    NativeArt.Movie hover=new NativeArt.Movie(ClassicMovies140.file("glue/readyt/starton.smk"),"glue/readyt/starton.smk");
    need(hover.hasAsyncMenuMovie140(),"Original menu was treated as synchronous SMK");
    need(!hover.prepareMenuHandoff(400,true),"Undecoded original hover replaced idle");
    await(()->hover.prepareMenuHandoff(400,true),"Original hover never reached shared animation phase");
    hover.close();pressure.close();drained();
    Path replacement=Files.createTempDirectory(Paths.get(args[3]).getParent(),"replacement-pack-");
    Path carried=replacement.resolve("classic-webm/glue/mainmenu/multi.webm");Files.createDirectories(carried.getParent());Files.copy(source.resolve("glue/mainmenu/multi.webm"),carried);
    ClassicMovies140.configure(replacement.toFile());
    need(ClassicMovies140.file("glue/mainmenu/multi.smk").equals(carried.toFile()),"Replacement did not resolve carried original content");
    NativeArt.Movie retained=new NativeArt.Movie(carried.toFile(),"glue/mainmenu/multi.smk");movie(retained,0);
    ClassicMovies140.configure(null);drained();retained.close();need(ClassicMovies140.file("glue/mainmenu/multi.smk")==null,"reload retained previous generation");
    try(java.util.stream.Stream<Path> paths=Files.walk(replacement)){paths.sorted(Comparator.reverseOrder()).forEach(path->{try{Files.delete(path);}catch(IOException e){throw new UncheckedIOException(e);}});}
    Files.write(Paths.get(args[3]),records,java.nio.charset.StandardCharsets.UTF_8);
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"metadataFiles\":"+metadataFiles+",\"frames\":"+frames+",\"switches\":"+switches+",\"classicFrameLimit\":"+Hd2Movie.classicMemoryStats140()[1]+",\"classicCompressedLimit\":"+Hd2Movie.classicMemoryStats140()[3]+"}");
  }
}
