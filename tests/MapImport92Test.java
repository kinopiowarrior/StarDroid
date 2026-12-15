package org.openbw.androidtest;

import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;

/** Exact process-wide state and worker; no Activity is required to finish an import. */
final class MapImport92Test {
  static int checks;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static MapImportTask.Source bytes(String name,byte[] data){return new MapImportTask.Source(){public String name(){return name;}public InputStream open(){return new ByteArrayInputStream(data);}};}
  static MapImportTask.Source broken(String name,IOException error){return new MapImportTask.Source(){public String name(){return name;}public InputStream open()throws IOException{throw error;}};}
  static long begin(boolean multi){long ticket=MapImportState.begin(multi,true);check(ticket>0,"Import ticket not created");return ticket;}
  static GameDataOperation.Lease lease(){GameDataOperation.Lease lease=GameDataOperation.begin("Importing maps…");check(lease!=null,"Operation lease not acquired");return lease;}
  static void end(long ticket){check(MapImportState.dismiss(ticket),"Terminal popup cannot close");check(MapImportState.snapshot()==null,"Dismissed import retains modal state");check(!GameDataOperation.busy(),"Finished worker retains mutation lease");}
  static void run()throws Exception {
    Path temp=Files.createTempDirectory("stardroid-map-worker92-");
    File cache=Files.createDirectory(temp.resolve("cache")).toFile();
    File files=Files.createDirectory(temp.resolve("files")).toFile();
    try {
      check(MapImportState.snapshot()==null,"Initial import state is not empty");
      long ticket=begin(true);GameDataOperation.Lease owner=lease();
      MapImportState.Snapshot initial=MapImportState.snapshot();
      check(initial.running&&initial.multiplayer&&initial.expansion,"Origin setup settings lost");
      check(MapImportState.begin(false,false)==0,"Concurrent import accepted");
      check(!MapImportState.dismiss(ticket),"Running import can be dismissed");
      MapImportState.update(ticket,"Reading 1 / 2");MapImportState.Snapshot reading=MapImportState.snapshot();
      check(reading.revision>initial.revision&&reading.message.equals("Reading 1 / 2"),"Progress revision/message missing");
      check(initial.message.equals("Reading selected maps..."),"Immutable old snapshot changed");
      MapImportState.update(ticket+1,"Wrong import");check(MapImportState.snapshot()==reading,"Unrelated ticket changed status");

      NativeMaps.Imported result=new NativeMaps.Imported();result.accepted=2;result.rejected=1;result.failure="Malformed scenario";
      result.first=new File(files,"first.scx");result.collection=new ArrayList<>(Arrays.asList(null,result.first));
      MapImportState.finish(ticket,result,"",1);MapImportState.Snapshot done=MapImportState.snapshot();GameDataOperation.finish(owner,done.message);
      check(!done.running&&done.accepted==2&&done.rejected==1&&done.sourceFailures==1,"Terminal counts lost");
      check(done.message.contains("2 maps imported.")&&done.message.contains("1 map could not")&&done.message.contains("1 selected file")&&done.message.contains("Malformed scenario"),"Partial completion details missing");
      result.collection.clear();check(done.collection.size()==2,"Published collection aliases worker's mutable list");
      try{done.collection.add(new File("bad"));throw new AssertionError("Published collection is mutable");}catch(UnsupportedOperationException expected){checks++;}
      MapImportState.update(ticket,"Reading map data forever");MapImportState.finish(ticket,null,"Late error",9);
      check(MapImportState.snapshot()==done,"Late progress/completion overwrites terminal result");
      check(!MapImportState.dismiss(ticket+1),"Other ticket dismissed result");end(ticket);

      ticket=begin(false);owner=lease();
      Map<String,byte[]> entries=new LinkedHashMap<>();entries.put("One.scx",new byte[]{1,20});entries.put("Invalid.scx",new byte[]{0,20});entries.put("Two.scm",new byte[]{1,21});
      MapImportTask.run(ticket,owner,Arrays.asList(broken("Unavailable.zip",new IOException()),bytes("Pack.zip",MapFiles92Test.zip(entries))),cache,files,MapFiles92Test.validator);
      done=MapImportState.snapshot();
      check(!GameDataOperation.busy()&&!done.running,"Worker completion depends on an Activity/UI callback");
      check(done.accepted==2&&done.rejected==1&&done.sourceFailures==1,"Worker partial counts wrong");
      check(done.message.contains("Unavailable.zip: IOException"),"Null-message provider failure has no fallback");
      check(done.collection.size()==3&&done.first!=null&&done.first.isFile(),"Successful maps not available at terminal state");
      check(cache.list().length==0,"Worker partial failure leaked staged files");
      check(GameDataOperation.message().equals(done.message),"Shared operation status still says reading maps");end(ticket);

      ticket=begin(false);owner=lease();
      MapImportTask.run(ticket,owner,Arrays.asList(broken("Missing.scx",new IOException("Provider unavailable"))),cache,files,MapFiles92Test.validator);
      done=MapImportState.snapshot();check(!done.running&&done.accepted==0&&done.sourceFailures==1,"All-source failure never terminates");
      check(done.message.contains("No maps were imported.")&&done.message.contains("Provider unavailable"),"All-source failure shown as successful import");end(ticket);

      ticket=begin(false);owner=lease();
      MapImportTask.run(ticket,owner,Collections.emptyList(),cache,files,MapFiles92Test.validator);
      done=MapImportState.snapshot();check(!done.running&&done.message.contains("No map files were selected"),"Empty selection leaves stale progress");end(ticket);

      ticket=begin(false);owner=lease();
      MapImportTask.run(ticket,owner,Arrays.asList(bytes("Bad.scx",new byte[]{0})),cache,files,MapFiles92Test.validator);
      done=MapImportState.snapshot();check(!done.running&&done.accepted==0&&done.rejected==1&&done.message.contains("Invalid scenario"),"All-validator failure not reported");end(ticket);

      ticket=begin(false);owner=lease();
      MapImportTask.Source nullSource=new MapImportTask.Source(){public String name(){return "Null.scx";}public InputStream open(){return null;}};
      MapImportTask.run(ticket,owner,Arrays.asList(nullSource),cache,files,MapFiles92Test.validator);
      done=MapImportState.snapshot();check(done.sourceFailures==1&&done.message.contains("Cannot read Null.scx"),"Null provider stream accepted");end(ticket);

      // A new Activity can read the same status while the original callback target is absent.
      final CountDownLatch validatorEntered=new CountDownLatch(1),releaseValidator=new CountDownLatch(1);
      final long asyncTicket=begin(true);final GameDataOperation.Lease asyncLease=lease();
      AtomicReference<Throwable> unexpected=new AtomicReference<>();
      Thread worker=new Thread(()->{try{MapImportTask.run(asyncTicket,asyncLease,Arrays.asList(bytes("Delayed.scx",new byte[]{1,44})),cache,files,map->{validatorEntered.countDown();if(!releaseValidator.await(10,TimeUnit.SECONDS))throw new IOException("Test release timeout");MapFiles92Test.validator.check(map);});}catch(Throwable t){unexpected.set(t);}});
      worker.start();check(validatorEntered.await(10,TimeUnit.SECONDS),"Worker never reached validator");
      MapImportState.Snapshot recreatedActivity=MapImportState.snapshot();
      check(recreatedActivity.id==asyncTicket&&recreatedActivity.running&&recreatedActivity.multiplayer,"Recreated Activity cannot reconnect to current import");
      check(recreatedActivity.message.contains("Checking and importing")&&GameDataOperation.busy(),"Current worker stage is not visible");
      releaseValidator.countDown();worker.join(10000);check(!worker.isAlive()&&unexpected.get()==null,"Worker did not finish independently");
      MapImportState.Snapshot completedAfterDestroy=MapImportState.snapshot();
      check(!completedAfterDestroy.running&&completedAfterDestroy.accepted==1&&!GameDataOperation.busy(),"Destroyed Activity leaves a permanent busy operation");
      check(recreatedActivity.running,"Old immutable snapshot mutated after worker completion");
      MapImportState.update(asyncTicket,"Late queued reading update");check(MapImportState.snapshot()==completedAfterDestroy,"Queued reading update overwrites completion");end(asyncTicket);

      // Real byte progress is observable without reporting a fabricated total percentage.
      byte[] large=new byte[3*1024*1024+17];large[0]=1;
      List<Long> bytesRead=new ArrayList<>();List<Integer> mapsFound=new ArrayList<>();
      List<NativeMaps.Staged> largeStage=NativeMaps.stage(new ByteArrayInputStream(large),"Large.scx",cache,(n,m)->{bytesRead.add(n);mapsFound.add(m);});
      check(bytesRead.size()>=3&&bytesRead.get(bytesRead.size()-1)==large.length,"Large map does not report final byte progress");
      long last=-1;for(long n:bytesRead){check(n>=last&&n<=large.length,"Read progress is decreasing or exceeds input");last=n;}
      for(int count:mapsFound)check(count==1,"Single-map read progress count is wrong");
      for(NativeMaps.Staged staged:largeStage)staged.file.delete();
      check(cache.list().length==0,"Final worker fixtures leaked temporary maps");
      System.out.println("PASS "+checks+" import worker/state checks: immutable snapshots, monotonic tickets, late progress, partial/all failure, real byte progress, destroyed/recreated Activity independence and lease release");
    } finally {
      MapImportState.Snapshot remaining=MapImportState.snapshot();
      if(remaining!=null&&!remaining.running)MapImportState.dismiss(remaining.id);
      try(java.util.stream.Stream<Path> paths=Files.walk(temp)){paths.sorted(Comparator.reverseOrder()).forEach(p->{try{Files.delete(p);}catch(IOException e){throw new UncheckedIOException(e);}});}
    }
  }
  public static void main(String[] args)throws Exception{MapFiles92Test.run();run();}
}
