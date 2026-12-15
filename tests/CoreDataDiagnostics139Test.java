package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.nio.file.attribute.FileTime;
import java.security.MessageDigest;
import java.util.*;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import org.json.*;

final class CoreDataDiagnostics139Test {
  static int checks, scans, combinations, malformed;
  static final String[] NAMES = {"STARDAT.MPQ", "BROODAT.MPQ", "patch_rt.mpq"};
  static void check(boolean value, String why) { checks++; if (!value) throw new AssertionError(why); }
  static JSONObject copy(JSONObject value) { return new JSONObject(value.toString()); }
  static JSONObject entry(JSONObject value, int index) { return value.getJSONArray("files").getJSONObject(index); }
  static String sha(byte[] data) throws Exception {
    StringBuilder result = new StringBuilder();
    for (byte value : MessageDigest.getInstance("SHA-256").digest(data))
      result.append(String.format(Locale.ROOT, "%02x", value & 255));
    return result.toString();
  }
  static JSONObject scan(Path root) throws Exception { scans++; return CoreDataDiagnostics139.scan(root.toFile()); }
  static void invalid(JSONObject manifest, String why) {
    malformed++; check(CoreDataDiagnostics139.read(manifest) == null, "Accepted invalid " + why);
  }
  static void failedScan(Path root, String name) throws Exception {
    boolean failed = false;
    try { scan(root); } catch (IOException error) {
      failed = true;
      check(error.getMessage().contains(name), "Scan failure does not name expected file");
      check(!error.getMessage().contains(root.toString()), "Scan failure exposed local path");
    }
    check(failed, "Unavailable core file accepted");
  }

