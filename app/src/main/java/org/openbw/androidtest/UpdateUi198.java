package org.openbw.androidtest;

import android.app.*;
import android.content.*;
import android.net.Uri;
import android.provider.Settings;
import android.widget.Toast;
import java.io.*;
import java.util.concurrent.*;

/** Manual App Options action. A fresh check is never scheduled on app startup. */
final class UpdateUi198 {
  private final Activity activity;
  private final ExecutorService worker=Executors.newSingleThreadExecutor();
  private ReleaseUpdates198 transfer;
  private Future<?> job;
  private AlertDialog dialog;
  private File candidate;
  private int generation;

  UpdateUi198(Activity activity) {this.activity=activity;}
  private boolean current(int id) {return generation==id&&!activity.isFinishing()&&!activity.isDestroyed();}
  private void dismiss() {if(dialog!=null){dialog.dismiss();dialog=null;}}
  private void discard() {if(candidate!=null){candidate.delete();candidate=null;}}
  private void cancel() {
    generation++;
    if(transfer!=null){final ReleaseUpdates198 old=transfer;transfer=null;new Thread(old::close,"StarDroid update cancel").start();}
    if(job!=null){job.cancel(true);job=null;}
    dismiss();discard();
  }
  void destroy() {cancel();worker.shutdownNow();}
  private void message(int id,String text) {
    if(!current(id))return;
    dismiss();dialog=new AlertDialog.Builder(activity).setTitle("StarDroid updates").setMessage(text)
        .setPositiveButton("OK",null).show();
  }
  private void busy(int id,String text,boolean canCancel) {
    dismiss();
    AlertDialog.Builder b=new AlertDialog.Builder(activity).setTitle("StarDroid updates").setMessage(text).setCancelable(canCancel);
    if(canCancel)b.setNegativeButton("Cancel",(d,w)->{if(current(id))cancel();});
    dialog=b.create();dialog.setCanceledOnTouchOutside(false);
    if(canCancel)dialog.setOnCancelListener(d->{if(current(id))cancel();});
    dialog.show();
  }
  private void fail(int id,Exception e) {
    activity.runOnUiThread(()->{
      if(!current(id))return;
      discard();
      String detail=e instanceof IOException?e.getMessage():null;
      if(e instanceof java.net.UnknownHostException || e instanceof java.net.SocketTimeoutException
          || e instanceof java.net.ConnectException) detail="Could not reach GitHub. Check your connection and try again.";
      message(id,detail==null||detail.length()>200?"Could not complete the update. Try again later.":detail);
    });
  }
  void check() {
    cancel();
    int id=generation;
    ReleaseUpdates198 net=new ReleaseUpdates198();transfer=net;
    busy(id,"Checking the latest GitHub release…",true);
    job=worker.submit(()->{
      try {
        ReleaseUpdates198.Release r=net.latest();
        boolean newer=ReleaseUpdates198.compare(r.version,BuildConfig.VERSION_NAME)>0;
        activity.runOnUiThread(()->{
          if(!current(id))return;
          if(!newer){message(id,"You are up to date (StarDroid "+BuildConfig.VERSION_NAME+").");return;}
          dismiss();
          AlertDialog.Builder b=new AlertDialog.Builder(activity).setTitle("StarDroid "+r.version)
              .setMessage(r.notes.isEmpty()?"A new stable release is available.":r.notes)
              .setNeutralButton("Release page",(d,w)->{
                try{activity.startActivity(new Intent(Intent.ACTION_VIEW,Uri.parse(r.page)));}
                catch(ActivityNotFoundException e){message(id,"No browser is available.");}
              }).setNegativeButton("Close",null);
          if(r.verifiedDownloadAvailable())b.setPositiveButton("Download APK",(d,w)->download(id,r,net));
          dialog=b.show();
        });
      } catch(Exception e){fail(id,e);}
    });
  }
  private void download(int id,ReleaseUpdates198.Release r,ReleaseUpdates198 net) {
    busy(id,"Downloading and verifying the APK…",true);
    job=worker.submit(()->{
      File tmp=null;
      try {
        File dir=new File(activity.getCacheDir(),"release-updates");
        if(!dir.isDirectory()&&!dir.mkdir())throw new IOException("Cannot prepare the update download.");
        File[] old=dir.listFiles();long cutoff=System.currentTimeMillis()-86400000L;
        if(old!=null)for(File f:old)if(f.isFile()&&f.lastModified()<cutoff)f.delete();
        tmp=File.createTempFile("candidate-", ".apk",dir);
        String digest=net.download(r,tmp);
        UpdateInstaller198.verify(activity,tmp,r.version);
        final File ready=tmp;
        activity.runOnUiThread(()->{
          if(!current(id)){ready.delete();return;}
          candidate=ready;installDialog(id,r,digest);
        });
        tmp=null;
      }catch(Exception e){fail(id,e);}
      finally {if(tmp!=null)tmp.delete();}
    });
  }
  private void installDialog(int id,ReleaseUpdates198.Release release,String digest) {
    dismiss();
    dialog=new AlertDialog.Builder(activity).setTitle("Install StarDroid "+release.version+"?")
        .setMessage("The APK checksum and StarDroid signing certificate match.")
        .setPositiveButton("Install",null).setNegativeButton("Cancel",(d,w)->cancel()).create();
    dialog.setOnCancelListener(d->cancel());dialog.show();
    dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(view->{
      if(!activity.getPackageManager().canRequestPackageInstalls()){
        try {activity.startActivity(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                 Uri.parse("package:"+activity.getPackageName())));
          Toast.makeText(activity,"Allow installs from StarDroid, then return and tap Install.",Toast.LENGTH_LONG).show();}
        catch(ActivityNotFoundException e){message(id,"Android could not open install permissions.");}
        return;
      }
      File approved=candidate;
      busy(id,"Opening the Android installer…",false);
      job=worker.submit(()->{
        try {
          UpdateInstaller198.install(activity,approved,release,digest);
          activity.runOnUiThread(()->{if(current(id)){dismiss();discard();}});
        }catch(Exception e){fail(id,e);}
      });
    });
  }
}
