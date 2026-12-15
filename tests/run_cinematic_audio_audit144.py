#!/usr/bin/env python3
"""Independently exercise the production MediaPlayer lifecycle controller.

Main-looper and platform media boundaries are queued recording adapters. This
tests ownership, ordering, audio-master timing and faults; no device-codec claim.
"""
from pathlib import Path
import argparse,hashlib,json,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/cinematic-audio-audit144.json');a=p.parse_args()
 out=a.output.resolve();assert not out.is_relative_to(ROOT);src=out/'src';classes=out/'classes';classes.mkdir(parents=True,exist_ok=True)
 prod=ROOT/'app/src/main/java/org/openbw/androidtest/CinematicAudio144.java';test=ROOT/'tests/CinematicAudioAudit144Test.java'
 files=[prod,test,Path(__file__)];before={str(f.relative_to(ROOT)):sha(f)for f in files}
 adapters={
 'android/os/Looper.java':'package android.os;public class Looper{public static Looper getMainLooper(){return new Looper();}}',
 'android/os/Handler.java':'''package android.os;import java.util.*;public class Handler{
 static class Task{Handler owner;Runnable run;long due;Task(Handler h,Runnable r,long d){owner=h;run=r;due=d;}}
 static final ArrayDeque<Task> immediate=new ArrayDeque<>();static final ArrayList<Task> delayed=new ArrayList<>();public static boolean executing;static long clock;
 public Handler(Looper l){}public boolean post(Runnable r){immediate.add(new Task(this,r,clock));return true;}public boolean postDelayed(Runnable r,long delay){delayed.add(new Task(this,r,clock+delay));return true;}
 public void removeCallbacks(Runnable r){immediate.removeIf(x->x.owner==this&&x.run==r);delayed.removeIf(x->x.owner==this&&x.run==r);}
 public void removeCallbacksAndMessages(Object token){immediate.removeIf(x->x.owner==this);delayed.removeIf(x->x.owner==this);}
 public static void flush(){int n=0;try{executing=true;while(!immediate.isEmpty()){if(++n>1000)throw new AssertionError("Unbounded main queue");immediate.removeFirst().run.run();}}finally{executing=false;}}
 public static void advance(){advance(16);}public static void advance(long delta){clock+=delta;for(Iterator<Task>i=delayed.iterator();i.hasNext();){Task t=i.next();if(t.due<=clock){immediate.add(t);i.remove();}}flush();}public static int scheduled(){return immediate.size()+delayed.size();}
 public static void callback(Runnable r){immediate.add(new Task(null,r,clock));flush();}
 }''',
 'android/media/AudioAttributes.java':'package android.media;public class AudioAttributes{public static final int USAGE_GAME=14,CONTENT_TYPE_MOVIE=3;public static class Builder{public Builder setUsage(int v){return this;}public Builder setContentType(int v){return this;}public AudioAttributes build(){return new AudioAttributes();}}}',
 'android/media/MediaPlayer.java':'''package android.media;import java.util.*;import android.os.Handler;public class MediaPlayer{
 public interface OnPreparedListener{void onPrepared(MediaPlayer p);}public interface OnCompletionListener{void onCompletion(MediaPlayer p);}public interface OnErrorListener{boolean onError(MediaPlayer p,int a,int b);}
 public static List<MediaPlayer> all=new ArrayList<>();public static String failAt="";public OnPreparedListener prepared;public OnCompletionListener complete;public OnErrorListener error;
 public int starts,pauses,releases,position;public float left,right;public boolean released,looping;public String source;
 static void thread(){if(!Handler.executing)throw new AssertionError("MediaPlayer used outside main Handler");}
 void op(String name){thread();if(released)throw new AssertionError("Used released player: "+name);if(failAt.equals(name))throw new IllegalStateException(name+" failed");}
 public MediaPlayer(){thread();if(failAt.equals("new"))throw new IllegalStateException("new failed");all.add(this);}
 public void setAudioAttributes(AudioAttributes a){op("attributes");}public void setLooping(boolean v){op("loop");looping=v;}public void setVolume(float l,float r){op("volume");left=l;right=r;}
 public void setOnPreparedListener(OnPreparedListener l){op("listener");prepared=l;}public void setOnCompletionListener(OnCompletionListener l){op("listener");complete=l;}public void setOnErrorListener(OnErrorListener l){op("listener");error=l;}
 public void setDataSource(String p){op("source");source=p;}public void prepareAsync(){op("prepare");}public void start(){op("start");starts++;}public void pause(){op("pause");pauses++;}public int getCurrentPosition(){op("position");return position;}
 public void release(){thread();if(released)throw new AssertionError("Duplicate platform release");released=true;releases++;}
 public void firePrepared(){Handler.callback(()->prepared.onPrepared(this));}public void fireComplete(){Handler.callback(()->complete.onCompletion(this));}public void fireError(){Handler.callback(()->error.onError(this,1,-2));}
 }'''}
 for name,body in adapters.items():dest=src/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(body+'\n')
 steps=[];passed=True
 for name,cmd in [('compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*sorted(src.rglob('*.java')),prod,test]),('audit',[a.java_home/'bin/java','-cp',classes,'org.openbw.androidtest.CinematicAudioAudit144Test'])]:
  r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=60);log=out/(name+'.log');log.write_text(r.stdout+r.stderr);print(r.stdout+r.stderr,end='')
  steps.append(dict(name=name,exitCode=r.returncode,result=r.stdout.strip(),logSha256=sha(log)))
  if r.returncode:passed=False;break
 stable=before=={n:sha(ROOT/n)for n in before}
 result=dict(passed=passed and stable,testedBuild=144,sourceSha256=before,sourcesUnchangedDuringRun=stable,steps=steps,adapterSha256={n:sha(src/n)for n in adapters},physicalAndroidTested=False,
 scope='Independent actual CinematicAudio144 execution with queued main-Handler and strict recording MediaPlayer. Preparation races, close ownership, paused picture readiness, volume, monotonic audio-master clock, completion and asynchronous faults.',
 limits=['Does not decode audio/video or claim Android codec, focus-driver, output latency or physical playback coverage. NativeSurface integration is audited separately.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(result,indent=2)+'\n');return 0 if result['passed']else 1
if __name__=='__main__':raise SystemExit(main())