  public static void main(String[] args) throws Exception {
    Path root = Paths.get(args[0]); Files.createDirectories(root);
    byte[][] originals = new byte[3][];
    for (int i = 0; i < 3; i++) {
      originals[i] = new byte[]{'a','b','c'};
      if (i != 2) { originals[i] = new byte[131089 + i * 177]; new Random(139 + i).nextBytes(originals[i]); }
      Files.write(root.resolve(NAMES[i]), originals[i]);
    }
    JSONObject baseline = scan(root);
    check(baseline.getInt("version") == 1, "Manifest version");
    check(baseline.getJSONArray("files").length() == 3, "Wrong archive count");
    for (int i = 0; i < 3; i++) {
      JSONObject value = entry(baseline, i);
      check(value.getString("name").equals(NAMES[i]), "Wrong canonical name");
      check(value.getLong("size") == originals[i].length, "Wrong byte count");
      check(value.getString("sha256").equals(sha(originals[i])), "Streaming SHA-256 differs");
    }
    check(entry(baseline,2).getString("sha256").equals("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"), "Known abc SHA-256");
    // Optional HD assets, unrelated files and filesystem locations do not participate.
    Files.createDirectories(root.resolve("hd2")); Files.write(root.resolve("hd2/extra.bin"), new byte[]{8,4,2});
    check(scan(root).toString().equals(baseline.toString()), "HD files changed core manifest");
    Path other = root.resolve("other"); Files.createDirectories(other);
    for (int i = 0; i < 3; i++) Files.write(other.resolve(NAMES[i]), originals[i]);
    check(scan(other).toString().equals(baseline.toString()), "Location changed fingerprint");
    // Every combination of byte changes, including equal-size and restored-mtime edits.
    for (int mask = 1; mask < 8; mask++) {
      combinations++;
      for (int i = 0; i < 3; i++) {
        Path file = root.resolve(NAMES[i]); FileTime time = Files.getLastModifiedTime(file);
        byte[] data = originals[i].clone();
        if ((mask & (1 << i)) != 0) data[data.length / 2] ^= 1;
        Files.write(file,data); Files.setLastModifiedTime(file,time);
      }
      JSONObject changed = scan(root);
      String message = CoreDataDiagnostics139.mismatch(baseline,changed);
      check(message.equals(CoreDataDiagnostics139.mismatch(changed,baseline)), "Mismatch message assigns blame to one peer");
      for (int i = 0; i < 3; i++) {
        check(message.contains(NAMES[i]) == ((mask & (1 << i)) != 0), "Wrong differing filename list");
        check(entry(changed,i).getLong("size") == originals[i].length, "Same-size fixture changed size");
      }
      check(message.length() < 1024, "File error exceeds network limit");
    }
    for (int i = 0; i < 3; i++) Files.write(root.resolve(NAMES[i]), originals[i]);
    Files.write(root.resolve(NAMES[0]),new byte[]{9},StandardOpenOption.APPEND);
    check(CoreDataDiagnostics139.mismatch(baseline,scan(root)).contains(NAMES[0]), "Appended content not found");
    Files.write(root.resolve(NAMES[0]),originals[0]);
    JSONObject copied = CoreDataDiagnostics139.read(baseline);
    check(copied != null && copied != baseline, "Not a defensive copy");
    entry(baseline,0).put("sha256",sha(new byte[]{4}));
    check(!entry(copied,0).getString("sha256").equals(entry(baseline,0).getString("sha256")), "Nested entry aliases input");
    baseline=scan(root);
    JSONObject reversed=new JSONObject().put("version",1).put("files",new JSONArray()
        .put(entry(baseline,2)).put(entry(baseline,1)).put(entry(baseline,0)));
    JSONObject ordered=CoreDataDiagnostics139.read(reversed);
    check(ordered!=null&&ordered.toString().equals(baseline.toString()), "Reordered legitimate manifest rejected");
    check(CoreDataDiagnostics139.mismatch(baseline,ordered).contains("could not isolate"), "Aggregate failure incorrectly says identical files pass");
    for (Object value : new Object[]{0,2,"1",1.0,JSONObject.NULL}) {
      JSONObject bad=copy(baseline);bad.put("version",value);invalid(bad,"version");
    }
    JSONObject bad=copy(baseline);bad.put("extra","ignored?");invalid(bad,"extra top-level field");
    bad=copy(baseline);bad.remove("files");invalid(bad,"missing file list");
    bad=copy(baseline);bad.put("files",new JSONArray());invalid(bad,"empty file list");
    bad=copy(baseline);bad.getJSONArray("files").put(entry(baseline,0));invalid(bad,"extra file");
    bad=copy(baseline);bad.getJSONArray("files").put(1,entry(bad,0));invalid(bad,"duplicate file");
    for (String name : new String[]{"../STARDAT.MPQ","/private/path", "StarDat.mpq", "hd2/asset", "", "STARDAT.MPQ\nOther.mpq"}) {
      bad=copy(baseline);entry(bad,0).put("name",name);invalid(bad,"filename");
    }
    for (Object size : new Object[]{-1,8589934593L,"123",1.5,JSONObject.NULL}) {
      bad=copy(baseline);entry(bad,0).put("size",size);invalid(bad,"size");
    }
    for (long size : new long[]{0,8589934592L}) {
      JSONObject edge=copy(baseline);entry(edge,0).put("size",size);
      check(CoreDataDiagnostics139.read(edge)!=null,"Valid size boundary rejected");
    }
    for (Object hash : new Object[]{"",entry(baseline,0).getString("sha256").toUpperCase(Locale.ROOT),"x"+entry(baseline,0).getString("sha256"),5,JSONObject.NULL}) {
      bad=copy(baseline);entry(bad,0).put("sha256",hash);invalid(bad,"hash");
    }
    bad=copy(baseline);entry(bad,0).put("path","/private");invalid(bad,"extra entry field");
    invalid(null,"null manifest");
    for(JSONObject absent:new JSONObject[]{null,new JSONObject()}) {
      check(CoreDataDiagnostics139.mismatch(absent,baseline).contains("Core game files differ"),"Missing local details fallback");
      check(CoreDataDiagnostics139.mismatch(baseline,absent).contains("Core game files differ"),"Legacy remote fallback");
      check(CoreDataDiagnostics139.format(absent).contains("unavailable"),"Missing diagnostics fallback");
    }
    String text=CoreDataDiagnostics139.format(baseline);
    for(int i=0;i<3;i++) {
      check(text.contains(NAMES[i]),"Diagnostic name missing");
      check(text.contains(entry(baseline,i).getString("sha256")),"Full diagnostic SHA missing");
      check(text.contains(originals[i].length+" bytes"),"Diagnostic byte count missing");
    }
    check(!text.contains(root.toString())&&!text.contains("extra.bin"),"Diagnostic leaked path or unrelated asset");
    for(int i=0;i<3;i++) {
      Path file=root.resolve(NAMES[i]);Files.delete(file);failedScan(root,NAMES[i]);
      Files.createDirectory(file);failedScan(root,NAMES[i]);Files.delete(file);Files.write(file,originals[i]);
    }
    // Keep modifying one large file during streaming. A partial or mixed
    // snapshot must never be advertised as a stable archive fingerprint.
    Path changing=root.resolve(NAMES[0]);
    try(RandomAccessFile file=new RandomAccessFile(changing.toFile(),"rw")){file.setLength(64L*1024*1024);}
    AtomicBoolean stop=new AtomicBoolean();AtomicInteger writes=new AtomicInteger();
    Thread writer=new Thread(()->{
      try(RandomAccessFile file=new RandomAccessFile(changing.toFile(),"rw")) {
        while(!stop.get()) {
          int sequence=writes.get()+1;file.seek(0);file.write(sequence&255);
          Files.setLastModifiedTime(changing,FileTime.fromMillis(1600000000000L+sequence));
          writes.incrementAndGet();
        }
      }catch(Exception error){throw new AssertionError(error);}
    },"core-fingerprint-mutation");
    writer.start();while(writes.get()==0)Thread.yield();
    boolean rejected=false;
    try { scan(root); }catch(IOException expected) {
      rejected=true;check(expected.getMessage().contains(NAMES[0]),"Changing-file failure omitted filename");
    }finally {stop.set(true);writer.join();Files.write(changing,originals[0]);}
    check(writes.get()>1,"Concurrent mutation did not run");
    check(rejected,"Changing file produced a stable fingerprint");
    check(CoreDataDiagnostics139.errorText(null).equals("Multiplayer connection failed"),"Null error fallback");
    check(CoreDataDiagnostics139.errorText("\u0000\t\n ").equals("Multiplayer connection failed"),"Blank error fallback");
    check(CoreDataDiagnostics139.errorText("First\r\nSecond\rThird\u0000\t!").equals("First\nSecond\nThird!"),"Error control cleanup");
    StringBuilder longText=new StringBuilder();for(int i=0;i<1023;i++)longText.append('a');
    String bounded=CoreDataDiagnostics139.errorText(longText+"\ud83d\ude00end");
    check(bounded.length()==1023,"Error split a surrogate pair at limit");
    longText.append('a').append('b');check(CoreDataDiagnostics139.errorText(longText.toString()).length()==1024,"Error limit incorrect");
    check(CoreDataDiagnostics139.errorText("x\ud800y\udc00z").equals("xyz"),"Unpaired surrogates retained");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"scans\":"+scans+",\"changedFileCombinations\":"+combinations+",\"concurrentChangeRejected\":true,\"malformedManifests\":"+malformed+"}");
  }
}
