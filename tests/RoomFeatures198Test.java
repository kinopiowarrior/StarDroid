package org.openbw.androidtest;

import java.util.*;
import java.util.concurrent.*;
import java.net.*;
import java.io.*;
import java.security.*;
import java.util.function.BooleanSupplier;

public final class RoomFeatures198Test {
  static int checks;
  static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  static void waitFor(BooleanSupplier good,String why)throws Exception{
    long end=System.currentTimeMillis()+8000;
    while(!good.getAsBoolean()&&System.currentTimeMillis()<end)Thread.sleep(8);
    check(good.getAsBoolean(),why);
  }
  static final class View implements LanRoom198.Listener{
    final CountDownLatch disconnected=new CountDownLatch(1);
    volatile String id="",label="",status="",received="";volatile int joins,lost;
    public void status(String text){status=text;}public void failed(String text){status=text;}
    public void found(String id,String label){this.label=label;this.id=id;}
    public void lost(String id){lost++;this.id="";}
    volatile int peer;
    public void connected(int id,String n){peer=id;joins++;}
    public void received(int id,byte[] b){try{received=RoomProtocol.chat(new String(RoomProtocol.read(b).data,"UTF-8"));}catch(Exception e){throw new AssertionError(e);}}
    public void disconnected(int id){disconnected.countDown();}
  }
  static void transport()throws Exception{
    InetAddress local=InetAddress.getByName("127.0.0.1");
    int port;try(DatagramSocket selector=new DatagramSocket(0,local)){port=selector.getLocalPort();}
    View host=new View(),guest=new View(),wrong=new View();
    ExecutorService main=Executors.newSingleThreadExecutor();
    LanRoom198 h=new LanRoom198(true,local,null,8,port,"Room A","seed-room",main,host);
    LanRoom198 g=new LanRoom198(false,local,null,8,port,"Guest","seed-room",main,guest);
    LanRoom198 w=new LanRoom198(false,local,InetAddress.getByName("127.255.255.255"),8,port,"Guest","wrong",main,wrong);
    try{
      h.lobby("Match map",2,5,true);h.start();g.start();w.start();g.query("127.0.0.1");
      waitFor(()->!guest.id.isEmpty()&&!wrong.id.isEmpty(),"direct and broadcast UDP discovery");
      check(guest.label.contains("Password")&&guest.label.contains("Match map")&&guest.label.contains("2/5")&&!guest.label.contains("seed-room"),"discovery only shows protected flag");
      w.join(wrong.id);waitFor(()->wrong.status.contains("password was not accepted"),"bad proof admission");
      check(host.joins==0,"wrong password reached the lobby");
      g.join(guest.id);waitFor(()->host.joins==1&&guest.joins==1,"password-protected TCP admission");
      byte[] line=RoomProtocol.pack(RoomProtocol.CHAT,1,0,0,"private fixture".getBytes("UTF-8"));
      g.send(0,line);waitFor(()->host.received.equals("private fixture"),"ordered encrypted game packet");
      h.send(host.peer,line);waitFor(()->guest.received.equals("private fixture"),"two-way room stream");
      // Disabling discovery cannot stall the reliable game stream.
      h.accepting=false;g.expire(RoomWire198.now()+LanRoom198.EXPIRY+1);waitFor(()->guest.lost>0,"room expiry");
      guest.received="";h.send(host.peer,line);waitFor(()->guest.received.equals("private fixture"),"discovery loss is independent of game data");
      try{g.query("1.2.3.4");throw new AssertionError("outside LAN");}catch(IOException expected){checks++;}
      byte[] secret=LocalTransport.random(32),nonce=LocalTransport.random(32);
      byte[] proof=RoomWire198.proof(secret,nonce,"guest","seed-room");
      check(!Arrays.equals(proof,RoomWire198.proof(secret,LocalTransport.random(32),"guest","seed-room")),"fresh challenge");
      check(!Arrays.equals(proof,RoomWire198.proof(secret,nonce,"host","seed-room")),"separate directions");
      check(!Arrays.equals(proof,RoomWire198.proof(LocalTransport.random(32),nonce,"guest","seed-room")),"session binding");
      // Send a tiny directed fixture from a test-only responder with a different build.
      try(DatagramSocket impostor=new DatagramSocket(0,local)){
        byte[] advert=h.advert(g.queryId);java.nio.ByteBuffer.wrap(advert).putInt(12,RoomProtocol.BUILD-1);
        impostor.send(new DatagramPacket(advert,advert.length,local,g.discovery.getLocalPort()));
        waitFor(()->guest.label.contains("Incompatible"),"incompatible version label");g.join(guest.id);
        waitFor(()->guest.status.contains("same StarDroid version"),"incompatible join blocked");
      }
    }finally{
      w.close();
      g.close();
      try{
        // The host reader posts its end-of-stream callback on this executor.
        if(!h.links.isEmpty()&&!host.disconnected.await(3,TimeUnit.SECONDS))
          throw new AssertionError("Host did not finish processing guest disconnect");
      }finally{
        h.close();
        main.shutdown();
        if(!main.awaitTermination(3,TimeUnit.SECONDS))throw new AssertionError("Room callbacks did not drain");
      }
    }
    check(h.server.isClosed()&&g.discovery.isClosed()&&h.links.isEmpty(),"dispose closes discovery, listener and links");
    RoomWire198.Admission budget=new RoomWire198.Admission();long t=RoomWire198.now();
    for(int i=0;i<5;i++)check(budget.allow("device",t),"bounded initial attempts");
    check(!budget.allow("device",t)&&budget.allow("other",t)&&budget.allow("device",t+1000),"per-address refill and isolation");
    int allowed=0;for(int i=0;i<40;i++)if(budget.allow("room-device"+i,t+1000))allowed++;
    check(allowed<=24,"global admission work bounded");
    LocalTransport.ReadBudget198 read=new LocalTransport.ReadBudget198(10),another=new LocalTransport.ReadBudget198(10);
    for(int i=0;i<512;i++)check(read.delay(10)==0,"normal records admitted");
    check(read.delay(10)==1000000000L&&another.delay(10)==0&&read.delay(1000000010L)==0,"decrypt work independently bounded per stream");
    System.out.println("PASS 55/56/80/81 admission, expiry and encrypted loopback rooms");
  }
  static void paired() throws Exception {
    ExecutorService peer=Executors.newSingleThreadExecutor();
    try{
      for(int mode=0;mode<4;mode++){
        final String hosted=mode<2?"pair-test":"";
        final String entered=mode==0?"pair-test":mode==2?"":"incorrect";
        Socket[] sockets=LocalTransportTest.sockets();for(Socket sock:sockets)sock.setSoTimeout(2500);
        try{
          Future<LocalTransport.Pair> host=peer.submit(()->RoomWire198.paired(sockets[0].getInputStream(),sockets[0].getOutputStream(),true,"Host",true,hosted));
          if(entered.equals(hosted)){
            LocalTransport.Pair guest=RoomWire198.paired(sockets[1].getInputStream(),sockets[1].getOutputStream(),false,"Guest",true,entered);
            LocalTransport.Pair h=host.get(3,TimeUnit.SECONDS);
            check(h.name.equals("Guest")&&guest.name.equals("Host")&&Arrays.equals(h.secret,guest.secret)&&h.code().equals(guest.code()),"paired Nearby stream derives the same confirmed code and link key");
          }else{
            try{RoomWire198.paired(sockets[1].getInputStream(),sockets[1].getOutputStream(),false,"Guest",true,entered);throw new AssertionError("wrong pair admitted");}catch(IOException e){check(e.getMessage().contains("password"),"Nearby rejected incorrect password");}
            try{host.get(3,TimeUnit.SECONDS);throw new AssertionError("host accepted");}catch(ExecutionException expected){checks++;}
          }
        }finally{for(Socket sock:sockets)sock.close();}
      }
    }finally{peer.shutdownNow();}
  }
  static void integratedLan(boolean fullRoom)throws Exception{integratedLan(fullRoom,false);}
  static void integratedLan(boolean fullRoom,boolean observer)throws Exception{
    ConcurrentLinkedQueue<Runnable> events=new ConcurrentLinkedQueue<>();InetAddress local=InetAddress.getByName("127.0.0.1");
    int port;try(DatagramSocket s=new DatagramSocket(0,local)){port=s.getLocalPort();}
    boolean[] observedAdvert={false};
    RoomMatch[] rooms=new RoomMatch[2];RoomMatchTest.Engine[] engines={new RoomMatchTest.Engine(),new RoomMatchTest.Engine()};
    RoomMatchTest.Clock clock=new RoomMatchTest.Clock();LanRoom198[] links=new LanRoom198[2];
    for(int i=0;i<2;i++){final int side=i;
      rooms[i]=new RoomMatch(i==0,1,"P"+i,engines[i],new RoomMatch.Link(){
        public void send(int id,byte[] b){links[side].send(id,b);}public void drop(int id){links[side].drop(id);}public void close(){}
      },null,clock);
      links[i]=new LanRoom198(i==0,local,null,8,port,"P"+i,"game-password",events::add,new LanRoom198.Listener(){
        public void status(String s){}public void failed(String s){throw new AssertionError(s);}
        public void found(String id,String label){throw new AssertionError("LAN advertisement missing the typed role");}
        public void found(String id,String label,boolean observerOnly){
          check(observerOnly==fullRoom,"Accurate role availability on LAN");
          check(!fullRoom||label.contains("1/1 · Observers only"),"Accurate full player count and observer admission");
          observedAdvert[0]=true;links[side].join(id);
        }public void lost(String id){}
        public void connected(int id,String name){rooms[side].connected(id,name);}
        public void received(int id,byte[] b){rooms[side].receive(id,b);}
        public void disconnected(int id){rooms[side].disconnected(id);}
      });
    }
    try{
      MatchSetup setup=new MatchSetup(true);setup.starts=2;Arrays.fill(setup.controllers,0);setup.controllers[0]=setup.controllers[1]=1;
      if(fullRoom)setup.controllers[1]=2;
      // Even a legacy client may attempt player admission on the observer-only advertisement.
      if(fullRoom)rooms[0].allowObservers204(true);
      if(observer)rooms[1].requestObserver204(true);
      rooms[0].hostSettings(setup,null);byte[] map=new byte[48509];new Random(198).nextBytes(map);rooms[0].hostMap(map,"LAN fixture",true);rooms[0].latency198(8);
      links[0].lobby(rooms[0].mapName,rooms[0].joined(),rooms[0].humans(),rooms[0].acceptingJoins204());
      links[0].start();links[1].start();links[1].query("127.0.0.1");
      boolean started=false;long until=System.currentTimeMillis()+12000;
      while(System.currentTimeMillis()<until){
        for(Runnable e;(e=events.poll())!=null;)e.run();
        if(fullRoom&&!observer&&rooms[1].closed){
          check(rooms[1].status.contains("No open player slot")&&!rooms[0].closed&&rooms[0].joined()==1,"actual encrypted LAN admission reason");
          System.out.println("PASS protected LAN full-room rejection reached the guest before TCP cleanup");return;
        }
        if(!started&&(!fullRoom||observer)&&rooms[0].ready&&(!observer||rooms[0].observerReady204(1))){rooms[0].start();if(!observer)rooms[1].say("/w 1 LAN message");started=true;}
        clock.now+=16;for(RoomMatch room:rooms){room.pulse(false);room.tick(16);check(fullRoom&&!observer||!room.closed,room.status);}
        if(engines[0].frame>=48&&engines[1].frame>=48)break;Thread.sleep(1);
      }
      check(observedAdvert[0],"Verified real discovery response");
      check(!fullRoom||observer,"full LAN room should have rejected the guest");
      check(started&&engines[0].frame>=48&&engines[1].frame>=48,"real discovered room reached gameplay: "+rooms[0].status+" / "+rooms[1].status+" frames "+engines[0].frame+"/"+engines[1].frame);
      for(int f=1;f<=48;f++)check(engines[0].trace.get(f).equals(engines[1].trace.get(f)),"LAN state frame "+f);
      if(observer)check(rooms[1].observing204()&&rooms[1].localSlot==-1&&engines[1].collect==0,"Observer-only encrypted LAN session");
      else check(rooms[0].chat.toString().contains("Whisper from P1: LAN message")&&rooms[1].chat.toString().contains("Whisper delivered to P0"),"LAN private delivery");
    }finally{for(LanRoom198 link:links)link.close();}
    System.out.println("PASS protected LAN UDP discovery to TCP room admission, map transfer, start, private ACK and 48 equal frames");
  }
  static void whisper()throws Exception{
    RoomMatchTest.Network net=new RoomMatchTest.Network(4,null,null);net.lobby();
    net.games[1].say("/w Player 2 私信");RoomMatchTest.Packet request=null;
    for(RoomMatchTest.Packet p:net.queue)if(RoomProtocol.read(p.data).type==RoomProtocol.WHISPER)request=p;
    check(request!=null,"private delivery request");net.schedule(request.from,request.to,request.data);
    net.until(()->net.games[1].chat.toString().contains("Whisper delivered"),1000,"whisper ACK");
    check(Collections.frequency(net.games[2].chat,"Whisper from Player 1: 私信")==1,"one delivery on duplicate request");
    check(!net.games[0].chat.toString().contains("私信")&&!net.games[3].chat.toString().contains("私信"),"no host bystander or third-party copy in room UI");
    net.games[2].say("/r copy");net.until(()->net.games[1].chat.toString().contains("copy"),1000,"private reply");
    net.games[2].say("/w 1 host");net.until(()->net.games[0].chat.toString().contains("Whisper from Player 2: host"),1000,"host recipient");
    net.games[0].say("/reply done");net.until(()->net.games[2].chat.toString().contains("Whisper from Player 0: done"),1000,"host reply");
    int offline=net.games[0].slotOf(2)+1;net.games[0].disconnected(2);net.online[2]=false;net.games[1].say("/w "+offline+" unavailable");
    net.until(()->net.games[1].chat.toString().contains("player unavailable"),1000,"offline feedback");
    check(net.engines[1].mapChat.isEmpty(),"private chat never reached simulation");
    System.out.println("PASS 88 addressed delivery, ACK, reply, duplicates, offline feedback and bystanders");
  }
  static void pairedRejection()throws Exception{pairedFullRoom204(false);}
  static void pairedFullRoom204(boolean observer)throws Exception{
    // Headless counterpart of NativeNearby: secure-pair admission, encrypted Pipe and
    // per-peer Reliable delivery, with the real RoomMatch driving reject and disconnect.
    RoomSocketTest.End[] ends=new RoomSocketTest.End[2];RoomMatch[] games=new RoomMatch[2];
    RoomMatchTest.Engine[] engines={new RoomMatchTest.Engine(),new RoomMatchTest.Engine()};
    for(int i=0;i<2;i++){final int side=i;
      games[i]=new RoomMatch(i==0,1,"P"+i,engines[i],new RoomMatch.Link(){
        public void send(int id,byte[] b){try{ends[side].reliable.send(b,RoomSocketTest.clock.now);}catch(IOException e){throw new RuntimeException(e);}}
        public void drop(int id){ends[side].close();}public void close(){}
      },null,RoomSocketTest.clock);
      ends[i]=new RoomSocketTest.End(i==0,i==0?1:0,games[i]);
    }
    MatchSetup setup=new MatchSetup(true);setup.starts=2;setup.controllers[0]=setup.controllers[1]=1;
    setup.controllers[1]=2;
    games[0].hostSettings(setup,null);games[0].hostMap(new byte[64],"Room",true);
    if(observer){games[0].allowObservers204(true);games[1].requestObserver204(true);}
    ExecutorService worker=Executors.newSingleThreadExecutor();Socket[] sockets=LocalTransportTest.sockets();
    try{
      Future<LocalTransport.Pair> h=worker.submit(()->RoomWire198.paired(sockets[0].getInputStream(),sockets[0].getOutputStream(),true,"Host",true,"matches"));
      LocalTransport.Pair g=RoomWire198.paired(sockets[1].getInputStream(),sockets[1].getOutputStream(),false,"Guest",true,"matches");
      ends[0].attach(0,sockets[0],h.get(4,TimeUnit.SECONDS).secret);ends[1].attach(0,sockets[1],g.secret);
      games[0].connected(1,"Guest");games[1].connected(0,"Host");
      if(observer){
        waitFor(()->{RoomSocketTest.events();return games[0].observerReady204(1);},"paired observer admitted with full player seats");
        games[0].start();boolean handover=false,fallback=false;
        long deadline=System.nanoTime()+TimeUnit.SECONDS.toNanos(8);
        while(System.nanoTime()<deadline && Math.min(engines[0].frame,engines[1].frame)<48){
          RoomSocketTest.events();RoomSocketTest.clock.now+=16;
          for(RoomMatch game:games){game.pulse(false);game.tick(16);check(!game.closed,game.status);}
          if(!handover&&engines[1].frame>=8){
            Socket[] wifi=LocalTransportTest.sockets();byte[] key=LocalTransport.random(32);
            ends[0].attach(1,wifi[0],key);ends[1].attach(1,wifi[1],key);handover=true;
          }
          if(handover&&!fallback&&engines[1].frame>=28){ends[0].drop(1);ends[1].drop(1);fallback=true;}
          Thread.sleep(1);
        }
        check(games[1].observing204()&&engines[1].collect==0&&handover&&fallback,"Read-only observer through Nearby handover and fallback");
        for(int f=1;f<=48;f++)check(engines[0].trace.get(f)!=null&&engines[0].trace.get(f).equals(engines[1].trace.get(f)),"Paired observer frame "+f);
        System.out.println("PASS full-player paired Nearby observer, encrypted lane handover and fallback, 48 identical frames");
        return;
      }
      waitFor(()->{RoomSocketTest.events();return games[1].closed&&ends[0].closed;},"paired link closes after full-room rejection ACK");
      check(games[1].status.contains("No open player slot")&&!games[0].closed&&games[0].joined()==1,"paired guest sees rejection; host stays open");
    }finally{for(RoomSocketTest.End e:ends)e.close();for(Socket s:sockets)s.close();worker.shutdownNow();}
    System.out.println("PASS paired Nearby stream delivered full-room rejection before acknowledging and dropping its link");
  }
  static void queuedRejection()throws Exception{
    // Explicitly model asynchronous writer ownership: dropping a link discards its unflushed records.
    for(boolean sendAck:new boolean[]{true,false}){
      ArrayDeque<byte[]> pending=new ArrayDeque<>();boolean[] dropped={false};
      RoomMatchTest.Clock clock=new RoomMatchTest.Clock();
      RoomMatch host=new RoomMatch(true,1,"Host",new RoomMatchTest.Engine(),new RoomMatch.Link(){
        public void send(int id,byte[] b){pending.add(b);}public void drop(int id){pending.clear();dropped[0]=true;}public void close(){}
      },null,clock);
      MatchSetup setup=new MatchSetup(true);setup.starts=2;setup.controllers[0]=setup.controllers[1]=1;
      setup.controllers[1]=2;
      host.hostSettings(setup,null);host.hostMap(new byte[64],"Room",true);host.connected(1,"Guest");pending.clear();
      byte[] hello=("{\"name\":\"Guest\",\"build\":"+RoomProtocol.BUILD+"}").getBytes("UTF-8");
      host.receive(1,RoomProtocol.pack(RoomProtocol.HELLO,0,0,0,hello));
      check(!dropped[0]&&host.joined()==1&&pending.size()==1,"reject retained in async writer before cleanup");
      RoomProtocol.Message message=RoomProtocol.read(pending.remove());
      check(message.type==RoomProtocol.ADMISSION_REJECT&&new String(message.data,"UTF-8").contains("No open player slot"),"specific rejection delivered");
      if(sendAck)host.receive(1,RoomProtocol.pack(RoomProtocol.ADMISSION_ACK,0,0,0,RoomProtocol.EMPTY));
      else{clock.now=6500;host.pulse(false);}
      check(dropped[0]&&!host.closed&&host.joined()==1,"acknowledged or timed-out join released only its own connection");
    }
  }
  static void roomBudget()throws Exception{
    RoomMatchTest.Network n=new RoomMatchTest.Network(3,null,null);n.lobby();
    for(int i=0;i<24;i++)n.games[0].receive(1,RoomProtocol.pack(RoomProtocol.CHAT,1,0,0,("budget-chat-"+i).getBytes("UTF-8")));
    long admitted=n.games[0].chat.stream().filter(line->line.contains("budget-chat-")).count();
    check(admitted==16,"room work bounded before action handling");
    n.games[0].receive(2,RoomProtocol.pack(RoomProtocol.CHAT,1,0,0,"other peer".getBytes("UTF-8")));
    n.clock.now+=250;n.games[0].receive(1,RoomProtocol.pack(RoomProtocol.CHAT,1,0,0,"refilled".getBytes("UTF-8")));
    check(n.games[0].chat.toString().contains("other peer")&&n.games[0].chat.toString().contains("refilled"),"other peer and refilled request admitted");
  }
  static void drops()throws Exception{
    RoomDrop105Test.Net net=new RoomDrop105Test.Net(4,null,null);net.start();
    int first=net.games[0].slotOf(1),second=net.games[0].slotOf(2);
    net.games[0].disconnected(1);net.games[0].disconnected(2);net.run(80);
    for(int survivor:new int[]{0,3})check(net.engines[survivor].removed[first]==6&&net.engines[survivor].removed[second]==6,"two guests left the same turn");
    RoomDrop105Test.Net frozen=new RoomDrop105Test.Net(4,null,null);frozen.start();frozen.freeze[2]=true;
    frozen.until(()->frozen.games[0].dropSeconds105()>=0,"frozen survivor");int slot=frozen.games[0].slotOf(1);
    frozen.games[0].disconnected(1);frozen.cycles(60);frozen.freeze[2]=false;frozen.run(80);
    for(int survivor:new int[]{0,2,3})check(frozen.engines[survivor].removed[slot]==6,"frozen and live survivors agree");
    RoomDrop105Test.Net gone=new RoomDrop105Test.Net(3,null,null);gone.start();
    gone.until(()->gone.queue.stream().anyMatch(p->p.from==0&&p.to==1&&p.data[5]==RoomProtocol.INPUT),"queued host input");
    for(int i=1;i<3;i++){gone.games[i].disconnected(0);int frame=gone.engines[i].frame;
      for(RoomMatchTest.Packet p:gone.queue)if(p.to==i)gone.games[i].receive(p.from,p.data);
      gone.games[i].tick(1000);check(gone.games[i].closed&&gone.engines[i].frame==frame&&gone.engines[i].stopped.contains("Host disconnected"),"host loss stop");}
    System.out.println("PASS 57 simultaneous departure, frozen survivor and queued final host input");
  }
  static void desync()throws Exception{
    RoomMatchTest.Network net=new RoomMatchTest.Network(3,null,null);net.lobby();net.start();net.runFrames(76);
    net.engines[1].state^=42;
    for(int k=0;k<500&&!net.games[0].closed;k++){try{net.step();}catch(AssertionError stopped){/* step the other peers below */}}
    for(int k=0;k<100;k++){net.clock.now+=16;while(!net.queue.isEmpty()&&net.queue.peek().due<=net.clock.now){
      RoomMatchTest.Packet p=net.queue.remove();net.games[p.to].receive(p.from,p.data);}
      for(RoomMatch g:net.games)g.tick(16);}
    for(RoomMatch g:net.games)check(g.closed,"all mismatched peers stopped");
    String report=net.games[0].diagnostics();check(report.contains("slot "+(net.games[0].slotOf(1)+1)+" (Player 1)")&&report.contains("Local ")&&report.contains("remote ")&&report.contains("Recent frame/hash")&&report.contains("/"),"desync report: "+report);
    System.out.println("PASS 58 three-peer stop, frame, slot, peer, both hashes and bounded history");
  }
  static void latency()throws Exception{
    for(int frames:new int[]{4,8,12}){
      RoomMatchTest.Network n=new RoomMatchTest.Network(3,null,null);n.games[0].latency198(frames);n.lobby();
      for(RoomMatch g:n.games)check(g.turnFrames198()==frames,"negotiated turn length");
      n.start();n.runFrames(70);n.pause[2]=true;for(int k=0;k<100;k++)n.step();
      int at=n.engines[0].frame;for(int k=0;k<50;k++)n.step();check(n.engines[0].frame==at,"preset pause");
      for(RoomMatchTest.Engine e:n.engines)e.pacing=i->24;
      n.pause[2]=false;n.runFrames(70);n.games[0].latency198(frames==4?8:4);
      check(n.games[0].turnFrames198()==frames,"preset locked during play");
    }
    System.out.println("PASS 87 negotiated 4/8/12 frame turns, pause, speed changes and stable peer hashes");
  }
  public static void main(String[] args)throws Exception{transport();paired();integratedLan(false);integratedLan(true);pairedRejection();whisper();roomBudget();queuedRejection();drops();desync();latency();System.out.println("PASS "+checks+" targeted assertions");}
}
