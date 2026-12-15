package org.openbw.androidtest;

import java.io.File;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

public final class GraphicsDiagnostics136Harness {
  static int checks;
  static final long MIB = 1L<<20, GIB=1L<<30;
  static void need(boolean value, String why) { ++checks; if (!value) throw new AssertionError(why); }
  static long[] nativeStats(int profile) {
    long[] n=new long[32]; n[0]=136; n[1]=profile; n[2]=profile==0?0:1;
    n[4]=(profile==0?0:profile==2?256:128)*MIB;
    n[13]=(profile==0?0:profile==2?48:24)*MIB;
    n[16]=(profile==0?0:12)*MIB; n[19]=(profile==0?0:profile==2?256:96)*MIB;
    return n;
  }
  static String formatted(int profile,long[] n) {
    return GraphicsDiagnostics136.format(profile!=0,true,profile,n,RemasteredArt.memoryStats136(),
        Hd2Movie.memoryStats136(),GraphicsMemory133.policyDiagnostics());
  }
  static void reportPolicies() {
    for(int profile=0;profile<=2;++profile) {
      GraphicsMemory133.apply(profile);long[] n=nativeStats(profile);
      String text=formatted(profile,n);
      need(text.contains("selected and applied limits match"),"Correct limits not recognized for "+profile);
      need(text.contains("Applied cache profile: "+GraphicsMemory133.profileName(profile)),"Missing actual profile");
      need(text.contains("tracked caches within limits"),"Empty caches exceed budget");
      for(int key:new int[]{1,4,13,16,19}) {
        long previous=n[key];n[key]++;
        need(formatted(profile,n).contains("MISMATCH"),"Native mismatch not exposed: "+key);
        n[key]=previous;
      }
      n[3]=n[4]+1;
      need(formatted(profile,n).contains("tracked cache exceeds its limit"),"Sprite excess not exposed");
      n[3]=0;
      n[18]=n[19]+MIB;n[21]=MIB;n[31]=n[19];
      need(formatted(profile,n).contains("tracked caches within limits"),"Transient pose charged to LRU cap");
      n[18]=n[21]=n[31]=0;
      String wrongMode=GraphicsDiagnostics136.format(profile==0,false,profile,n,
          RemasteredArt.memoryStats136(),Hd2Movie.memoryStats136(),"fixture");
      need(wrongMode.contains("MISMATCH"),"Selected/applied style mismatch hidden");
    }
    need(GraphicsDiagnostics136.format(true,false,2,null,null,null,"fixture").contains("snapshot unavailable"),"Unavailable data invented health result");
    need(GraphicsMemory133.selectionReason(true,false,8*GIB,4*GIB,512*MIB).contains("low-RAM"),"Low RAM reason");
    need(GraphicsMemory133.selectionReason(false,true,8*GIB,4*GIB,512*MIB).contains("low available"),"Low memory reason");
    need(GraphicsMemory133.selectionReason(false,false,6*GIB-1,4*GIB,512*MIB).contains("Total RAM"),"RAM boundary reason");
    need(GraphicsMemory133.selectionReason(false,false,8*GIB,2*GIB-1,512*MIB).contains("Available RAM"),"Free boundary reason");
    need(GraphicsMemory133.selectionReason(false,false,8*GIB,4*GIB,256*MIB-1).contains("heap limit"),"Heap boundary reason");
    need(GraphicsMemory133.selectionReason(false,false,6*GIB,2*GIB,256*MIB).contains("requirements met"),"Exact boundary reason");
  }
  static void actualOwners() throws Exception {
    GraphicsMemory133.apply(2);RemasteredArt.configure(GraphicsMemory133Harness.root);
    long[] start=RemasteredArt.memoryStats136();
    need(GraphicsMemory133Harness.texture("art0.dds")!=null,"DDS fixture absent");
    long[] miss=RemasteredArt.memoryStats136();
    need(miss[0]==4*MIB&&miss[4]==start[4]+1,"Actual texture miss/accounting mismatch");
    need(GraphicsMemory133Harness.texture("art0.dds")!=null,"Texture reuse failed");
    long[] hit=RemasteredArt.memoryStats136();
    need(hit[0]==miss[0]&&hit[3]==miss[3]+1,"Actual texture reuse/hit counter mismatch");
    for(int i=1;i<25;++i)GraphicsMemory133Harness.texture("art"+i+".dds");
    long[] evicted=RemasteredArt.memoryStats136();
    need(evicted[0]==96*MIB&&evicted[5]>hit[5],"Actual LRU eviction not visible");
    Hd2Movie movie=new Hd2Movie(GraphicsMemory133Harness.clip("diagnostics",3),240,240);
    GraphicsMemory133Harness.ready(movie,0);
    long[] video=Hd2Movie.memoryStats136();
    need(video[0]>0&&video[2]==3,"Actual movie allocations not exposed");
    need(formatted(2,nativeStats(2)).contains("tracked caches within limits"),"Live caches reported bad budget");
    // Hold the codec lock as if nativeOpen is slow: diagnostics must not wait on it.
    Object lock=GraphicsMemory133Harness.field(Hd2Movie.class,"SESSION_LOCK").get(null);
    CountDownLatch held=new CountDownLatch(1),release=new CountDownLatch(1),read=new CountDownLatch(1);
    Thread codec=new Thread(()->{synchronized(lock){held.countDown();try{release.await();}catch(InterruptedException e){throw new RuntimeException(e);}}});
    codec.start();need(held.await(2,TimeUnit.SECONDS),"Codec lock fixture");
    Thread sample=new Thread(()->{Hd2Movie.memoryStats136();read.countDown();});sample.start();
    try{need(read.await(2,TimeUnit.SECONDS),"Diagnostics blocked on decoder lock");}finally{release.countDown();codec.join();sample.join();}
    GraphicsMemory133.trim();GraphicsMemory133Harness.drained();
    need(GraphicsMemory133.policyDiagnostics().contains("Memory/background trim"),"Trim reason absent");
    GraphicsMemory133.apply(0);RemasteredArt.configure(null);movie.close();GraphicsMemory133Harness.drained();
    String empty=formatted(0,nativeStats(0));
    need(empty.contains("tracked HD resources cleared"),"Classic cleanup not confirmed");
    long[] remaining=nativeStats(0);remaining[6]=4096;
    need(formatted(0,remaining).contains("resources remain/draining"),"Classic mapped residue hidden");
    remaining=nativeStats(0);remaining[2]=1;
    need(formatted(0,remaining).contains("resources remain/draining"),"Classic active pack hidden");
  }
  static void workerPublication() throws Exception {
    GraphicsMemory133.apply(2);NativeBridge.snapshot=nativeStats(2);NativeBridge.snapshots=0;
    SurfaceDiagnostics136 surface=new SurfaceDiagnostics136();
    surface.requestDiagnosticsRefresh136();surface.requestDiagnosticsRefresh136();
    need(NativeBridge.snapshots==0&&surface.tasks.size()==1,"UI request sampled native/GPU synchronously");
    need(surface.diagnostics().contains("not available yet")&&NativeBridge.snapshots==0,"UI getter sampled native/GPU");
    final Throwable[] failure={null};
    Thread worker=new Thread(()->{try{NativeBridge.snapshotWorker=Thread.currentThread();surface.tasks.remove(0).run();}catch(Throwable e){failure[0]=e;}});
    worker.start();worker.join();if(failure[0]!=null)throw new AssertionError(failure[0]);
    need(NativeBridge.snapshots==1,"Worker did not sample exactly once");
    String published=surface.diagnostics();
    need(published.contains("Applied cache profile: Expanded")&&published.contains("Snapshot age:"),"Worker did not publish profile/age");
    for(int i=0;i<10;++i)surface.diagnostics();
    need(NativeBridge.snapshots==1,"Published string getter reads live native state");
    surface.requestDiagnosticsRefresh136();
    need(NativeBridge.snapshots==1&&surface.tasks.size()==1,"Refresh was not queued");
    GraphicsMemory133.apply(0);surface.remastered=false;NativeBridge.snapshot=nativeStats(0);
    worker=new Thread(()->{try{NativeBridge.snapshotWorker=Thread.currentThread();surface.tasks.remove(0).run();}catch(Throwable e){failure[0]=e;}});
    worker.start();worker.join();if(failure[0]!=null)throw new AssertionError(failure[0]);
    need(NativeBridge.snapshots==2&&surface.diagnostics().contains("tracked HD resources cleared"),"Paused/no-Surface worker refresh did not publish Classic cleanup");
  }
  public static void main(String[] args)throws Exception {
    GraphicsMemory133Harness.main(args);
    reportPolicies();actualOwners();workerPublication();
    System.out.println("DIAGNOSTICS_RESULT {\"passed\":true,\"diagnosticChecks\":"+checks+",\"retainedMemoryChecks\":"+GraphicsMemory133Harness.checks+"}");
  }
}
