#!/usr/bin/env python3
"""Exercise the real launch/title event methods on a host JVM with controlled Android callbacks."""
from pathlib import Path
import os, re, shutil, subprocess, tempfile
root = Path(__file__).resolve().parents[1]
src = root / 'app/src/main/java/org/openbw/androidtest'
title = (src / 'LaunchTitle199.java').read_text()
activity = (src / 'MainActivity.java').read_text()
surface = (src / 'NativeSurface.java').read_text()
def method(s, name):
    m = re.search(r'^  (?:@Override )?(?:(?:public|private|protected) )?(?:void|boolean) '+name+r'\(',s,re.M)
    if not m: raise ValueError(name)
    return s[m.start():s.index('\n  }',m.end())+4]
def in_order(s, *parts):
    pos = 0
    for part in parts:
        pos = s.index(part,pos)+len(part)
def contains(s, *parts):
    for part in parts: assert part in s, part

# Check the actual wiring of the methods exercised below to Android and the renderer.
create = method(activity, 'onCreate')
in_order(create, 'FOCUS_BLOCK_DESCENDANTS', 'NO_HIDE_DESCENDANTS', 'addView(root', 'new LaunchTitle199', 'addView(launchTitle199', 'setContentView', 'launchTitle199.requestFocus()')
assert all(word not in create for word in ['loadArchives()', 'recoverGameData()', 'PortText.load(', 'startTitle()'])
in_order(create,'setContentView','loadLaunchTitle200();')
in_order(method(activity,'loadLaunchTitle200'),'io.execute','ImportedTitle200.load(','runOnUiThread','presentArtwork200(image,','launchTitleDrawn205 = true','routeLaunch199();','prepareLaunch199();')
in_order(method(title,'presentArtwork200'),'importedArtwork.setImageBitmap(bitmap)','artworkPresented=true','firstFrame=afterDraw','invalidate()')
in_order(method(activity,'prepareLaunch199'),'io.execute','synchronized (launchDataLock199)','recoverGameData()','runOnUiThread','launchDataReady199=true','routeLaunch199()')
in_order(method(activity,'showHome'),'if (launchRouted199 && launchTitle199!=null)','if(optionsVisible)launchReady199()','stopGame()','root.addView(scroll')
in_order(method(activity,'showRequiredImportDialog160'),'if (launchTitle199!=null)', 'importPromptShown160=false;return;', 'new AlertDialog')
in_order(method(activity,'dispatchKeyEvent'),'launchTitle199.handleKey199(event)', 'game.handleGamepadKey')
in_order(method(activity,'dispatchGenericMotionEvent'),'if(launchTitle199!=null)return true','game.handleGamepadMotion')
contains(method(activity,'startTitle'),'new NativeSurface(this,launchTitle199!=null)', 'else if(!reopen)game.returnToMain199()', 'game.reopenStorage(', 'else launchTitle199.requestFocus()')
contains(method(activity,'showMapImportMenu'),'else launchTitle199.requestFocus()')
in_order(method(activity,'nativeFailure'),'game!=sender','game.shutdown()','game = null;','showHome()')
in_order(method(activity,'onActivityResult'),'!launchDataReady199 || !launchRouted199','launchResults199.add','return;','handleActivityResult199(request,result,data);')
in_order(method(activity,'onResume'),'activityResumed = true','if(!launchRouted199){routeLaunch199()', 'game.resume()')
in_order(method(activity,'onDestroy'),'launchClosed199=true','launchResults199.clear()')
contains(method(activity,'onSaveInstanceState'),'launchTitle199==null || skipLaunchTap199','"launch-options199",optionsVisible')
loop=method(surface,'loop')
in_order(loop,'loadArchives()', 'new NativeArt()', 'showMain()', 'if(launchFramePending199 && glue==null)throw', 'while (running)', 'tasks.poll()', '(launchCover199 && !launchFramePending199)', 'dt = launchCover199 || lastTime == 0 ? 0', 'if(!launchCover199)tick(dt)', 'drawSurface132(dt)')
draw=method(surface,'drawSurface132')
in_order(draw,'renderCanvas(c, dt)', 'presenter132.present(', 'presentedFrame161()', 'legacyCanvas132.unlockCanvas(c)', 'if (drawn161) presentedFrame161()')
contains(method(surface,'showMain'),'music("title")')
assert 'music(' not in method(surface,'revealLaunch199')
contains(method(title,'dispatchDraw'),'caption.draw(canvas, message, 80, 440, 480, 1, 2, 0)')
contains(method(surface,'tick'),'sfx("swishin")','sfx("swishlock")')
assert 'showMain()' not in method(surface,'revealLaunch199')
assert 'showMain()' not in method(activity,'dismissLaunch199')
contains(title,'setSoundEffectsEnabled(false)')
contains(method(activity,'onPause'),'launchTitle199.foreground202(false)')
contains(method(activity,'onResume'),'launchTitle199.foreground202(true)')
contains(surface,'sfx(page.equals("game") ? "button" : MENU_PRESS)')
theme = (root/'app/src/main/res/values/styles.xml').read_text()
android12 = (root/'app/src/main/res/values-v31/styles.xml').read_text()
contains(theme,'@drawable/launch_window199')
contains(android12,'android:windowSplashScreenAnimatedIcon','android:windowSplashScreenBackground','@android:color/transparent')
assert 'ic_launcher' not in android12 and 'ic_launcher' not in (root/'app/src/main/res/drawable/launch_window199.xml').read_text()
assert 'StarDroid' not in title and 'ic_launcher' not in title and 'titleArtwork' not in loop
labels = (root / 'app/src/main/assets/native/ui-languages.tsv').read_text().splitlines()
assert all(len(row.split('\t'))==9 and all(row.split('\t')) for row in [next(r for r in labels if r.startswith(key+'\t')) for key in ['Loading…','Tap to continue']])

