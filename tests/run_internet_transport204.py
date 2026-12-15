#!/usr/bin/env python3
"""Exercise reliable Internet rooms through the real app transport. Framework callbacks are controlled on the host."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[1]
STUBS={
'android/content/Context': '''package android.content;
public class Context {public static final String CONNECTIVITY_SERVICE="connectivity"; private final android.net.ConnectivityManager cm=new android.net.ConnectivityManager();
public Object getSystemService(String what){return cm;}}''',
'android/net/Network': '''package android.net;
public class Network {public int binds;public boolean fail;
public void bindSocket(java.net.DatagramSocket s)throws java.io.IOException{binds++;if(fail)throw new java.io.IOException("not ready");}}''',
'android/net/ConnectivityManager': '''package android.net;
public class ConnectivityManager {public Network active;public NetworkCallback callback;public int unregisters;
public Network getActiveNetwork(){return active;} public void registerDefaultNetworkCallback(NetworkCallback c){callback=c;}
public void unregisterNetworkCallback(NetworkCallback c){if(c!=callback)throw new IllegalStateException();callback=null;unregisters++;}
public static class NetworkCallback {public void onAvailable(Network n){}public void onLost(Network n){}public void onLinkPropertiesChanged(Network n,LinkProperties p){}}}''',
'android/net/LinkProperties':'package android.net; public class LinkProperties {}',
'android/security/keystore/KeyProperties': '''package android.security.keystore;
public class KeyProperties {public static final int PURPOSE_SIGN=4,PURPOSE_VERIFY=8;public static final String DIGEST_SHA256="SHA-256";}''',
'android/security/keystore/KeyGenParameterSpec': '''package android.security.keystore;
public class KeyGenParameterSpec implements java.security.spec.AlgorithmParameterSpec {public static class Builder{
public Builder(String alias,int purposes){} public Builder setAlgorithmParameterSpec(java.security.spec.AlgorithmParameterSpec x){return this;}
public Builder setDigests(String... args){return this;} public KeyGenParameterSpec build(){return new KeyGenParameterSpec();}}}'''
}
def main():
    p=argparse.ArgumentParser()
    p.add_argument('--jdk',required=True,type=Path)
    p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/json-20240303.jar')
    p.add_argument('--android-jar',type=Path,help='Also compile unmodified sources against the Android SDK')
    p.add_argument('--report',type=Path)
    a=p.parse_args(); javac=a.jdk/'bin/javac'; java=a.jdk/'bin/java'
    src=ROOT/'app/src/main/java'; tests=ROOT/'tests'
    with tempfile.TemporaryDirectory() as temp:
        t=Path(temp); classes=t/'classes';classes.mkdir()
        files=[]
        for k,v in STUBS.items():
            f=t/(k+'.java');f.parent.mkdir(parents=True,exist_ok=True);f.write_text(v);files.append(f)
        cmd=[javac,'-J-Xmx256m','-J-XX:ActiveProcessorCount=2','--release','8','-cp',a.json_jar,'-sourcepath',src,'-d',classes,*files,
             tests/'RoomMatchTest.java',tests/'InternetRoom204Test.java',tests/'InternetCallback204Test.java']
        subprocess.run(cmd,check=True)
        results=[]
        for name in ['InternetRoom204Test','InternetCallback204Test']:
            r=subprocess.run([java,'-Xmx192m','-XX:ActiveProcessorCount=2','-cp',str(classes)+':'+str(a.json_jar),'org.openbw.androidtest.'+name],check=True,text=True,stdout=subprocess.PIPE,timeout=75)
            results.append(r.stdout.strip());print(results[-1],flush=True)
        if a.android_jar:
            direct=t/'sdk';direct.mkdir()
            subprocess.run([javac,'-J-Xmx256m','-J-XX:ActiveProcessorCount=2','--release','8','-cp',str(a.android_jar)+':'+str(a.json_jar),'-sourcepath',src,'-d',direct,src/'org/openbw/androidtest/InternetNetwork204.java'],check=True)
        if a.report:
            a.report.write_text(json.dumps({'version':'1.9.23','items':[101,106,107],'passed':True,'results':results,
                'compiledAgainstAndroidSDK':bool(a.android_jar),'network':'Loopback datagram sockets with real RoomMatch and deterministic test engines',
                'androidLifecycle':'Production Network callback class with controllable Network signals and real Java sockets',
                'identity':'Application uses an AndroidKeyStore signing key. Standalone seed/tool clients use a persisted P-256 signing key; per-session ECDH keys are distinct.',
                'limits':['No physical Wi-Fi/carrier roaming evidence from this test.','Active match sessions retain their deterministic deadlines and require a reachable peer route after a network change.']},indent=2)+'\n')
if __name__=='__main__':main()
