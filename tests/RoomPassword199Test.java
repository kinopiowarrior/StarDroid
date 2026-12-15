package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.function.BooleanSupplier;

public final class RoomPassword199Test {
  static int checks;
  static void check(boolean value,String what){checks++;if(!value)throw new AssertionError(what);}
  static void until(BooleanSupplier condition,String what)throws Exception{
    long end=System.nanoTime()+TimeUnit.SECONDS.toNanos(8);
    while(!condition.getAsBoolean()&&System.nanoTime()<end)Thread.sleep(5);
    check(condition.getAsBoolean(),what);
  }
  static class Peer implements LanRoom198.Listener{
    final CountDownLatch disconnected=new CountDownLatch(1);
    volatile String id="",status="",received="";volatile int connected;
    public void found(String room,String label){id=room;}public void lost(String room){if(id.equals(room))id="";}
    public void status(String text){status=text;}public void failed(String text){status=text;}
    public void connected(int peer,String name){connected++;}
    public void received(int peer,byte[] bytes){try{received=new String(RoomProtocol.read(bytes).data,"UTF-8");}catch(Exception e){throw new AssertionError(e);}}
    public void disconnected(int peer){disconnected.countDown();}
  }
  static class Prompt implements LanRoom198.PasswordPrompt199{
    volatile int count;volatile String id;volatile boolean retry;
    public void request(String id,String title,boolean again){this.id=id;retry=again;count++;}
  }
  static void lan(String hostPassword)throws Exception{
    InetAddress addr=InetAddress.getByName("127.0.0.1");int port;
    try(DatagramSocket selector=new DatagramSocket(0,addr)){port=selector.getLocalPort();}
    ExecutorService ui=Executors.newSingleThreadExecutor();Peer a=new Peer(),b=new Peer();Prompt prompt=new Prompt();
    LanRoom198 host=new LanRoom198(true,addr,null,8,port,"Owner",hostPassword,ui,a);
    LanRoom198 guest=new LanRoom198(false,addr,null,8,port,"Guest","",ui,b);
    try{
      host.start();guest.start();guest.query("127.0.0.1");until(()->!b.id.isEmpty(),"discovery");
      String id=b.id;check(prompt.count==0,"discovery does not prompt");
      // The live handshake owns the decision even when cached room text describes an older open/locked state.
      LanRoom198.Entry old=guest.rooms.get(id);
      guest.rooms.put(id,new LanRoom198.Entry(old.address,old.port,old.build,old.identity,
              hostPassword.isEmpty()?"Stale protected room":"Stale open room",RoomWire198.now()));
      guest.join(id,null,prompt);
      if(!hostPassword.isEmpty()){
        until(()->prompt.count==1,"automatic protected-room prompt");check(!prompt.retry&&id.equals(prompt.id),"prompt bound to selected host");
        check(!guest.connecting.get()&&a.connected==0&&b.connected==0,"cancel leaves no open admission or occupied slot");
        guest.join(id,null,prompt);until(()->prompt.count==2,"cancel then retry without a cached password");
        guest.join(id,"incorrect",prompt);until(()->prompt.count==3,"incorrect password reprompt");check(prompt.retry,"incorrect password feedback");
        guest.join(id,hostPassword,prompt);
      }
      until(()->a.connected==1&&b.connected==1,"encrypted admission");
      check(prompt.count==(hostPassword.isEmpty()?0:3),"open room never prompts; successful proof never reprompts");
      guest.send(0,RoomProtocol.pack(RoomProtocol.CHAT,0,0,0,"map ready".getBytes("UTF-8")));
      until(()->a.received.equals("map ready"),"ordered encrypted room payload");
      guest.rooms.remove(id);guest.join(id,"old-answer",prompt);
      until(()->b.status.contains("no longer available"),"stale selection stops without joining or requesting a password");
      check(prompt.count==(hostPassword.isEmpty()?0:3),"stale host cannot open password UI");
    }finally{
      guest.close();
      try{
        if(!host.links.isEmpty()&&!a.disconnected.await(3,TimeUnit.SECONDS))
          throw new AssertionError("Host did not finish processing guest disconnect");
      }finally{
        host.close();
        ui.shutdown();
        if(!ui.awaitTermination(3,TimeUnit.SECONDS))throw new AssertionError("Room callbacks did not drain");
      }
    }
  }
  static void paired(String hosted,String entered,boolean expectPrompt,boolean retry)throws Exception{
    InetAddress loop=InetAddress.getByName("127.0.0.1");
    try(ServerSocket listener=new ServerSocket(0,1,loop);
        Socket guest=new Socket(loop,listener.getLocalPort());Socket host=listener.accept()){
      host.setSoTimeout(3000);guest.setSoTimeout(3000);
      ExecutorService pool=Executors.newSingleThreadExecutor();
      try{
        Future<LocalTransport.Pair> other=pool.submit(()->RoomWire198.paired(host.getInputStream(),host.getOutputStream(),true,"Host",true,hosted));
        try{
          LocalTransport.Pair local=RoomWire198.paired(guest.getInputStream(),guest.getOutputStream(),false,"Guest",true,entered);
          check(!expectPrompt&&Arrays.equals(local.secret,other.get().secret),"paired password proof and derived key");
          LocalTransport.Codec encoder=new LocalTransport.Codec(local.secret,"guest to host"),decoder=new LocalTransport.Codec(other.get().secret,"guest to host");
          byte[] bytes={1,2,3};
          check(Arrays.equals(bytes,decoder.decode(encoder.encode(new LocalTransport.Frame(LocalTransport.DATA,0,bytes))).data),"authenticated Nearby stream");
        }catch(RoomWire198.PasswordRequest199 e){
          check(expectPrompt&&e.retry==retry,"paired initial and wrong-password prompts");
          try{other.get();throw new AssertionError("host admitted an unanswered/wrong PIN");}
          catch(ExecutionException expected){check(expected.getCause() instanceof RoomWire198.PasswordException,"host can receive another connection");}
        }
      }finally{pool.shutdownNow();}
    }
  }
  public static void main(String[] args)throws Exception{
    lan("");lan("松 star");
    paired("",null,false,false);paired("松 star",null,true,false);paired("松 star","wrong",true,true);paired("松 star","松 star",false,false);
    System.out.println("PASS "+checks+" automatic password, open/locked, stale-host and encrypted LAN/Nearby checks");
  }
}
