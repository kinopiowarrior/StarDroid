package org.openbw.androidtest;
import android.content.Context;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;

public final class AppDiagnostics159Test {
  private static int checks;
  private static void check(boolean b,String why){++checks;if(!b)throw new AssertionError(why);}
  public static void main(String[]args)throws Exception {
    Context context=new Context(new File(args[0]));
    Thread.setDefaultUncaughtExceptionHandler((t,e)->{});
    AppDiagnostics.install(context);
    String detail=new String(new char[55000]).replace('\0','x')+"newest-event159";
    AppDiagnostics.details159(detail);
    AppDiagnostics.recordFailure("Test159",new IllegalStateException("actual-failure159"));
    String saved=new String(Files.readAllBytes(new File(context.getFilesDir(),"last-failure.txt").toPath()),StandardCharsets.UTF_8);
    check(saved.length()<=ExitReport.LIMIT,"history cannot grow crash report limit");
    check(saved.contains("actual-failure159")&&saved.contains("AppDiagnostics159Test.main"),"exception and stack retained");
    check(saved.contains("newest-event159"),"newest diagnostic tail retained");
    check(saved.indexOf("actual-failure159")<saved.indexOf("Recent diagnostic snapshot"),"stack precedes optional evidence");
    check(AppDiagnostics.summary(context).contains(detail),"copy summary includes complete bounded history");
    AppDiagnostics.details159(new String(new char[200000]).replace('\0','y'));
    check(AppDiagnostics.summary(context).length()<85000,"defensive input limit retained");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+"}");
  }
}