pre = r"""
import java.util.*;
class StartupTest {
 static int checked;
 static void yes(boolean value, String why){if(!value)throw new AssertionError(why); checked++;}
 static class SystemClock{static long ms;static long uptimeMillis(){return ms;}}
 static class Canvas{int captions;int save(){return 1;} void translate(float x,float y){} void scale(float x,float y){} void drawText(String s,float x,float y,Paint p){captions++;} void restoreToCount(int n){} }
 static class Paint{float ascent(){return -10;}}
 static class Font { void draw(Canvas c,String s,int x,int y,int w,int a,int color,int line){c.captions++;} }
 static class PreviewMusic{void close(){}}
 static class MotionEvent{static final int ACTION_DOWN=0,ACTION_UP=1; int a;MotionEvent(int a){this.a=a;}int getActionMasked(){return a;}}
 static class KeyEvent{
   static final int KEYCODE_UNKNOWN=0,KEYCODE_ENTER=66,KEYCODE_NUMPAD_ENTER=160,KEYCODE_DPAD_CENTER=23,KEYCODE_BUTTON_A=96,KEYCODE_SPACE=62,ACTION_DOWN=0,ACTION_UP=1;
   int action,key,count; boolean cancel;KeyEvent(int a,int k){action=a;key=k;}
   boolean isSystem(){return key==4;} int getAction(){return action;}int getKeyCode(){return key;}int getRepeatCount(){return count;}boolean isCanceled(){return cancel;}
 }
 static class View {
   static final int VISIBLE=0;static final int IMPORTANT_FOR_ACCESSIBILITY_AUTO=0; static final int FOCUS_BEFORE_DESCENDANTS=0;
   int focusMode=-1,access=-1;ArrayDeque<Runnable> queue=new ArrayDeque<>();
   boolean enabled=true;void setEnabled(boolean e){enabled=e;}boolean isEnabled(){return enabled;}
   void cancelPendingInputEvents(){queue.clear();}void setPressed(boolean pressed){}
   void post(Runnable r){queue.add(r);}void drain(){while(!queue.isEmpty())queue.remove().run();}
   void setDescendantFocusability(int v){focusMode=v;}void setImportantForAccessibility(int v){access=v;}
   protected void dispatchDraw(Canvas c){} public boolean onTouchEvent(MotionEvent e){if(e.a==1)performClick();return true;}
   long delay;void postInvalidateDelayed(long ms){delay=ms;}void invalidate(){} int getWidth(){return 1280;} int getHeight(){return 720;}
   public boolean performClick(){return true;} void announceForAccessibility(String s){}
 }
 static class ViewGroup extends View {}
 static class Bitmap {boolean isRecycled(){return false;}}
 static class Picture {Bitmap source;void setImageBitmap(Bitmap b){source=b;}}
 static class Label {String s;int visible=-1;String getText(){return s;}void setVisibility(int v){visible=v;}}
 static class Title extends View{
   /* PRODUCTION_PHASE */
   Runnable firstFrame,continueToMenu;long loadingStarted;boolean artworkPresented,ready,consumed,touchStartedReady;int readyKey=KeyEvent.KEYCODE_UNKNOWN;
   Picture importedArtwork=new Picture(); String message; Font caption; Paint fallback=new Paint(); int drops;Title(Runnable c){continueToMenu=c;updateText();}
   void updateText(){message=ready?"Tap to continue":"Loading…";}void releaseArtwork(){drops++;}
"""
pre = pre.replace('/* PRODUCTION_PHASE */', re.search(r'private static final int LOADING_PHASE_MS\s*=\s*\d+;', title).group())
def extract(s, names): return '\n'.join(method(s,n) for n in names)
code = pre + extract(title,['presentArtwork200','dispatchDraw','ready','foreground202','onTouchEvent','handleKey199','performClick']) + r"""
 }
 static class MapImportState {static Object state;static Object snapshot(){return state;}}
 static class NativeSurface extends RenderProbe {
   int focus,shutdowns;void requestFocus(){focus++;}void shutdown(){shutdowns++;}
 }
 static class Host extends View{int removes;void removeView(Title t){removes++;}}
 static class ActivityProbe {
   static class LaunchTiming205 {
     static class Binding implements AutoCloseable {public void close(){}}
     static class Span implements AutoCloseable {public void close(){}}
     Binding bind(){return new Binding();} static Span span(String group,String name){return new Span();}
     static void note(String group,String detail){} void finish(){}
   }
   boolean launchTitleDrawn205=true; LaunchTiming205 launchTiming205=new LaunchTiming205();
   boolean launchDataReady199,launchRouted199,activityResumed,launchClosed199,restoreOptions199,optionsVisible,skipLaunchTap199;
   boolean importPromptShown160,installed=true,occupied; String dataRecoveryIssue="",notice="";
   int prepared,main,maps,watch,options,imports,pickers;ArrayDeque<Runnable> launchResults199=new ArrayDeque<>();
   NativeSurface game;Host root=new Host(),launchHost199=new Host();
   PreviewMusic launchMusic201=new PreviewMusic();
   Title launchTitle199=new Title(this::dismissLaunch199);
   boolean importsCurrent160(){return installed;}boolean ready(){return installed;}boolean busy(){return occupied;}
   void showMapImportMenu(){maps++;game=new NativeSurface();}void watchMapImport(){watch++;}
   void startTitle(){main++;game=new NativeSurface();}void showHome(){options++;optionsVisible=true;root.post(()->{if(optionsVisible)launchReady199();});}
   void showRequiredImportDialog160(){imports++;}
   void paint(){launchTitle199.dispatchDraw(new Canvas());launchTitle199.dispatchDraw(new Canvas());}
   void tap(){Title t=launchTitle199;t.onTouchEvent(new MotionEvent(0));t.onTouchEvent(new MotionEvent(1));}
   void active(){activityResumed=true;launchDataReady199=true;routeLaunch199();}
"""
cover_hold = re.search(r'\|\| (\(launchCover199 && !launchFramePending199\))',loop).group(1)
frame_delta = re.search(r'\bdt = (launchCover199[^;]+);',loop).group(1)
code += extract(activity,['routeLaunch199','launchMenuPresented199','launchReady199','dismissLaunch199','nativeFailure']) + r"""
 }
 static class RenderProbe {
   boolean launchCover199=true,launchFramePending199=true,activeGame,foreground=true,surface=true;
   String page="main",failure=""; Art art=new Art();
   static class Art{String path;int reads;byte[] read(String path){this.path=path;reads++;return new byte[]{1};}}
   static class NativeBridge{static int channel;static boolean looping;static void sound(byte[] clip,int ch,boolean loop){channel=ch;looping=loop;}}
   long lastTime;int frames,ticks,music,notified;double elapsed;
   void enqueue(Runnable r){r.run();}void music(String phase){music++;}
   void frame(long frame){
     if(!surface || !foreground || COVER_HOLD)return;
     double now=frame,dt=DELTA;
     lastTime=frame;if(!launchCover199)ticks++;elapsed+=dt;frames++;
     if(launchFramePending199){launchFramePending199=false;notified++;}
   }
""".replace('COVER_HOLD',cover_hold).replace('DELTA',frame_delta)
code += re.search(r'private static final String MENU_PRESS = "[^"]+";',surface).group() + '\n'
code += extract(surface,['revealLaunch199','sfx']) + r"""
 }
 public static void main(String[] args){
   for(boolean importedFont:new boolean[]{false,true}){
     Title flash=new Title(()->{});if(importedFont)flash.caption=new Font();
     SystemClock.ms=12345;flash.presentArtwork200(new Bitmap(),null);
     for(int t:new int[]{0,749,750,1499,1500,2249,2250,2999,3000}){
       SystemClock.ms=12345+t;Canvas c=new Canvas();flash.dispatchDraw(c);
       int phase=t%1500;yes(c.captions==(phase<750?1:0),"loading blink "+t);
       yes(flash.delay==(phase<750?750-phase:1500-phase),"next redraw "+t);
     }
     flash.ready();flash.delay=-1;Canvas c=new Canvas();flash.dispatchDraw(c);
     yes(c.captions==1&&flash.delay==-1,"ready caption stays readable and stops scheduling draws");
   }
   ActivityProbe early=new ActivityProbe();early.launchTitleDrawn205=false;early.active();
   yes(early.main==0&&!early.launchRouted199,"ready data still waits for first title draw");
   early.launchTitleDrawn205=true;early.routeLaunch199();yes(early.main==1,"title draw completes the other half of startup");
   ActivityProbe a=new ActivityProbe();
   Title t=a.launchTitle199;
   a.paint();t.drain();yes(a.prepared==0&&!t.artworkPresented,"no preparation before title decision");
   Bitmap edition=new Bitmap();t.presentArtwork200(edition,()->a.prepared++);
   yes(t.artworkPresented&&t.message.equals("Loading…")&&t.importedArtwork.source==edition,"loading label on the imported artwork");a.paint();
   yes(a.prepared==0,"first paint happens before preparation");t.drain();a.paint();t.drain();
   yes(a.prepared==1,"exactly one asynchronous preparation");
   a.routeLaunch199();yes(a.main==0,"no assets yet");
   a.launchDataReady199=true;a.routeLaunch199();yes(a.main==0,"no route while paused");
   a.active();a.active();yes(a.main==1,"one underlying menu initialization");
   t.onTouchEvent(new MotionEvent(0));t.handleKey199(new KeyEvent(0,66));
   a.launchMenuPresented199(new NativeSurface());yes(!t.ready,"stale renderer completion ignored");
   a.launchMenuPresented199(a.game);a.launchMenuPresented199(a.game);yes(t.message.equals("Tap to continue"),"ready after current renderer presents");
   t.onTouchEvent(new MotionEvent(1));t.handleKey199(new KeyEvent(1,66));yes(!t.consumed,"loading gestures crossing ready ignored");
   yes(t.handleKey199(new KeyEvent(0,20)),"direction captured");
   yes(!t.handleKey199(new KeyEvent(0,4)),"system back passes through");
   KeyEvent repeat=new KeyEvent(0,66);repeat.count=2;t.handleKey199(repeat);t.handleKey199(new KeyEvent(1,66));yes(!t.consumed,"repeated key cannot arm");
   KeyEvent release=new KeyEvent(1,66);release.cancel=true;t.handleKey199(new KeyEvent(0,66));t.handleKey199(release);yes(!t.consumed,"cancelled key ignored");
   t.handleKey199(new KeyEvent(0,23));t.handleKey199(new KeyEvent(1,23));yes(a.launchTitle199==null,"DPAD center accepted after ready");
   yes(a.main==1&&a.game.art.reads==1&&a.game.focus==1&&a.launchHost199.removes==1&&t.drops==1,"reveals same game with one press");
   yes(a.game.art.path.equals("sound/glue/mousedown2.wav")&&RenderProbe.NativeBridge.channel==61&&!RenderProbe.NativeBridge.looping,"ordinary menu WAV plays once on effects channel 61");
   yes(a.root.focusMode==0&&a.root.access==0,"restore descendant focus and accessibility");
   yes(!t.performClick(),"repeat accessibility click ignored");
   for(int input:new int[]{0,1,66,160,23,96,62}){
     ActivityProbe each=new ActivityProbe();each.active();each.launchMenuPresented199(each.game);Title view=each.launchTitle199;
     if(input==0)each.tap();else if(input==1)view.performClick();else{view.handleKey199(new KeyEvent(0,input));view.handleKey199(new KeyEvent(1,input));}
     yes(each.game.art.reads==1&&!view.performClick()&&each.game.art.reads==1,"one press through input "+input);
   }
   ActivityProbe background=new ActivityProbe();background.active();background.launchMenuPresented199(background.game);Title bg=background.launchTitle199;
   bg.onTouchEvent(new MotionEvent(0));bg.handleKey199(new KeyEvent(0,96));bg.post(()->bg.performClick());bg.foreground202(false);
   yes(!bg.performClick()&&bg.queue.isEmpty()&&background.game.art.reads==0,"paused access and posted tap suppressed");
   bg.foreground202(true);bg.onTouchEvent(new MotionEvent(1));bg.handleKey199(new KeyEvent(1,96));
   yes(!bg.consumed&&background.game.art.reads==0,"gesture spanning pause does not activate");background.tap();
   yes(background.game.art.reads==1,"fresh tap after resume");
   ActivityProbe restored=new ActivityProbe();restored.skipLaunchTap199=true;restored.active();restored.launchMenuPresented199(restored.game);
   yes(restored.launchTitle199==null&&restored.game.art.reads==0,"warm restore has no user press");
   ActivityProbe failed=new ActivityProbe();failed.active();NativeSurface failing=failed.game;failed.nativeFailure(new NativeSurface(),"stale");
   yes(failed.game==failing&&failed.options==0,"stale runtime error ignored");
   failed.nativeFailure(failing,"Archive unavailable");failed.root.drain();
   yes(failing.shutdowns==1&&failed.game==null&&failed.notice.equals("Archive unavailable")&&failed.options==1&&failed.launchTitle199.ready,"current runtime error exposes App Options");
   failed.tap();yes(failed.launchTitle199==null,"error state can continue");
   ActivityProbe fresh=new ActivityProbe();fresh.installed=false;fresh.active();fresh.root.drain();
   yes(fresh.launchTitle199.ready&&fresh.game==null&&fresh.options==1&&fresh.imports==0,"first-run options ready without old data or early prompt");
   fresh.tap();fresh.root.drain();yes(fresh.imports==1,"original import prompt after tap");
   ActivityProbe old=new ActivityProbe();old.restoreOptions199=true;old.skipLaunchTap199=true;old.active();old.root.drain();
   yes(old.options==1&&old.launchTitle199==null&&old.main==0,"previously visited options resume without a second tap");
   ActivityProbe p=new ActivityProbe();p.launchResults199.add(()->p.pickers++);p.routeLaunch199();
   yes(p.pickers==0,"picker waits for data");MapImportState.state=new Object();p.active();p.active();MapImportState.state=null;
   yes(p.maps==1&&p.watch==1&&p.pickers==1&&p.main==0,"map import and deferred picker delivered once");
   ActivityProbe destroyed=new ActivityProbe();destroyed.launchClosed199=true;destroyed.active();destroyed.launchReady199();
   yes(!destroyed.launchRouted199&&!destroyed.launchTitle199.ready,"late callbacks after destruction ignored");
   RenderProbe r=new RenderProbe();r.foreground=false;r.frame(1);yes(r.notified==0,"no ready while renderer is paused");
   r.foreground=true;r.frame(2);for(long i=3;i<10003;i++)r.frame(i);
   yes(r.notified==1&&r.frames==1&&r.ticks==0&&r.elapsed==0&&r.music==0,"one zero-time menu preview then ten seconds of frozen animation");
   r.revealLaunch199(true);r.revealLaunch199(true);r.frame(10004);yes(r.music==0&&r.ticks==1&&r.elapsed==0&&r.art.reads==1,"reveal once with no time jump or music restart");
   RenderProbe nonmenu=new RenderProbe();nonmenu.page="custom";nonmenu.revealLaunch199(true);yes(nonmenu.art.reads==0,"map import does not play a title press");
   RenderProbe suspended=new RenderProbe();suspended.foreground=false;suspended.revealLaunch199(true);yes(suspended.art.reads==0,"render suspension drops pending press");
   r.frame(10020);yes(r.elapsed==16&&r.notified==1,"normal clock resumes on second presented menu frame");
   System.out.println("PASS "+checked+" startup behavior checks");
 }
}
"""
with tempfile.TemporaryDirectory() as directory:
    path=Path(directory); (path/'StartupTest.java').write_text(code)
    home=os.environ.get('JAVA_HOME')
    jdk=Path(home)/'bin' if home else next((root/'.tools').glob('jdk*/bin'),Path('/usr/bin'))
    javac=shutil.which('javac') or str(jdk/'javac')
    java=shutil.which('java') or str(jdk/'java')
    subprocess.run([javac, '-encoding','UTF-8',str(path/'StartupTest.java')],check=True)
    subprocess.run([java,'-cp',str(path),'StartupTest'],check=True)
