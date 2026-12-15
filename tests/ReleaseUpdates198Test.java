package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.cert.Certificate;
import javax.net.ssl.HttpsURLConnection;
import org.json.*;

public final class ReleaseUpdates198Test {
  interface Call { void run() throws Exception; }
  static int cases;
  static void require(boolean ok,String why){if(!ok)throw new AssertionError(why);cases++;}
  static void reject(Call call,String reason) throws Exception {
    try{call.run();throw new AssertionError(reason);}catch(IOException expected){cases++;}
  }
  static final String TAG="v1.9.18", NAME="StarDroid-1.9.18.apk", PACKAGE="org.openbw.androidtest";
  static final String CERT="40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e";
  static final byte[] APK="Independent staged payload".getBytes(StandardCharsets.US_ASCII);
  static String hex() throws Exception {return ReleaseUpdates198.hex(MessageDigest.getInstance("SHA-256").digest(APK));}
  static JSONObject metadata(boolean sums) throws Exception {
    String dir=ReleaseUpdates198.REPO+"/releases/download/"+TAG+"/";
    JSONObject apk=new JSONObject().put("name",NAME).put("state","uploaded").put("size",APK.length).put("browser_download_url",dir+NAME);
    JSONArray assets=new JSONArray().put(apk);
    if(sums)assets.put(new JSONObject().put("name","SHA256SUMS.txt").put("state","uploaded").put("size",100).put("browser_download_url",dir+"SHA256SUMS.txt"));
    else apk.put("digest","sha256:"+hex());
    return new JSONObject().put("draft",false).put("prerelease",false).put("tag_name",TAG).put("body","Changes").put("assets",assets);
  }
  static final class Reply extends HttpsURLConnection {
    final int status;final byte[] payload;
    Reply(URL url,int status,byte[] payload){super(url);this.status=status;this.payload=payload;}
    public void connect(){} public void disconnect(){} public boolean usingProxy(){return false;}
    public int getResponseCode(){return status;}
    public InputStream getInputStream(){return new ByteArrayInputStream(payload);}
    public String getCipherSuite(){return "";} public Certificate[] getLocalCertificates(){return null;}
    public Certificate[] getServerCertificates(){return null;}
  }
  static void verifySealedCandidate(String[] args, File temporary) throws Exception {
    // Values come from Android's aapt/apksigner inspection of both real signed APKs.
    File candidate=new File(args[1]);
    ReleaseUpdates198 net=new ReleaseUpdates198();
    try(InputStream in=new FileInputStream(candidate)){
      net.copyVerified(in,temporary,candidate.length(),args[2]);
    }
    require(temporary.length()==candidate.length(),"Staged full signed APK");
    UpdateInstaller198.requireIdentity(args[3],args[4],args[5],args[6],
        Long.parseLong(args[7]),Long.parseLong(args[8]),args[9],args[10]);cases++;
    require(ReleaseUpdates198.compare(args[6],args[11])>0,"Sealed APK advances from prior stable version");
    temporary.delete();
  }
  public static void main(String[] args) throws Exception {
    File out=new File(args[0],"candidate.apk");
    require(ReleaseUpdates198.compare("1.9.11","1.9.9")>0,"Numeric patch order");
    require(ReleaseUpdates198.compare("v1.10.0","1.9.99")>0,"Numeric minor order");
    require(ReleaseUpdates198.compare("v1.9.17","1.9.17")==0,"Tag prefix");
    reject(()->ReleaseUpdates198.parse(metadata(false).put("draft",true)),"draft");
    reject(()->ReleaseUpdates198.parse(metadata(false).put("prerelease",true)),"prerelease");
    reject(()->ReleaseUpdates198.parse(metadata(false).put("tag_name","v1.9.20-rc1")),"nonstable tag");
    reject(()->ReleaseUpdates198.parse(metadata(false).put("tag_name","bad")),"version");
    for(boolean fallback:new boolean[]{false,true}){
      JSONObject m=metadata(fallback);
      ReleaseUpdates198 net=new ReleaseUpdates198(url->{
        byte[] payload=url.getHost().equals("api.github.com")?m.toString().getBytes(StandardCharsets.UTF_8):APK;
        if(url.getPath().endsWith(".txt"))try{payload=(hex()+"  "+NAME+"\n").getBytes(StandardCharsets.US_ASCII);}catch(Exception e){throw new IOException(e);}
        return new Reply(url,200,payload);
      });
      ReleaseUpdates198.Release release=net.latest();
      require(release.version.equals("1.9.18")&&release.verifiedDownloadAvailable(),"metadata");
      require(net.download(release,out).equals(hex())&&java.util.Arrays.equals(Files.readAllBytes(out.toPath()),APK),"actual signed-digest or checksum path");
      out.delete();net.close();
    }
    JSONObject versionedSums=metadata(true);
    String versionedName="StarDroid-1.9.18-SHA256SUMS.txt";
    versionedSums.getJSONArray("assets").getJSONObject(1).put("name",versionedName)
        .put("browser_download_url",ReleaseUpdates198.REPO+"/releases/download/"+TAG+"/"+versionedName);
    require(ReleaseUpdates198.parse(versionedSums).sumsUrl.endsWith(versionedName),"Published StarDroid checksum filename");
    JSONObject no=metadata(false);no.getJSONArray("assets").getJSONObject(0).remove("digest");
    require(!ReleaseUpdates198.parse(no).verifiedDownloadAvailable(),"Unavailable digest only offers release link");
    no.getJSONArray("assets").getJSONObject(0).put("browser_download_url","https://example.com/"+NAME);
    require(!ReleaseUpdates198.parse(no).verifiedDownloadAvailable(),"Only owned release URLs allowed");
    reject(()->ReleaseUpdates198.checksum(hex()+"  other.apk",NAME),"wrong checksums filename");
    reject(()->ReleaseUpdates198.checksum(hex()+"  "+NAME+"\n"+String.format("%064x",1)+" *"+NAME,NAME),"ambiguous checksums");
    for(int response:new int[]{403,429,500})reject(()->new ReleaseUpdates198(u->new Reply(u,response,new byte[0])).latest(),"http error");
    reject(()->new ReleaseUpdates198(u->{throw new UnknownHostException("Offline");}).latest(),"offline");
    ReleaseUpdates198 net=new ReleaseUpdates198();
    reject(()->net.copyVerified(new ByteArrayInputStream(APK),out,APK.length+1,hex()),"interrupted data");
    reject(()->net.copyVerified(new ByteArrayInputStream(APK),out,APK.length-1,hex()),"larger than advertised");
    reject(()->net.copyVerified(new ByteArrayInputStream(APK),out,APK.length,String.format("%064x",1)),"checksum");
    net.close();reject(()->net.copyVerified(new ByteArrayInputStream(APK),out,APK.length,hex()),"cancelled");
    require(!out.exists(),"No failed or cancelled download remains");
    require(!ReleaseUpdates198.trusted(new URL("http://github.com/release")),"HTTPS required");
    require(!ReleaseUpdates198.trusted(new URL("https://example.org/release")),"foreign site");
    UpdateInstaller198.requireIdentity(PACKAGE,PACKAGE,"1.9.18","1.9.18",198,199,CERT,CERT);cases++;
    reject(()->UpdateInstaller198.requireIdentity(PACKAGE,"example.app","1.9.18","1.9.18",198,199,CERT,CERT),"wrong package");
    reject(()->UpdateInstaller198.requireIdentity(PACKAGE,PACKAGE,"1.9.18","1.9.17",198,199,CERT,CERT),"wrong version");
    reject(()->UpdateInstaller198.requireIdentity(PACKAGE,PACKAGE,"1.9.18","1.9.18",198,198,CERT,CERT),"version code downgrade");
    reject(()->UpdateInstaller198.requireIdentity(PACKAGE,PACKAGE,"1.9.18","1.9.18",198,199,CERT,"unrelated"),"wrong signer");
    if(args.length>1)verifySealedCandidate(args,out);
    System.out.println("PASS "+cases+" release check, download and installer identity cases");
  }
}
