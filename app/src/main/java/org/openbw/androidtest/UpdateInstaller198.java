package org.openbw.androidtest;

import android.app.PendingIntent;
import android.content.*;
import android.content.pm.*;
import android.os.Build;
import android.widget.Toast;
import java.io.*;
import java.security.MessageDigest;

/** Checks the local APK and hands a sealed session to Android's user-approved installer. */
public final class UpdateInstaller198 extends BroadcastReceiver {
  private static final String CERTIFICATE="40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e";
  private static final String ACTION="org.openbw.androidtest.UPDATE_RESULT";

  private static String signer(PackageInfo info) throws Exception {
    Signature[] signatures;
    if (Build.VERSION.SDK_INT>=28)
      signatures=info.signingInfo==null?null:info.signingInfo.getApkContentsSigners();
    else signatures=info.signatures;
    if (signatures==null||signatures.length!=1) throw new IOException("Could not verify the APK signer.");
    return ReleaseUpdates198.hex(MessageDigest.getInstance("SHA-256").digest(signatures[0].toByteArray()));
  }

  static void requireIdentity(String expectedPackage,String actualPackage,String tagVersion,String actualVersion,
                              long currentCode,long candidateCode,String installedSigner,String candidateSigner) throws IOException {
    if (!expectedPackage.equals(actualPackage) || !tagVersion.equals(actualVersion)
        || candidateCode<=currentCode || !CERTIFICATE.equals(installedSigner) || !installedSigner.equals(candidateSigner))
      throw new IOException("The APK package, version or signing certificate did not match StarDroid.");
  }

  @SuppressWarnings("deprecation")
  static void verify(Context context,File file,String version) throws Exception {
    int flags=Build.VERSION.SDK_INT>=28?PackageManager.GET_SIGNING_CERTIFICATES:PackageManager.GET_SIGNATURES;
    PackageManager pm=context.getPackageManager();
    PackageInfo installed=pm.getPackageInfo(context.getPackageName(),flags);
    PackageInfo candidate=pm.getPackageArchiveInfo(file.getAbsolutePath(),flags);
    if(candidate==null)throw new IOException("Android could not read this APK.");
    long oldCode=Build.VERSION.SDK_INT>=28?installed.getLongVersionCode():installed.versionCode;
    long newCode=Build.VERSION.SDK_INT>=28?candidate.getLongVersionCode():candidate.versionCode;
    requireIdentity(installed.packageName,candidate.packageName,version,candidate.versionName,oldCode,newCode,signer(installed),signer(candidate));
    if(ReleaseUpdates198.compare(version,installed.versionName)<=0)throw new IOException("The installed app is already up to date.");
  }

  static void install(Context context,File file,ReleaseUpdates198.Release release,String expectedDigest) throws Exception {
    verify(context,file,release.version);
    PackageInstaller installer=context.getPackageManager().getPackageInstaller();
    PackageInstaller.SessionParams params=new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
    params.setAppPackageName(context.getPackageName()); params.setSize(release.bytes);
    if(Build.VERSION.SDK_INT>=31)params.setRequireUserAction(PackageInstaller.SessionParams.USER_ACTION_REQUIRED);
    int id=installer.createSession(params);
    boolean handedOff=false;
    try (PackageInstaller.Session session=installer.openSession(id)) {
      MessageDigest hash=MessageDigest.getInstance("SHA-256");long length=0;
      try (InputStream in=new FileInputStream(file);OutputStream output=session.openWrite("base.apk",0,release.bytes)) {
        byte[] buf=new byte[65536];int count;
        while((count=in.read(buf))!=-1){
          if(Thread.currentThread().isInterrupted())throw new InterruptedIOException("Installation cancelled.");
          length+=count;if(length>release.bytes)throw new IOException("APK size changed.");
          hash.update(buf,0,count);output.write(buf,0,count);
        }
        session.fsync(output);
      }
      if(length!=release.bytes||!ReleaseUpdates198.hex(hash.digest()).equals(expectedDigest))
        throw new IOException("The staged APK failed verification.");
      Intent result=new Intent(context,UpdateInstaller198.class).setAction(ACTION);
      int flags=PendingIntent.FLAG_UPDATE_CURRENT;
      if(Build.VERSION.SDK_INT>=31)flags|=PendingIntent.FLAG_MUTABLE;
      PendingIntent callback=PendingIntent.getBroadcast(context,id,result,flags);
      session.commit(callback.getIntentSender());
      handedOff=true;
    } finally {
      if(!handedOff)try{installer.abandonSession(id);}catch(RuntimeException ignored){}
    }
  }

  @Override public void onReceive(Context context,Intent intent) {
    if(!ACTION.equals(intent.getAction())) return;
    int status=intent.getIntExtra(PackageInstaller.EXTRA_STATUS,PackageInstaller.STATUS_FAILURE);
    if(status==PackageInstaller.STATUS_PENDING_USER_ACTION) {
      Intent confirm=intent.getParcelableExtra(Intent.EXTRA_INTENT);
      if(confirm!=null)try{context.startActivity(confirm.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));return;}
      catch(RuntimeException ignored){}
      Toast.makeText(context,"Open StarDroid and try the installation again.",Toast.LENGTH_LONG).show();
    } else if(status!=PackageInstaller.STATUS_SUCCESS&&status!=PackageInstaller.STATUS_FAILURE_ABORTED)
      Toast.makeText(context,"Android could not install the update.",Toast.LENGTH_LONG).show();
  }
}
