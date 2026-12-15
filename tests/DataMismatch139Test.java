package org.openbw.androidtest;

import java.io.*;
import java.lang.reflect.*;
import java.util.*;
import org.json.*;

/** Actual current and delivered 1.7.6 match classes on an ordered transport. */
public final class DataMismatch139Test {
  static int checks,scenarios;
  static final String[] FILES={"STARDAT.MPQ","BROODAT.MPQ","patch_rt.mpq"};
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static JSONObject manifest(int changed)throws Exception{
    JSONArray files=new JSONArray();
    for(int i=0;i<3;i++)files.put(new JSONObject().put("name",FILES[i]).put("size",100+i).put("sha256",String.format("%064x",10+i+(i==changed?100:0))));
    return new JSONObject().put("version",1).put("files",files);
  }
  static final class Engine implements InvocationHandler {
    JSONObject core;long asset=9876,state=1234,stateDelta;int frames,starts;String failure="";boolean scanFails;
    Engine()throws Exception{core=manifest(-1);}
    public Object invoke(Object proxy,Method method,Object[] args)throws Exception{
      switch(method.getName()){
        case "prepare":state=1234;frames=0;return new long[]{asset,state+stateDelta};
        case "coreData139":if(scanFails)throw new IOException("Diagnostic scan unavailable");return core;
        case "hash":return state+stateDelta;
        case "collect":return new byte[0];
        case "step":state=state*17+frames++;return null;
        case "apply":return null;
        case "snapshot":return new byte[40];
        case "restore":state=4567;return null;
        case "started":starts++;return null;
        case "stopped":failure=(String)args[0];return null;
        case "gamePaused":return false;
        case "dropWaitSeconds":return -1;
        case "dropClock105":return 0L;
        case "frameMs":return 0;
        default:return null;
      }
    }
  }
  static Object proxy(Class<?> type,InvocationHandler handler){return Proxy.newProxyInstance(type.getClassLoader(),new Class<?>[]{type},handler);}
  static final class Packet{final int from,to;final byte[] bytes;Packet(int f,int t,byte[] b){from=f;to=t;bytes=b;}}
  interface Filter{byte[] filter(Packet packet)throws Exception;}
  static final class Endpoint {
    final Engine engine=new Engine();final Object match;final boolean room;final int id;
    Endpoint(final Network net,int i,boolean legacy)throws Exception{
      id=i;room=net.room;
      Class<?> cls=Class.forName("org.openbw.androidtest."+(legacy?"Legacy":"")+(room?"RoomMatch":"NearbyMatch")+(legacy?"139":""));
      Constructor<?> ctor=null;for(Constructor<?> c:cls.getDeclaredConstructors())if(c.getParameterTypes().length==(room?7:5))ctor=c;
      if(ctor==null)throw new AssertionError("Match constructor missing");
      Class<?>[] types=ctor.getParameterTypes();
      Object e=proxy(types[3],engine),link=proxy(types[4],(p,m,a)->{if(m.getName().equals("send")){int to=room?(Integer)a[0]:1-id;byte[] b=(byte[])a[room?1:0];net.queue.add(new Packet(id,to,b));}return null;});
      ctor.setAccessible(true);
      if(room)match=ctor.newInstance(i==0,1,"Player "+i,e,link,null,proxy(types[6],(p,m,a)->net.now));
      else match=ctor.newInstance(i==0,1,"Player "+i,e,link);
    }
    Object call(String name,Object... args)throws Exception{
      for(Method m:match.getClass().getDeclaredMethods())if(m.getName().equals(name)&&m.getParameterTypes().length==args.length){
        m.setAccessible(true);try{return m.invoke(match,args);}catch(InvocationTargetException e){if(e.getCause() instanceof Exception)throw(Exception)e.getCause();throw e;}
      }throw new AssertionError("Missing "+name);
    }
    Object field(String name)throws Exception{Field f=match.getClass().getDeclaredField(name);f.setAccessible(true);return f.get(match);}
    boolean flag(String name)throws Exception{return(Boolean)field(name);}
    String failure(){return engine.failure;}
  }
  static final class Network {
    final boolean room;final Endpoint[] ends;final ArrayDeque<Packet>queue=new ArrayDeque<>();long now;Filter filter=p->p.bytes;boolean filtered;
    Network(boolean r,boolean... legacy)throws Exception{room=r;ends=new Endpoint[legacy.length];for(int i=0;i<ends.length;i++)ends[i]=new Endpoint(this,i,legacy[i]);scenarios++;}
    void connect(boolean restored)throws Exception{
      MatchSetup setup=new MatchSetup(true);setup.starts=8;Arrays.fill(setup.controllers,0);for(int i=0;i<ends.length;i++)setup.controllers[i]=1;
      byte[] save=null;
      if(restored){byte[][]commands=new byte[8][];Arrays.fill(commands,new byte[0]);save=room?new RoomSnapshot(new byte[40],commands,0).encode():new MatchSnapshot(new byte[40],new byte[0],new byte[0]).encode();}
      if(room||restored)ends[0].call("hostSettings",setup,save);
      byte[] map=new byte[70001];new Random(139).nextBytes(map);ends[0].call("hostMap",map,"Data check",true);
      if(room)for(int i=1;i<ends.length;i++){ends[0].call("connected",i,"Player "+i);ends[i].call("connected",0,"Player 0");}
      else for(Endpoint e:ends)e.call("connected");
      drain();
    }
    void drain()throws Exception{int n=0;while(!queue.isEmpty()){Packet p=queue.remove();byte[] b=filter.filter(p);if(b!=null){if(room)ends[p.to].call("receive",p.from,b);else ends[p.to].call("receive",b);}if(++n>10000)throw new AssertionError("Unbounded packet loop");}}
    void ready()throws Exception{connect(false);for(Endpoint e:ends)check(e.flag("ready")&&!e.flag("closed"),"Ready "+room+" "+e.id+": "+e.failure());}
    void started()throws Exception{
      ends[0].call("start");drain();
      for(int i=0;i<400;i++){now+=20;for(Endpoint e:ends){e.call("pulse",false);e.call("tick",20);}drain();if(ends[0].engine.frames>=8)break;}
      for(Endpoint e:ends)check(e.engine.starts==1&&!e.flag("closed"),"Mixed version start "+room+" player="+e.id+" starts="+e.engine.starts+" frames="+e.engine.frames+" status="+e.field("status")+": "+e.failure());
    }
    void rejected(String text)throws Exception{for(Endpoint e:ends)check(e.flag("closed")&&e.failure().contains(text),"Expected "+text+" at "+e.id+", got "+e.failure());}
  }
  static void run(boolean room)throws Exception{
    for(int file=0;file<3;file++){
      Network n=new Network(room,false,false);n.ends[1].engine.asset++;n.ends[1].engine.core=manifest(file);n.connect(false);n.rejected("Different game files: "+FILES[file]);
      for(Endpoint e:n.ends){check(e.failure().contains("\nImport the same copy"),"Full multiline explanation");for(int other=0;other<3;other++)if(other!=file)check(!e.failure().contains(FILES[other]),"Only differing file named");}
    }
    Network advisory=new Network(room,false,false);advisory.ends[1].engine.core=manifest(2);advisory.ready();
    Network equalMetadata=new Network(room,false,false);equalMetadata.ends[1].engine.asset++;equalMetadata.connect(false);equalMetadata.rejected("checksum differs");
    for(int invalid=0;invalid<3;invalid++)for(boolean differs:new boolean[]{false,true}){
      Network n=new Network(room,false,false);Engine e=n.ends[1].engine;
      if(invalid==0)e.core=null;if(invalid==1)e.core=new JSONObject().put("version",1).put("files",new JSONArray());if(invalid==2)e.scanFails=true;
      if(differs){e.asset++;n.connect(false);n.rejected("Core game files differ");}else n.ready();
    }
    Network initial=new Network(room,false,false);initial.ends[1].engine.stateDelta=1;initial.connect(false);initial.rejected("starting game state differs");
    Network restored=new Network(room,false,false);restored.ends[1].engine.stateDelta=1;restored.connect(true);restored.rejected("restored game state differs");
    Network malformed=new Network(room,false,false);
    malformed.filter=p->{
      if(p.from==1&&!malformed.filtered){
        if(room){RoomProtocol.Message m=RoomProtocol.read(p.bytes);if(m.type==RoomProtocol.MAP_READY){malformed.filtered=true;return RoomProtocol.pack(m.type,m.epoch,m.number,m.hash,new byte[15]);}}
        else{NearbyProtocol.Message m=NearbyProtocol.parse(p.bytes);if(m.type==NearbyProtocol.READY){malformed.filtered=true;return NearbyProtocol.pack(m.type,m.number,m.hash,new byte[7]);}}
      }return p.bytes;
    };
    malformed.connect(false);check(malformed.filtered,"Mutated real readiness");malformed.rejected("Unexpected map readiness");
    Network transfer=new Network(room,false,false);
    transfer.filter=p->{if(p.from==0&&!transfer.filtered){int type=room?RoomProtocol.read(p.bytes).type:NearbyProtocol.parse(p.bytes).type;if(type==(room?RoomProtocol.MAP_CHUNK:NearbyProtocol.CHUNK)){transfer.filtered=true;byte[] b=p.bytes.clone();b[b.length-1]^=1;return b;}}return p.bytes;};
    transfer.connect(false);check(transfer.filtered,"Mutated actual map transfer");
    check(transfer.ends[1].flag("closed")&&transfer.ends[1].failure().contains("checksum"),"Corrupt transfer identified by receiver");
    check(((String)transfer.ends[0].call("diagnostics")).contains("checksum"),"Transfer failure retained by sender");
    Network longError=new Network(room,false,false);longError.ready();String message="Different game files: STARDAT.MPQ, BROODAT.MPQ, patch_rt.mpq.\n";for(int i=0;i<40;i++)message+="Details remain readable. ";longError.ends[0].call("fail",message);longError.drain();
    String bounded=CoreDataDiagnostics139.errorText(message);check(bounded.length()==1024,"Bounded error size");for(Endpoint e:longError.ends)check(e.failure().contains(bounded),"Full bounded message reaches device "+e.id);
    for(boolean oldHost:new boolean[]{false,true}){
      Network match=new Network(room,oldHost,!oldHost);match.ready();match.started();
      Network mismatch=new Network(room,oldHost,!oldHost);mismatch.ends[1].engine.asset++;mismatch.ends[1].engine.core=manifest(2);mismatch.connect(false);for(Endpoint e:mismatch.ends)check(e.flag("closed")&&e.engine.starts==0,"Legacy/new mismatch rejected both directions");
    }
  }
  public static void main(String[]args)throws Exception{
    check(RoomProtocol.BUILD==87&&NearbyProtocol.BUILD==137,"Existing simulation protocol versions retained");run(true);run(false);
    Network multi=new Network(true,false,false,false);multi.ends[2].engine.asset++;multi.ends[2].engine.core=manifest(2);multi.connect(false);
    check(!multi.ends[0].flag("closed")&&!multi.ends[1].flag("closed")&&multi.ends[2].flag("closed"),"Only incompatible player removed");
    String chat=multi.ends[0].field("chat").toString(),diagnostics=(String)multi.ends[0].call("diagnostics");
    check(chat.contains("Player 2: Different game files: patch_rt.mpq"),"Host sees offending peer and file in lobby");
    check(diagnostics.contains("Player 2: Different game files: patch_rt.mpq"),"Host retains exact mismatch in diagnostics");
    System.out.println("RESULT "+new JSONObject().put("checks",checks).put("scenarios",scenarios).put("legacyBaseline","delivered 1.7.6 match classes").put("roomProtocol",87).put("nearbyProtocol",137));
  }
}
