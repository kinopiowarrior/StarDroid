package org.openbw.androidtest;

import android.content.Context;
import android.net.ConnectivityManager;
import android.net.Network;
import java.io.Closeable;
import java.io.IOException;
import java.net.DatagramSocket;
import java.net.InetSocketAddress;

/** One default-network callback per Internet room; authenticated UDP state survives socket replacement. */
final class InternetNetwork204 implements Closeable {
    static synchronized java.security.KeyPair identity(Context context) throws java.security.GeneralSecurityException,IOException {
        final String alias="StarDroid.room.identity.v1";
        java.security.KeyStore store=java.security.KeyStore.getInstance("AndroidKeyStore");store.load(null);
        if (store.containsAlias(alias)) {
            java.security.cert.Certificate cert=store.getCertificate(alias);
            java.security.Key key=store.getKey(alias,null);
            if(cert==null||!(key instanceof java.security.PrivateKey))throw new java.security.InvalidKeyException("Stored internet identity is unavailable");
            return new java.security.KeyPair(cert.getPublicKey(),(java.security.PrivateKey)key);
        }
        java.security.KeyPairGenerator gen=java.security.KeyPairGenerator.getInstance("EC","AndroidKeyStore");
        gen.initialize(new android.security.keystore.KeyGenParameterSpec.Builder(alias,
            android.security.keystore.KeyProperties.PURPOSE_SIGN|android.security.keystore.KeyProperties.PURPOSE_VERIFY)
            .setAlgorithmParameterSpec(new java.security.spec.ECGenParameterSpec("secp256r1"))
            .setDigests(android.security.keystore.KeyProperties.DIGEST_SHA256).build());
        return gen.generateKeyPair();
    }

    private final ConnectivityManager connectivity;
    private final InternetRoom204 room;
    private final int port;
    private Network current;
    private boolean closed,registered;
    private final ConnectivityManager.NetworkCallback callback=new ConnectivityManager.NetworkCallback(){
        @Override public void onAvailable(Network network){changed(network);}
        @Override public void onLost(Network network){lost(network);}
        @Override public void onLinkPropertiesChanged(Network n,android.net.LinkProperties properties){
            if(n.equals(connectivity.getActiveNetwork()))changed(n);
        }
    };
    InternetNetwork204(Context context,InternetRoom204 room,int port){
        this.connectivity=(ConnectivityManager)context.getSystemService(Context.CONNECTIVITY_SERVICE);
        this.room=room;this.port=port;
    }
    private DatagramSocket socket(Network network)throws IOException {
        DatagramSocket s=new DatagramSocket(null);
        try {
            s.setReuseAddress(true);
            if(network!=null)network.bindSocket(s);
            s.bind(new InetSocketAddress(port));
            return s;
        }catch(IOException|RuntimeException e){s.close();throw e;}
    }
    synchronized void start()throws IOException {
        if(closed||registered)throw new IOException("Internet networking is already active");
        current=connectivity.getActiveNetwork();
        DatagramSocket s=socket(current);
        try{
            room.start(s);
            connectivity.registerDefaultNetworkCallback(callback);
            registered=true;
        }catch(RuntimeException|IOException e){s.close();room.close();throw e;}
    }
    private synchronized void changed(Network network){
        if(closed||network.equals(current))return;
        try {
            room.replaceSocket(socket(network));current=network;
        }catch(IOException|RuntimeException e){
            // A transient bind error may occur before the new network has an address.
            // Its onLinkPropertiesChanged event retries the same Network instance.
            current=null;room.networkLost();
        }
    }
    private synchronized void lost(Network network){
        if(closed||!network.equals(current))return;
        current=null;room.networkLost();
    }
    @Override public synchronized void close(){
        if(closed)return;closed=true;
        if(registered){try{connectivity.unregisterNetworkCallback(callback);}catch(IllegalArgumentException ignored){}}
        room.close();
    }
}
