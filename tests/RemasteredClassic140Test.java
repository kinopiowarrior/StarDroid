package org.openbw.androidtest;
import java.io.*;
import java.nio.file.*;
import java.security.*;
import java.util.*;

/** Authored fixtures exercise archive determinism and content/graphics rollback. */
public final class RemasteredClassic140Test {
  static int checks;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static byte[] digest(File f)throws Exception {MessageDigest h=MessageDigest.getInstance("SHA-256");try(InputStream in=new FileInputStream(f)){byte[]b=new byte[65536];for(int n;(n=in.read(b))!=-1;)h.update(b,0,n);}return h.digest();}
  static void fail(Action a,String message)throws Exception {boolean failed=false;try{a.run();}catch(IOException expected){failed=true;}check(failed,message);}
  interface Action{void run()throws Exception;}
  static final RemasteredPack.Progress GO=(m,d,t)->true;
  static void synthetic(File root)throws Exception {
    root.mkdirs();File a=new File(root,"a.dat"),b=new File(root,"b.dat");
    Files.write(a.toPath(),new byte[]{1,2,3,4});byte[] repeated=new byte[10000];Arrays.fill(repeated,(byte)17);Files.write(b.toPath(),repeated);
    Map<String,File> first=new LinkedHashMap<>();first.put("arr/b.dat",b);first.put("arr/a.dat",a);
    Map<String,File> second=new LinkedHashMap<>();second.put("ARR/A.DAT",a);second.put("arr/b.dat",b);
    File x=new File(root,"first.mpq"),y=new File(root,"second.mpq");InstallationArchive140.write(x,first,GO);InstallationArchive140.write(y,second,GO);
    check(Arrays.equals(digest(x),digest(y)),"Archive bytes must not depend on map order/case.");
    NativeMapArchive.inspect(x,1024*1024);
    byte[] before=digest(x);fail(()->InstallationArchive140.write(x,first,GO),"Existing destination must be rejected.");check(Arrays.equals(before,digest(x)),"Existing destination was changed.");
    File cancelled=new File(root,"cancelled.mpq");fail(()->InstallationArchive140.write(cancelled,first,(m,d,t)->false),"Cancellation must stop archive creation.");check(!cancelled.exists(),"Cancelled archive survived.");
    File link=new File(root,"linked.dat");Files.createSymbolicLink(link.toPath(),a.toPath().toAbsolutePath());Map<String,File> unsafe=Collections.singletonMap("arr/a.dat",link);
    fail(()->InstallationArchive140.write(new File(root,"unsafe.mpq"),unsafe,GO),"Linked source must be rejected.");
    File hd=new File(root,"hd"),old=new File(hd,"pack-old");old.mkdirs();Files.write(new File(old,"keep").toPath(),new byte[]{7});Hd2SpritePack.select(hd,old,false);
    File game=new File(root,"game"),mpq=new File(game,"mpq");mpq.mkdirs();File existing=new File(mpq,"patch_rt.mpq");Files.write(existing.toPath(),new byte[]{3,4,5});byte[] patch=digest(existing);
    fail(()->RemasteredPack.install(hd,(stage,p)->Files.write(new File(stage,"main_000.anim").toPath(),new byte[]{1}),(i,o,p)->1,d->1,GO,(generation,p)->{
      ContentImportTransaction tx=ContentImportTransaction.begin(game);File out=new File(tx.output(),"mpq");out.mkdirs();Files.write(new File(out,"STARDAT.MPQ").toPath(),new byte[]{8});Files.write(new File(out,"BROODAT.MPQ").toPath(),new byte[]{9});
      return new RemasteredPack.Prepared(){public String summary(){return "fixture";}public void commit()throws IOException{final int[] n={0};tx.commit((from,to)->{if(++n[0]==2)throw new IOException("Injected move failure");Files.move(from.toPath(),to.toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);});}public void close(){tx.close();}};
    }),"Content commit failure must fail graphics publication.");
    check(Hd2SpritePack.current(hd).equals(old)&&!Hd2SpritePack.enabled(hd),"Previous graphics/mode were not restored.");
    check(Arrays.equals(patch,digest(existing)),"Existing patch changed during failed graphics import.");
    check(!new File(mpq,"STARDAT.MPQ").exists()&&!new File(mpq,"BROODAT.MPQ").exists(),"Partially installed core escaped rollback.");
    check(!new File(game,"content-import.pending").exists(),"Journal cleanup failed.");
    check(Objects.requireNonNull(hd.listFiles(f->f.getName().startsWith("pack-"))).length==1,"Failed graphics stage survived rollback.");
    for(int mask=1;mask<7;mask++) {
      File caseRoot=new File(root,"partial-"+mask),data=new File(caseRoot,"game"),cores=new File(data,"mpq"),generation=new File(caseRoot,"generation");
      cores.mkdirs();new File(generation,"classic").mkdirs();String[] names={"STARDAT.MPQ","BROODAT.MPQ","patch_rt.mpq"};
      Map<String,byte[]> saved=new HashMap<>();
      for(int i=0;i<3;i++)if((mask&(1<<i))!=0){byte[]bytes=new byte[32+i];Arrays.fill(bytes,(byte)(11+i));Files.write(new File(cores,names[i]).toPath(),bytes);saved.put(names[i],bytes);}
      try(RemasteredPack.Prepared result=RemasteredClassic140.prepare(generation,data,id->{throw new AssertionError("Partial sets must not start conversion.");},GO)) {
        check(result.summary().contains("not combined"),"Partial set warning missing.");result.commit();
        for(int i=0;i<3;i++)if((mask&(1<<i))==0)check(result.summary().contains(names[i]),"Missing archive not named.");
      }
      for(int i=0;i<3;i++){File file=new File(cores,names[i]);if(saved.containsKey(names[i]))check(Arrays.equals(saved.get(names[i]),Files.readAllBytes(file.toPath())),"Partial original changed.");else check(!file.exists(),"Mixed core archive created.");}
    }
    for(String[] mapping:new String[][]{{"campaign","palcs"},{"expcampaign","palcs"},{"readyt","palrt"},{"readyp","palrp"},{"readyz","palrz"},{"login","palnl"},{"chatroom","palnl"},{"gamesel","palnl"},{"selconn","palnl"}})
      check(ClassicImages140.scenePalette("glue/"+mapping[0]+"/panel.dds").equals(mapping[1]),"Incorrect scene palette: "+mapping[0]);
    byte[] palette=new byte[768];for(int i=1;i<256;i++)palette[i*3+1]=(byte)255;palette[254*3+1]=0;
    byte[] opacity=ClassicImages140.pcx(new ClassicImages140.Pixels(3,1,new int[]{0,0xff000000,0xaa000000}),palette);
    check((opacity[128]&255)==0,"Transparent DDS pixel became opaque.");
    check((opacity[129]&255)==254&&(opacity[130]&255)==254,"Visible black was mapped to transparent palette index0.");
    File animation=new File(old,"classic-webm/portrait/example.webm");animation.getParentFile().mkdirs();Files.write(animation.toPath(),new byte[]{4,7,9});
    RemasteredPack.Result updated=RemasteredPack.install(hd,(stage,p)->Files.write(new File(stage,"main_000.anim").toPath(),new byte[]{1}),(i,o,p)->1,d->1,GO);
    File copied=new File(Hd2SpritePack.current(hd),"classic-webm/portrait/example.webm");check(Arrays.equals(Files.readAllBytes(copied.toPath()),new byte[]{4,7,9}),"Graphics-only update lost classic animations.");
    RemasteredPack.install(hd,(stage,p)->Files.write(new File(stage,"main_000.anim").toPath(),new byte[]{1}),(i,o,p)->1,d->1,GO);
    check(Arrays.equals(Files.readAllBytes(new File(Hd2SpritePack.current(hd),"classic-webm/portrait/example.webm").toPath()),new byte[]{4,7,9}),"Classic animations were deleted with an older generation.");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"scope\":\"deterministic archives, cancellation, link bounds, compound publication rollback\"}");
  }
  public static void main(String[]args)throws Exception{synthetic(new File(args[0]));}
}
