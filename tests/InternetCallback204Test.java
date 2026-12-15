package org.openbw.androidtest;

import android.content.Context;
import android.net.*;
import java.net.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.function.BooleanSupplier;

/** Executes the production callback wrapper with a controllable ConnectivityManager and real bound UDP sockets. */
public final class InternetCallback204Test {
    static void until(BooleanSupplier condition,String label)throws Exception {
        long end=System.nanoTime()+TimeUnit.SECONDS.toNanos(3);
        while(System.nanoTime()<end){if(condition.getAsBoolean())return;Thread.sleep(5);}
        throw new AssertionError(label);
    }
    public static void main(String[] args)throws Exception{
        Context ctx=new Context();
        Network wifi=new Network(),cell=new Network(),unready=new Network();
        ConnectivityManager cm=(ConnectivityManager)ctx.getSystemService(Context.CONNECTIVITY_SERVICE);cm.active=wifi;
        final List<String> errors=new ArrayList<>();
        LanRoom198.Listener events=new LanRoom198.Listener(){
            public void status(String text){}
            public void found(String id,String n){}
            public void lost(String id){}
            public void connected(int peer,String name){}
            public void received(int peer,byte[] bytes){}
            public void disconnected(int peer){}
            public void failed(String why){errors.add(why);}
        };
        InternetRoom204 wire=new InternetRoom204(true,"host","",RoomWire198.identity(),Runnable::run,events,null);
        InternetNetwork204 lifecycle=new InternetNetwork204(ctx,wire,0);
        try{
            lifecycle.start();int first=wire.localAddress().getPort();
            check(cm.callback!=null&&wifi.binds==1,"initial binding/default callback");
            cm.callback.onAvailable(wifi);check(wifi.binds==1,"duplicated default Network");
            cm.active=cell;cm.callback.onAvailable(cell);
            until(()->cell.binds==1&&wire.localAddress()!=null&&wire.localAddress().getPort()!=first,"new default");
            int second=wire.localAddress().getPort();
            cm.callback.onLost(wifi);Thread.sleep(60);
            check(wire.localAddress().getPort()==second,"late loss discarded current socket");
            cm.callback.onLost(cell);cm.active=null;until(()->wire.localAddress()==null,"offline window");
            unready.fail=true;cm.active=unready;cm.callback.onAvailable(unready);
            check(unready.binds==1,"new network attempted");
            unready.fail=false;cm.callback.onLinkPropertiesChanged(unready,new LinkProperties());
            until(()->wire.localAddress()!=null&&unready.binds==2,"link properties did not recover transient bind failure");
            check(errors.isEmpty(),"lifecycle ended session");
        }finally{lifecycle.close();}
        check(cm.callback==null&&cm.unregisters==1,"unregistered");
        lifecycle.close();check(cm.unregisters==1,"double unregister");
        System.out.println("PASS Android network adapter: first bind, duplicate callback, Wi-Fi to cellular, out-of-order loss, offline, bind retry, recovery, teardown");
    }
    static void check(boolean passed,String why){if(!passed)throw new AssertionError(why);}
}
