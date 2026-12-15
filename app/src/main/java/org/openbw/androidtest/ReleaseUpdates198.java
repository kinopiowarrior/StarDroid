package org.openbw.androidtest;

import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.*;
import java.util.regex.*;
import javax.net.ssl.HttpsURLConnection;
import org.json.*;

/** The official stable release feed. All network and file operations run on a worker. */
final class ReleaseUpdates198 implements Closeable {
  static final String REPO = "https://github.com/kinopiowarrior/StarDroid";
  static final String API = "https://api.github.com/repos/kinopiowarrior/StarDroid/releases/latest";
  static final long MAX_APK = 128L * 1024 * 1024;
  private static final Pattern VERSION = Pattern.compile("v?(0|[1-9][0-9]{0,8})\\.(0|[1-9][0-9]{0,8})\\.(0|[1-9][0-9]{0,8})");
  interface Connections { HttpsURLConnection connect(URL url) throws IOException; }
  private final Connections connections;
  ReleaseUpdates198() {this(url -> (HttpsURLConnection)url.openConnection());}
  ReleaseUpdates198(Connections connections) {this.connections=connections;}
  private volatile boolean closed;
  private HttpsURLConnection active;

  static final class Release {
    final String version, page, notes, apkUrl, apkName, digest, sumsUrl;
    final long bytes;
    Release(String version, String page, String notes, String apkUrl, String apkName,
            String digest, String sumsUrl, long bytes) {
      this.version=version; this.page=page; this.notes=notes; this.apkUrl=apkUrl; this.apkName=apkName;
      this.digest=digest; this.sumsUrl=sumsUrl; this.bytes=bytes;
    }
    boolean verifiedDownloadAvailable() {return apkUrl!=null && (digest!=null || sumsUrl!=null);}
  }

  static int compare(String a, String b) throws IOException {
    Matcher x=VERSION.matcher(a), y=VERSION.matcher(b);
    if (!x.matches() || !y.matches()) throw new IOException("Unrecognized release version.");
    for (int i=1;i<=3;i++) {
      int order=Integer.compare(Integer.parseInt(x.group(i)), Integer.parseInt(y.group(i)));
      if (order!=0) return order;
    }
    return 0;
  }

  static Release parse(JSONObject release) throws IOException, JSONException {
    String tag=release.getString("tag_name");
    if (release.optBoolean("draft",true) || release.optBoolean("prerelease",true) || !VERSION.matcher(tag).matches())
      throw new IOException("No stable release was found.");
    String version=tag.startsWith("v")?tag.substring(1):tag;
    String name="StarDroid-"+version+".apk", link=REPO+"/releases/download/"+tag+"/";
    String notes=release.optString("body","").trim();
    if (notes.length()>5000) notes=notes.substring(0,5000)+"…";
    JSONArray files=release.getJSONArray("assets");
    String apk=null, digest=null, sums=null;
    long bytes=0;
    for (int i=0;i<files.length();i++) {
      JSONObject f=files.getJSONObject(i); String filename=f.optString("name");
      if (!"uploaded".equals(f.optString("state")) || !(link+filename).equals(f.optString("browser_download_url"))) continue;
      if (("SHA256SUMS.txt".equals(filename)||("StarDroid-"+version+"-SHA256SUMS.txt").equals(filename))
          && f.optLong("size")>0 && f.optLong("size")<=65536) sums=link+filename;
      if (!name.equals(filename)) continue;
      if (apk!=null) throw new IOException("Release has duplicate APK assets.");
      bytes=f.optLong("size",0);
      if (bytes<=0 || bytes>MAX_APK) throw new IOException("Release APK exceeds the download limit.");
      apk=link+name;
      String value=f.optString("digest","");
      if (value.matches("(?i)sha256:[a-f0-9]{64}")) digest=value.substring(7).toLowerCase(Locale.ROOT);
    }
    return new Release(version,REPO+"/releases/tag/"+tag,notes,apk,name,digest,sums,bytes);
  }

  static String checksum(String text,String filename) throws IOException {
    String hash=null;
    for (String line:text.split("\\r?\\n")) {
      Matcher m=Pattern.compile("^([a-fA-F0-9]{64})[ \\t]+\\*?(.+)$").matcher(line);
      if (m.matches() && filename.equals(m.group(2))) {
        String value=m.group(1).toLowerCase(Locale.ROOT);
        if (hash!=null && !hash.equals(value)) throw new IOException("Conflicting release checksums.");
        hash=value;
      }
    }
    if (hash==null) throw new IOException("No checksum was published for this APK.");
    return hash;
  }

