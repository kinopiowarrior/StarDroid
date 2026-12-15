package org.openbw.androidtest;

import android.content.Context;
import java.io.*;
import java.net.*;
import java.security.*;
import java.util.*;
import java.util.concurrent.Executor;

/** Uses exactly the same game callbacks and roster as other StarDroid connections. */
final class InternetNearby204 implements Closeable {
    final InternetRoom204 room;
    private final Directory204 directory;
    private final InternetRoutes204 routes;
    private final InternetNetwork204 network;
    private final String player;
    private final boolean hosting,locked,hasSeeds;
    private final LanRoom198.Listener listener;
    private final Executor callbacks;
    private volatile boolean closed;
    private String map;
    private int seats=-1,capacity;
    private boolean open;
    InternetNearby204(Context context,boolean hosting,String player,String password,Executor callbacks,LanRoom198.Listener events)throws Exception{
        this.player=player;this.hosting=hosting;this.locked=!password.isEmpty();this.callbacks=callbacks;listener=events;
        InternetSettings204 settings=InternetSettings204.read(context);
        KeyPair key=InternetNetwork204.identity(context);
        List<InetSocketAddress> seeds=settings.seeds();hasSeeds=!seeds.isEmpty();
        directory=new Directory204(key,RoomProtocol.BUILD,seeds,hosting,hosting,new Directory204.Events(){
            public void found(String id,String label){found(id,label,false);}
            public void found(String id,String label,boolean observerOnly){if(!hosting)event(()->listener.found(id,label,observerOnly));}
            public void lost(String id){if(!hosting)event(()->listener.lost(id));}
            public void interest(byte[] guest,List<InetSocketAddress> candidates){hostInterest(guest,candidates);}
        });
        routes=new InternetRoutes204(directory,settings.relay(),settings.credential);
        room=new InternetRoom204(hosting,player,password,key,callbacks,events,routes);
        network=new InternetNetwork204(context,room,hosting?Directory204.PORT:0);
    }
    void start()throws IOException{network.start();}
    String initialStatus(){
        if(hosting)return "Hosting Internet room on UDP "+Directory204.PORT;
        return hasSeeds?"Looking for Internet rooms":"Choose Internet → Network setup to enter a friend or seed address.";
    }
    private void event(Runnable r){callbacks.execute(()->{if(!closed)r.run();});}
    private void hostInterest(byte[] guest,List<InetSocketAddress> candidates){
        if(hosting&&!closed)routes.target(directory.fingerprint(),guest,candidates,Collections.emptyMap());
    }
    synchronized void lobby(String name,int seats,int capacity,boolean accepting){
        if(!hosting||closed||Objects.equals(name,map)&&this.seats==seats&&this.capacity==capacity&&open==accepting)return;
        map=name;this.seats=seats;this.capacity=capacity;open=accepting;
        room.lobby(name,seats,capacity,accepting);
        room.post(()->directory.lobby(player,name,seats,capacity,accepting,locked));
    }
    void join(String id,String secret,LanRoom198.PasswordPrompt199 prompt){
        room.post(()->{
            Directory204.Ad ad=directory.find(id);
            if(ad==null||ad.candidates.isEmpty()){event(()->listener.status("Internet room is no longer reachable. Search again."));return;}
            if(ad.protectedRoom&&secret==null){event(()->prompt.request(id,ad.title,false));return;}
            try{
                routes.target(ad.id,ad.id,ad.candidates,ad.helpers);
                directory.joinInterest(ad);
                room.join(ad.candidates.get(0),ad.id,secret,prompt,id,ad.title);
            }catch(IOException e){event(()->listener.status(e.getMessage()));}
        });
    }
    void refresh(){room.post(directory::refresh);}
    @Override public void close(){closed=true;network.close();}
}
