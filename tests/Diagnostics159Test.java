package org.openbw.androidtest;
public final class Diagnostics159Test {
  private static int checks;
  private static void check(boolean b,String why){++checks;if(!b)throw new AssertionError(why);}
  private static int count(String s,String q){int n=0,at=0;while((at=s.indexOf(q,at))>=0){++n;at+=q.length();}return n;}
  public static void main(String[]args)throws Exception {
    check(!Diagnostics159.enabled(),"off by default");
    Diagnostics159.frame(1,100000000L,50000000L,true);
    check(!Diagnostics159.report().contains("frame_hitch"),"off records nothing");
    Diagnostics159.setEnabled(true);
    long now=System.nanoTime();
    for(int i=0;i<100;i++)Diagnostics159.frameAt(i,100000000L,50000000L,now+i*1000000000L);
    String report=Diagnostics159.report();
    if(args.length>0)java.nio.file.Files.write(java.nio.file.Paths.get(args[0]),report.getBytes(java.nio.charset.StandardCharsets.UTF_8));
    check(count(report,"frame_hitch")==64,"ring bounded");
    check(report.contains("overwritten: 36"),"overwrites counted");
    check(report.contains("\"frame\":99,")&&!report.contains("\"frame\":0,"),"newest retained");
    Diagnostics159.setEnabled(false);check(Diagnostics159.report().contains("\"frame\":99,"),"stop preserves history");
    Diagnostics159.setEnabled(true);
    Diagnostics159.frame(5,100000000L,50000000L,false);
    check(!Diagnostics159.report().contains("frame_hitch"),"menus and loading excluded");
    Diagnostics159.frameAt(6,100000000L,50000000L,now);
    for(int i=0;i<99;i++)Diagnostics159.frameAt(7,110000000L,55000000L,now+i+1);
    report=Diagnostics159.report();
    check(count(report,"frame_hitch")==1&&report.contains("rate-limited: 99"),"rate cap");
    check(report.contains("110000/55000 us"),"maximum retained when throttled");
    Diagnostics159.frameAt(-1,100000000L,50000000L,now);
    Diagnostics159.frameAt(1,-1,0,now);
    Diagnostics159.frameAt(1,100,101,now);
    check(Diagnostics159.report().contains("Frames sampled: 100;"),"invalid timing excluded");
    Diagnostics159.nativeReport(new String(new char[200000]).replace('\0','x'));
    check(Diagnostics159.report().length()<60000&&Diagnostics159.report().contains("history truncated"),"bridge defensively bounded");
    Thread a=new Thread(()->{for(int i=0;i<10000;i++)Diagnostics159.frame(i,90000000L,50000000L,true);});
    Thread b=new Thread(()->{for(int i=0;i<1000;i++){Diagnostics159.setEnabled((i&1)!=0);Diagnostics159.nativeReport("test");Diagnostics159.report();}});
    a.start();b.start();a.join();b.join();check(Diagnostics159.report().length()<60000,"concurrent capture/toggle/report bounded");
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+"}");
  }
}