  private void check() throws InterruptedIOException {
    if (closed || Thread.currentThread().isInterrupted()) throw new InterruptedIOException("Update cancelled.");
  }
  static boolean trusted(URL u) {
    String h=u.getHost().toLowerCase(Locale.ROOT);
    return "https".equals(u.getProtocol()) && (u.getPort()==-1||u.getPort()==443) && u.getUserInfo()==null &&
        (h.equals("github.com")||h.equals("api.github.com")||h.equals("release-assets.githubusercontent.com")
        ||h.equals("objects.githubusercontent.com")||h.equals("github-releases.githubusercontent.com"));
  }
  private InputStream open(String endpoint) throws IOException {
    URL url=new URL(endpoint);
    for (int i=0;i<5;i++) {
      check();
      if (!trusted(url)) throw new IOException("Unexpected release download host.");
      HttpsURLConnection c=connections.connect(url);
      synchronized(this) {check();active=c;}
      c.setConnectTimeout(7000); c.setReadTimeout(18000); c.setInstanceFollowRedirects(false);
      c.setRequestProperty("User-Agent","StarDroid Android");
      c.setRequestProperty("Accept",url.getHost().equals("api.github.com")?"application/vnd.github+json":"application/octet-stream");
      int status=c.getResponseCode();
      if (status==301||status==302||status==303||status==307||status==308) {
        String location=c.getHeaderField("Location"); c.disconnect();
        if (location==null) throw new IOException("Release download redirect is missing.");
        url=new URL(url,location);continue;
      }
      if (status==403||status==429) {c.disconnect();throw new IOException("GitHub limited update checks. Try again later.");}
      if (status!=200) {c.disconnect();throw new IOException("GitHub could not provide this update (HTTP "+status+").");}
      return c.getInputStream();
    }
    throw new IOException("Too many release download redirects.");
  }

  private String readText(String endpoint,int limit) throws IOException {
    try (InputStream in=open(endpoint); ByteArrayOutputStream bytes=new ByteArrayOutputStream()) {
      byte[] buf=new byte[8192];int n;
      while ((n=in.read(buf))!=-1) {check();if(bytes.size()+n>limit)throw new IOException("Release metadata is too large.");bytes.write(buf,0,n);}
      return new String(bytes.toByteArray(),StandardCharsets.UTF_8);
    } finally {disconnect();}
  }
  Release latest() throws Exception {return parse(new JSONObject(readText(API,512*1024)));}

  static String hex(byte[] data) {
    StringBuilder out=new StringBuilder(data.length*2);for(byte b:data)out.append(String.format(Locale.ROOT,"%02x",b&255));
    return out.toString();
  }

  String download(Release r,File temporary) throws Exception {
    if (!r.verifiedDownloadAvailable()) throw new IOException("No verified APK download is available.");
    String expected=r.digest!=null?r.digest:checksum(readText(r.sumsUrl,65536),r.apkName);
    try (InputStream in=open(r.apkUrl)) {copyVerified(in,temporary,r.bytes,expected);}
    finally {disconnect();}
    return expected;
  }

  void copyVerified(InputStream in,File output,long expectedBytes,String expectedDigest) throws Exception {
    boolean complete=false;
    try {
      if (expectedBytes<=0||expectedBytes>MAX_APK) throw new IOException("Invalid APK download size.");
      MessageDigest hash=MessageDigest.getInstance("SHA-256"); long total=0;
      try (FileOutputStream out=new FileOutputStream(output)) {
        byte[] buf=new byte[65536];int read;
        while ((read=in.read(buf))!=-1) {
          check(); total+=read;
          if (total>expectedBytes) throw new IOException("APK download exceeded its published size.");
          hash.update(buf,0,read);out.write(buf,0,read);
        }
        check();
        if (total!=expectedBytes||!hex(hash.digest()).equals(expectedDigest)) throw new IOException("The downloaded APK failed verification.");
        out.getFD().sync();
      }
      complete=true;
    } finally {if(!complete)output.delete();}
  }

  private synchronized void disconnect() {if(active!=null){active.disconnect();active=null;}}
  @Override public void close() {closed=true;disconnect();}
}
