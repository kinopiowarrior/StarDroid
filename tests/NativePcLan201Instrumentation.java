package org.openbw.androidtest;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Context;
import android.net.ConnectivityManager;
import android.net.Network;
import android.os.Bundle;
import java.io.File;
import java.net.InetAddress;
import java.nio.file.Files;
import java.util.Arrays;
import java.util.LinkedHashSet;
import java.util.Set;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/** Exercise the packaged 201 client and engine against an independently running SC4J-SCR four-slot host. */
public final class NativePcLan201Instrumentation extends Instrumentation implements ScrLanClient200.Listener {
    private final CountDownLatch done=new CountDownLatch(1), ended=new CountDownLatch(1);
    private Bundle args;
    private ScrLanClient200 client;
    private int target, mode, rate, speed, local=-1, applies, sends, lastFrame, requiredRace;
    private String endReason="", roster="";
    private boolean bound,ordered,missing;
    private int width,height,imports;
    private boolean social,rosterSeen,localReady,requestedPause,requestedResume;
    private final Set<Integer> countdown=new LinkedHashSet<>();
    private final Set<String> lobbyChat=new LinkedHashSet<>(),gameChat=new LinkedHashSet<>();
    private int pauses,resumes,pauseStarted,frozenExchanges;
    private String pausedUnits;
    @Override public void onCreate(Bundle options){super.onCreate(options);args=options;start();}
    private static void require(boolean condition,String message){if(!condition)throw new IllegalStateException(message);}
    private int param(String key,int fallback){return Integer.parseInt(args.getString(key,String.valueOf(fallback)));}
    @Override public void onStart(){
        Bundle output=new Bundle();int status=Activity.RESULT_CANCELED;
        try{
            Context context=getTargetContext();
            File root=context.getFilesDir(),core=new File(args.getString("core",new File(root,"mpq").getPath()));
            File map=new File(args.getString("map",new File(root,"pc-lan-test/Opposing.scm").getPath()));
            String[] names={"STARDAT.MPQ","BROODAT.MPQ","patch_rt.mpq"};
            for(int i=0;i<3;i++){
                File archive=new File(core,names[i]);
                if(!archive.isFile())archive=new File(core,names[i].toUpperCase(java.util.Locale.ROOT));
                require(archive.isFile(),"Missing core "+names[i]);NativeBridge.open(i,archive.getPath());
            }
            speed=param("speed",6);rate=param("rate",24);target=param("frames",48);
            requiredRace=param("race",-1);
            String type=args.getString("mode","melee");
            mode=type.equals("melee")?2:type.equals("ffa")?3:type.equals("tvb")?15:0;
            require(mode!=0 && target>0,"Invalid test mode");
            ConnectivityManager manager=(ConnectivityManager)context.getSystemService(Context.CONNECTIVITY_SERVICE);
            Network network=manager.getActiveNetwork();require(network!=null,"Missing active Android network");
            InetAddress host=InetAddress.getByName(args.getString("host","10.0.2.2"));
            int port=param("port",37613);
            missing=Boolean.parseBoolean(args.getString("missing","false"));
            social=Boolean.parseBoolean(args.getString("social202","false"));
            String record=args.getString("announcement","");
            if(!record.isEmpty()){
                byte[] wire=Files.readAllBytes(new File(record).toPath());
                RemasteredMdns200 browser=new RemasteredMdns200();
                browser.receive(wire,wire.length,host,0);
                require(browser.rooms(0).size()==1,"Missing live host discovery record");
                RemasteredMdns200.Room room=browser.rooms(0).values().iterator().next();
                require(room.limit==4 && room.players==1 && room.port==port && ScrRoomMap200.supported(room),"Wrong four-slot advertisement");
                ScrMapTransfer201.Installer installer=(staged,name)->{
                    NativeMaps.Validator validator=NativeMapCatalog113.validator(f->NativeBridge.mapScenario(f.getPath()));
                    validator.check(staged);
                    File imported=NativeMaps.install(new NativeMaps.Staged(staged,"Opposing.scm"),root,true);
                    validator.installed(imported);imports++;
                    return imported;
                };
                client=new ScrLanClient200(room,"Android201",missing?null:map,context.getCacheDir(),installer,this);
            }else{
                require(!missing,"A discovery announcement is required for a missing-map test");
                client=new ScrLanClient200(host,port,"Android201",map,this);
                client.configureRoom(mode==15?13:mode-1,param("subtype",1),speed,rate);
            }
            if(requiredRace>=0)client.chooseRace201(requiredRace);
            client.start(socket->{network.bindSocket(socket);bound=true;});
            require(done.await(110,TimeUnit.SECONDS),"PC test timed out: "+endReason);
            require(lastFrame>=target && bound && applies>0 && sends>0 && ordered && imports==(missing?1:0),"PC game ended: "+endReason+" at frame "+lastFrame);
            if(social){
                require(rosterSeen && localReady && countdown.contains(5) && countdown.contains(0),"Missing verified lobby state "+countdown);
                require(lobbyChat.contains("Desktop lobby ✓") && lobbyChat.contains("Android lobby ✓"),"Missing lobby chat "+lobbyChat);
                require(gameChat.containsAll(Arrays.asList("Desktop paused 1","Desktop paused 2","Android paused 1","Android paused 2")),"Missing game chat "+gameChat);
                require(pauses==2 && resumes==2 && frozenExchanges>=16,"Missing paused or resumed turns");
                output.putString("lobbyCountdown",countdown.toString());output.putString("lobbyChat",lobbyChat.toString());
                output.putString("gameChat",gameChat.toString());output.putInt("pauses",pauses);output.putInt("resumes",resumes);
                output.putInt("pausedProviderTurns",frozenExchanges);output.putBoolean("verifiedLiveRoster",rosterSeen&&localReady);
            }
            // Give the other peer time to receive the final queued game turns before disconnecting.
            ended.await(700,TimeUnit.MILLISECONDS);
            output.putString("result","PASS four-slot PC room, real Android UDP and native lockstep");
            output.putString("roster",roster);output.putInt("local",local);output.putInt("frames",lastFrame);
            output.putInt("sent",sends);output.putInt("applied",applies);output.putInt("mode",mode);output.putInt("turnRate",rate);
            output.putInt("verifiedImports",imports);output.putBoolean("workerOrders",ordered);
            status=Activity.RESULT_OK;
        }catch(Throwable e){output.putString("error",android.util.Log.getStackTraceString(e));}
        finally{
            if(client!=null){client.close();try{ended.await(2,TimeUnit.SECONDS);}catch(InterruptedException interrupted){Thread.currentThread().interrupt();}}
            if(ended.getCount()==0){NativeBridge.endGame();NativeBridge.close();}
            finish(status,output);
        }
    }
    @Override public void status(String phase){android.util.Log.i("StarDroidPcTest",phase);}
    @Override public void lobby202(ScrLanPeer200.LobbyView view){
        if(!social)return;
        if(view.countdownSeconds>=0)countdown.add(view.countdownSeconds);
        if(view.localSlot<0)return;
        ScrLanPeer200.LobbySeat me=view.seats[view.localSlot];
        require(view.seats.length==8 && me.peer==view.localPeer && me.local && me.name.equals("Android201"),"Missing real Android player");
        localReady|=me.mapReady && me.downloadPercent==100;
        int occupied=0,open=0;
        boolean host=false;
        for(ScrLanPeer200.LobbySeat seat:view.seats){
            if(seat.type==2)occupied++;
            if(seat.type==6)open++;
            if(seat.host && !seat.local && seat.name.equals("Desktop201"))host=true;
        }
        rosterSeen|=occupied==2 && open==2 && host;
    }
    @Override public void chat202(int peer,String name,String text){
        if(!social)return;
        lobbyChat.add(text);
        if(peer==0 && text.equals("Desktop lobby ✓"))require(client.sendChat202("Android lobby ✓"),"Could not send lobby reply");
    }
    @Override public void gameChat202(int slot,String name,String text,boolean whisper){
        if(!social)return;
        require(!whisper,"Unexpected whisper in public chat case");
        gameChat.add(text);
        if(text.startsWith("Desktop paused ")){
            require(name.equals("Desktop201") && slot!=local,"Wrong game chat sender");
            require(client.sendChat202(text.replace("Desktop","Android")),"Could not chat during pause");
        }
    }
    @Override public void prepare201(File map,int own,int[] peers,int[] races,int[] controllers,int[] teams,int[] colors,
                                     int actualMode,int actualSpeed,int actualRate,long seed){
        require(actualMode==mode && speed==actualSpeed && rate==actualRate && peers.length==2 && peers[1]==own,"Incorrect game setup");
        require(controllers[own]==1 && races[own]>=0 && races[own]<3 && (requiredRace<0 || requiredRace==7 || requiredRace==races[own]),"Unresolved race/control");
        int[] dimensions=NativeBridge.scrInit201(map.getPath(),own,peers,races,controllers,teams,colors,mode,speed,rate,seed);
        require(dimensions!=null && dimensions.length==3 && dimensions[0]>0 && dimensions[1]>0 && dimensions[2]==races[own],"Wrong engine setup");
        width=dimensions[0]*32;height=dimensions[1]*32;
        NativeBridge.resize(640,480,1);
        local=own;roster=Arrays.toString(peers)+"/"+Arrays.toString(races)+"/"+Arrays.toString(teams);
    }
    private static void click(int button,int x,int y) {
        NativeBridge.command(0,x,y,0,0);
        NativeBridge.command(1,1,button,x,y);NativeBridge.command(1,0,button,x,y);
        NativeBridge.frame(null,0,android.os.SystemClock.uptimeMillis());
    }
    private void orderWorker() {
        String[] units=NativeBridge.text(10).split("\n");
        for(String line:units) {
            String[] row=line.split("\t");
            if(row.length<5 || Integer.parseInt(row[2])!=local)continue;
            String name=row[1];
            if(!name.contains("Probe") && !name.contains("Drone") && !name.contains("SCV"))continue;
            int x=Integer.parseInt(row[3]),y=Integer.parseInt(row[4]);
            int left=Math.max(0,Math.min(width-640,x-300)),top=Math.max(0,Math.min(height-480,y-170));
            NativeBridge.command(3,-65536,-65536,0,0);NativeBridge.command(3,left,top,0,0);
            click(1,x-left,y-top);
            // Pick open ground inside the visible map so a nearby mineral or another worker cannot turn this into a target order.
            int toX=-1,toY=-1;
            for(int sy=72;sy<=300 && toX<0;sy+=38)for(int sx=72;sx<=568 && toX<0;sx+=44){
                boolean clear=true;
                for(String candidate:units){
                    String[] object=candidate.split("\t");if(object.length<5)continue;
                    int dx=left+sx-Integer.parseInt(object[3]),dy=top+sy-Integer.parseInt(object[4]);
                    if(dx*dx+dy*dy<96*96){clear=false;break;}
                }
                if(clear){toX=sx;toY=sy;}
            }
            require(toX>=0,"Could not locate an open move target in the starting viewport");
            click(3,toX,toY);
            return;
        }
        throw new IllegalStateException("No local worker in the starting army.");
    }
    @Override public byte[] localTurn(int update){
        if(social && update>=630 && !requestedPause){NativeBridge.command(43,1,0,0,0);requestedPause=true;}
        if(social && pauses==2 && resumes==1 && sends-pauseStarted>=17 && !requestedResume){
            NativeBridge.command(43,0,0,0,0);requestedResume=true;
        }
        if(update==18)orderWorker();
        byte[] stream=NativeBridge.scrLocalTurn200(update,0);
        if(update==18){
            int count=stream.length>=9 && stream[7]==0x63 ? stream[8]&255 : 0;
            int next=9+count*4;
            require(count>0 && next+8<stream.length && stream[next]==0x60 && stream[next+5]==0 && stream[next+6]==0
                    && stream[next+7]==0 && stream[next+8]==0,"The Android mouse clicks did not produce a selection and ground-move order.");
            ordered=true;
        }
        sends++;return stream;
    }
    @Override public void turns201(int sequence,byte[][] streams){
        NativeBridge.scrApplyTurn201(sequence,streams);applies++;
        lastFrame=NativeBridge.value(8,0);
        if(social){
            if(NativeBridge.value(54,0)!=0){
                String world=NativeBridge.text(10)+"\n"+NativeBridge.text(1);
                if(pausedUnits==null){pausedUnits=world;pauseStarted=sends;pauses++;}
                else{require(pausedUnits.equals(world),"Units or resources changed during pause");frozenExchanges++;}
            }else if(pausedUnits!=null){
                require(sends-pauseStarted>=8,"Pause ended in fewer than eight turns");
                pausedUnits=null;resumes++;
            }
        }
        if(lastFrame>=target)done.countDown();
    }
    @Override public void ended(String reason){endReason=reason;ended.countDown();done.countDown();}
}
