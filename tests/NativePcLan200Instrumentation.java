package org.openbw.androidtest;

import android.app.Activity;
import android.app.Instrumentation;
import android.content.Context;
import android.net.ConnectivityManager;
import android.net.Network;
import android.os.Bundle;
import java.io.File;
import java.net.InetAddress;
import java.util.Arrays;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/** Opt-in isolated-device test. The separately launched host replays the original Windows trace.
 * The installed app produces every local turn through JNI; the host checks each against Windows. */
public final class NativePcLan200Instrumentation extends Instrumentation implements ScrLanClient200.Listener {
    private final CountDownLatch ended = new CountDownLatch(1);
    private Bundle args;
    private ScrLanClient200 client;
    private String endReason = "";
    private int applied, sent;
    private File map;
    private volatile boolean bound;
    @Override public void onCreate(Bundle args) { super.onCreate(args); this.args=args; start(); }
    private static void require(boolean value,String message) {
        if (!value) throw new IllegalStateException(message);
    }
    @Override public void onStart() {
        Bundle result=new Bundle();
        int code=Activity.RESULT_CANCELED;
        try {
            Context context=getTargetContext();
            File files=context.getFilesDir();
            File core=new File(args.getString("core",new File(files,"mpq").getPath()));
            map=new File(args.getString("map",new File(files,"pc-lan-test/Bottleneck.scm").getPath()));
            String[] names={"STARDAT.MPQ","BROODAT.MPQ","patch_rt.mpq"};
            for (int slot=0;slot<names.length;slot++) {
                File input=new File(core,names[slot]);
                if (!input.isFile()) input=new File(core,names[slot].toUpperCase(java.util.Locale.ROOT));
                require(input.isFile() && input.length()>0,"Missing game input "+names[slot]);
                NativeBridge.open(slot,input.getPath());
            }
            ConnectivityManager manager=(ConnectivityManager)context.getSystemService(Context.CONNECTIVITY_SERVICE);
            Network network=manager.getActiveNetwork();
            require(network!=null,"The Android guest has no active network");
            client=new ScrLanClient200(InetAddress.getByName(args.getString("host","10.0.2.2")),
                    Integer.parseInt(args.getString("port","37612")),"StarDroidTest",map,this);
            client.start(socket -> { network.bindSocket(socket); bound=true; });
            require(ended.await(110,TimeUnit.SECONDS),"Timed out waiting for PC host");
            require(bound && applied==35 && sent>=34,"PC client ended after "+applied+" frames and "+sent+" sends: "+endReason);
            result.putString("result","PASS Network.bindSocket, live JNI, 34 original Windows game turns plus warmup");
            result.putInt("applied",applied);
            result.putInt("sent",sent);
            code=Activity.RESULT_OK;
        } catch(Throwable e) {
            result.putString("error",android.util.Log.getStackTraceString(e));
        } finally {
            if (client!=null) client.close();
            if (ended.getCount()==0) { NativeBridge.endGame(); NativeBridge.close(); }
            finish(code,result);
        }
    }
    @Override public void status(String text) { android.util.Log.i("StarDroidPcTest",text); }
    @Override public void prepare(File file,int local,int[] races,long seed) {
        require(file.equals(map) && local==1 && Arrays.equals(races,new int[]{0,1}) && seed==0x6abcbee2L,"PC fixture setup differs");
        int[] dims=NativeBridge.scrInit200(file.getPath(),local,races,seed);
        require(Arrays.equals(dims,new int[]{128,128}),"Native PC map dimensions differ");
    }
    @Override public byte[] localTurn(int update) {
        require(update==Math.max(1,sent),"Invalid update cadence");
        sent++;
        return NativeBridge.scrLocalTurn200(update,0x45);
    }
    @Override public void turns(int sequence,byte[] host,byte[] own) {
        require(sequence==321+applied,"PC turn skipped");
        NativeBridge.scrApplyTurn200(sequence,host,own);
        if (++applied==35) client.close();
    }
    @Override public void ended(String reason) {endReason=reason;ended.countDown();}
}
