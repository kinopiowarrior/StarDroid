package org.openbw.androidtest;

import java.io.*;
import java.lang.reflect.Method;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.TimeUnit;

final class GameLocales149 { static String installedText(String value) { return null; } }

/** Host adapter for the optional patch diagnostic and production CASC conversion. */
final class NativeBridge {
  static String probe;
  static File work;
  static byte[] mapScenario(String path) throws IOException { throw new IOException("Unused map boundary"); }
  static byte[] patchData119(String path) throws IOException {
    File output=File.createTempFile("probe-", ".bin", work);
    File log=File.createTempFile("probe-", ".log", work);
    try {
      Process process=new ProcessBuilder(probe,path,output.getAbsolutePath()).redirectErrorStream(true).redirectOutput(log).start();
      if(!process.waitFor(30,TimeUnit.SECONDS)) { process.destroyForcibly(); throw new IOException("Probe timed out"); }
      return process.exitValue()==0?Files.readAllBytes(output.toPath()):null;
    } catch(InterruptedException interrupted) {
      Thread.currentThread().interrupt(); throw new IOException(interrupted);
    } finally { output.delete();log.delete(); }
  }
}

public final class PatchDiagnosis1910Harness {
  static int checks;
  static void check(boolean value,String description) {
    checks++;if(!value)throw new AssertionError(description);
  }
  static void classify(String name,File file,GameDataPatch118.State expected) {
    GameDataPatch118.Result result=GameDataPatch118.inspectArchive(file);
    check(result.state==expected,name+" was "+result.state+", expected "+expected);
    System.out.println("CLASSIFIED "+name+" "+result.state+" "+result.value());
  }
  public static void main(String[] args) throws Exception {
    if(args[0].equals("convert")) {
      File root=new File(args[1]);
      RemasteredPack.Progress progress=(message,done,total)->true;
      RemasteredClassic140.prepareFiles(root,progress);
      Map<String,File> core=new TreeMap<>(),media=new TreeMap<>();
      Method collect=RemasteredClassic140.class.getDeclaredMethod("collect",File.class,File.class,Map.class,Map.class);
      collect.setAccessible(true);collect.invoke(null,root,root,core,media);
      Method validate=RemasteredClassic140.class.getDeclaredMethod("validateCore",Map.class);
      validate.setAccessible(true);validate.invoke(null,core);
      File target=new File(args[2]);
      InstallationArchive140.write(target,core,progress);
      System.out.println("RESULT {\"passed\":true,\"coreFiles\":"+core.size()+",\"archiveBytes\":"+target.length()+"}");
      return;
    }
    NativeBridge.probe=args[1];NativeBridge.work=new File(args[2]);
    classify("original",new File(args[3]),GameDataPatch118.State.KNOWN);
    classify("converted",new File(args[4]),GameDataPatch118.State.KNOWN);
    File fixture=new File(args[5]);
    classify("source-fixture",fixture,GameDataPatch118.State.TEST_DATA);
    GameDataPatch118.Result fixtureResult=GameDataPatch118.inspectArchive(fixture,archive->{
      throw new AssertionError("Exact developer fixture must be identified before the native probe");
    });
    check(fixtureResult.state==GameDataPatch118.State.TEST_DATA
        && fixtureResult.value().equals("Developer test data — import StarCraft game files"),
        "Exact fixture has actionable status without probing");
    classify("source-stardat-fixture",new File(fixture.getParentFile(),"StarDat.mpq"),GameDataPatch118.State.TEST_DATA);
    classify("source-broodat-fixture",new File(fixture.getParentFile(),"BrooDat.mpq"),GameDataPatch118.State.TEST_DATA);
    File alteredFixture=new File(NativeBridge.work,"altered-fixture.mpq");
    byte[] fixtureBytes=Files.readAllBytes(fixture.toPath());fixtureBytes[fixtureBytes.length-1]^=1;
    Files.write(alteredFixture.toPath(),fixtureBytes);
    classify("modified-source-fixture",alteredFixture,GameDataPatch118.State.INVALID);
    classify("modified-valid",new File(args[6]),GameDataPatch118.State.UNKNOWN);
    classify("empty",new File(args[7]),GameDataPatch118.State.INVALID);
    classify("missing",new File(args[8]),GameDataPatch118.State.MISSING);
    File copy=new File(args[9]);
    Files.copy(new File(args[6]).toPath(),copy.toPath());
    GameDataPatch118.Result changed=GameDataPatch118.inspectArchive(copy,archive->{
      byte[] value=NativeBridge.patchData119(archive.getAbsolutePath());
      try(RandomAccessFile bytes=new RandomAccessFile(archive,"rw")) {
        bytes.seek(bytes.length()-1);int old=bytes.read();bytes.seek(bytes.length()-1);bytes.write(old^1);
      }
      return value;
    });
    check(changed.state==GameDataPatch118.State.CHANGED,"concurrent rewrite must not be classified");
    copy.delete();
    Thread.currentThread().interrupt();
    check(GameDataPatch118.inspectArchive(new File(args[3])).state==GameDataPatch118.State.UNAVAILABLE,"cancelled probe");
    Thread.interrupted();
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+"}");
  }
}
