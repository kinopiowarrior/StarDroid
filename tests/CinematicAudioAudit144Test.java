package org.openbw.androidtest;
import android.os.Handler;import android.media.MediaPlayer;import java.io.File;
public final class CinematicAudioAudit144Test{
 static int checks;
 static void check(boolean pass,String why){checks++;if(!pass)throw new AssertionError(why);}
 static MediaPlayer last(){return MediaPlayer.all.get(MediaPlayer.all.size()-1);}
 static CinematicAudio144 create(){return new CinematicAudio144(new File("localized-film.webm"));}
 static void failed(CinematicAudio144 a,String why){boolean rejected=false;try{a.positionMs();}catch(IllegalStateException e){rejected=e.getMessage().contains("Could not play imported cinematic");}check(rejected,why);}
 public static void main(String[]args){
  int before=MediaPlayer.all.size();CinematicAudio144 a=create();check(MediaPlayer.all.size()==before,"Constructor touched platform player off main queue");
  a.sync(false,.7f,false);Handler.flush();MediaPlayer p=last();check(p.starts==0&&!p.looping,"Unprepared player started/looped");
  p.firePrepared();check(p.starts==0&&p.left==.7f,"Audio started before first video frame");
  a.sync(false,.7f,true);Handler.flush();check(p.starts==1&&p.left==.7f&&p.right==.7f,"Ready picture failed to start audio");
  for(int i=0;i<100;i++)a.sync(false,.7f,true);Handler.flush();check(p.starts==1&&Handler.scheduled()==1,"Unchanged sync repeatedly restarted or queued polls");
  p.position=417;Handler.advance();check(a.positionMs()==417,"Video clock did not use audio position");
  p.position=300;Handler.advance();check(a.positionMs()==417,"Audio clock moved backwards");
  p.position=520;a.sync(true,.4f,true);Handler.flush();check(p.pauses==1&&a.positionMs()==520&&Handler.scheduled()==0,"Pause did not capture clock/cancel polling");
  p.position=900;Handler.advance();check(a.positionMs()==520,"Background clock advanced");
  a.sync(false,.4f,false);Handler.flush();check(p.starts==1,"Resume ignored unready video");
  a.sync(false,.4f,true);Handler.flush();check(p.starts==2&&p.left==.4f,"Resume failed or ignored changed gain");
  for(float volume:new float[]{0,-1,Float.NaN,Float.POSITIVE_INFINITY}){a.sync(false,volume,true);Handler.flush();check(p.left==0&&p.right==0,"Invalid/muted gain was not silent");check(p.starts==2&&p.pauses==1,"Muting changed playback state");}
  a.sync(false,5,true);Handler.flush();check(p.left==1&&p.right==1,"Gain escaped upper bound");
  p.fireComplete();check(a.completed()&&Handler.scheduled()==0,"Completion did not stop polling");
  a.sync(true,1,true);a.sync(false,1,true);Handler.flush();check(p.starts==2,"Completed audio restarted");
  a.close();a.close();Handler.flush();check(p.releases==1,"Close did not release exactly once");
  p.firePrepared();p.fireComplete();p.fireError();check(p.releases==1,"Late callback used/released closed player");
  // Closed before constructor's deferred open must never allocate.
  before=MediaPlayer.all.size();a=create();a.sync(false,1,true);a.close();Handler.flush();check(MediaPlayer.all.size()==before,"Close-before-open still allocated");
  // Old prepared callback cannot start audio after the replacement owner opens.
  a=create();Handler.flush();MediaPlayer old=last();a.sync(false,1,true);a.close();CinematicAudio144 replacement=create();replacement.sync(false,.6f,true);Handler.flush();MediaPlayer newer=last();
  old.firePrepared();check(old.starts==0&&old.releases==1,"Late old prepared callback restarted old audio");newer.firePrepared();check(newer.starts==1&&newer.left==.6f,"Old owner interfered with replacement");replacement.close();Handler.flush();
  // Every platform fault must report a bounded failure and release its owner.
  for(String stage:new String[]{"new","attributes","loop","volume","source","prepare","start","pause","position","event"}){
   MediaPlayer.failAt=(stage.equals("start")||stage.equals("pause")||stage.equals("position")||stage.equals("event"))?"":stage;
   a=create();Handler.flush();MediaPlayer owned=stage.equals("new")?null:last();
   if(stage.equals("start")){a.sync(false,1,true);Handler.flush();MediaPlayer.failAt=stage;owned.firePrepared();}
   else if(stage.equals("pause")||stage.equals("position")||stage.equals("event")){
    a.sync(false,1,true);Handler.flush();owned.firePrepared();
    if(stage.equals("event"))owned.fireError();else{MediaPlayer.failAt=stage;if(stage.equals("pause")){a.sync(true,1,true);Handler.flush();}else Handler.advance();}
   }
   failed(a,"Fault not reported: "+stage);if(owned!=null)check(owned.releases==1,"Fault leaked owner: "+stage);
   a.close();Handler.flush();if(owned!=null)check(owned.releases==1,"Closing failed owner released twice: "+stage);check(Handler.scheduled()==0,"Fault left queued poll: "+stage);
   MediaPlayer.failAt="";
  }
  a=create();Handler.flush();MediaPlayer stalled=last();Handler.advance(29999);check(!stalled.released,"Prepare watchdog fired early");Handler.advance(1);failed(a,"Prepare timeout not reported");check(stalled.releases==1,"Prepare timeout leaked player");a.close();Handler.flush();check(Handler.scheduled()==0,"Prepare timeout left callbacks");
  a=create();a.sync(false,1,false);Handler.flush();MediaPlayer picture=last();picture.firePrepared();Handler.advance(29999);check(!picture.released,"Picture watchdog fired early");a.sync(false,.4f,false);Handler.flush();Handler.advance(1);failed(a,"Gain change reset stuck-picture deadline");check(picture.releases==1,"Picture timeout leaked audio owner");a.close();Handler.flush();
  a=create();a.sync(false,1,false);Handler.flush();picture=last();picture.firePrepared();Handler.advance(10000);a.sync(true,1,false);Handler.flush();Handler.advance(60000);check(!picture.released&&a.positionMs()==0,"Background wait exhausted picture timeout");
  a.sync(false,1,false);Handler.flush();Handler.advance(29999);check(!picture.released,"Resumed picture wait reused old deadline");Handler.advance(1);failed(a,"Resumed picture timeout missing");a.close();Handler.flush();
  a=create();a.sync(false,1,false);Handler.flush();picture=last();picture.firePrepared();Handler.advance(29999);a.sync(false,1,true);Handler.flush();Handler.advance(30000);check(!picture.released&&picture.starts==1,"Ready picture left stale timeout");a.close();Handler.flush();check(Handler.scheduled()==0,"Picture close leaked poll or timeout");
  a=create();Handler.flush();picture=last();picture.firePrepared();Handler.advance(60000);check(!picture.released&&picture.starts==0,"Initially paused preparation started picture watchdog");a.close();Handler.flush();
  System.out.println("PASS "+checks+" independent cinematic audio lifecycle assertions");
 }
}
