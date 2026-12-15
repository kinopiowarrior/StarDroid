#!/usr/bin/env python3
"""Exercise menu-only preparation, generation changes and all gameplay entry points."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile
from run_room_picker199 import method

root = Path(__file__).resolve().parents[1]
src = root/'app/src/main/java/org/openbw/androidtest'
surface = (src/'NativeSurface.java').read_text()
activity = (src/'MainActivity.java').read_text()
entries = {'startReplay(File': 'NativeBridge.replayOpen', 'prepareScrGame203(': 'initialize.call()',
           'openNearby(boolean': 'NativeBridge.configuredInit', 'loadMission152(': 'NativeBridge.init(',
           'loadSlot(int': 'NativeBridge.configuredInit', 'startSkirmish(int': 'NativeBridge.configuredInit'}
for name, engine_call in entries.items():
    body = method(surface, 'private void '+name)
    assert 0 <= body.index('prepareBattlefield204();') < body.index(engine_call), name
opening = method(surface, 'private void loop()')
assert opening.index('applyHd2Selection(true);') < opening.index('new NativeArt()')
assert opening.index('applyHd2Selection(true);') < opening.index('task.run();') < opening.index('drawSurface132(dt);')
start = method(activity, 'private void startTitle()')
assert start.index('new NativeSurface(') < start.index('game.resume();')
language = method(surface, 'private void loadArchives()')
assert language.index('if (!activity.consumeLaunchLanguages204(') < language.index('GameLocales149.inspectFresh150(')
preparation = method(activity, 'private void prepareLaunch199()')
assert preparation.index('launchLanguages204 = GameLocales149.inspectForMenu210(') < preparation.index('refreshLanguage()')
tests = """
import java.io.*;
public class MenuPrep {
 static class Activity {
   int warned; File hd2SpriteRoot(){return new File(".");} void hd2Unavailable(){warned++;}
 }
 static class Hd2SpritePack {
   static class Selection { File directory; boolean enabled; File renderDirectory(){return directory;} }
   static Selection value = new Selection(); static Selection selection(File f){return value;}
   static void setEnabled(File f,boolean on)throws IOException{value.enabled=on;}
 }
 static class NativeBridge {
   static int calls; static String last; static boolean enabled, works=true;
   static int setHd2Sprites(String dir, boolean on){calls++; last=dir; enabled=on; return works||dir.isEmpty()?1:0;}
 }
 static class NativeHud {
   Object race,portrait,page,previous; NativeHud(Object a,Object r,Object m,Object p){}
 }
 static class ClassicMovies140 {static void configure(File dir){}}
 static class AppDiagnostics {static void recordFailure(String m,IOException e){}}
 static class GameLocales149 {static class Selection{} static Selection current; static Selection inspect(File d,File g){return current;}}
 Activity activity=new Activity(); String preparedHd2Directory="",activeHd2Directory;
 boolean battlefieldSpritesPending204,activeGame,cinematicCatalogPending206; Object world,art,commandMaps,desktopHudHit;
 NativeHud hud; static class Hover{void cancel(){}} Hover commandHover=new Hover();
 java.util.Queue<Runnable> tasks=new java.util.ArrayDeque<>();
 Object gate=new Object(); boolean foreground; long lastTime;
 static class Overlay{static class Counter{void reset(){}} Counter counter=new Counter();} Overlay fpsOverlay161=new Overlay();
 static class Audio{void foreground(boolean active){}} Audio audio;
 boolean requireCurrentImports160(){return true;} void syncAudio(){}
 volatile GameLocales149.Selection launchLanguages204;
 boolean graphicsChangesAllowed133(){return true;} void refreshGraphicsMemory133(boolean b){}
 void refreshCascCinematics144(){} void releaseGraphicsCaches133(){} void allocateWorldBitmap(){} void applyInterfaceGraphicsPolicy(){}
 static int checks; static void check(boolean b){checks++;if(!b)throw new AssertionError("check "+checks);}
"""
for source, signature in [(surface,'private void applyHd2Selection(boolean'),(surface,'private void prepareBattlefield204()'),(surface,'void enqueue(Runnable'),(surface,'void resume()'),(activity,'boolean consumeLaunchLanguages204(')]:
    tests += method(source, signature) + '\n'
tests += """
 public static void main(String[] args){
   for(boolean on:new boolean[]{true,false}){
     NativeBridge.calls=0;
     MenuPrep game=new MenuPrep();Hd2SpritePack.value.directory=new File("generation1");Hd2SpritePack.value.enabled=on;
     game.resume();game.applyHd2Selection(true);game.tasks.remove().run();
     game.resume();game.tasks.remove().run();
     check(NativeBridge.calls==0 && game.battlefieldSpritesPending204);
     check(!game.activeHd2Directory.isEmpty()==on);
     game.prepareBattlefield204();game.prepareBattlefield204();
     check(NativeBridge.calls==1 && NativeBridge.enabled==on && NativeBridge.last.endsWith("generation1"));
     Hd2SpritePack.value.directory=new File("generation2");
     game.activeGame=true;game.resume();game.tasks.remove().run();
     check(NativeBridge.calls==2 && NativeBridge.last.endsWith("generation2"));
     game.activeGame=false;Hd2SpritePack.value.directory=null;game.resume();game.tasks.remove().run();
     check(NativeBridge.calls==3 && NativeBridge.last.isEmpty() && !game.battlefieldSpritesPending204);
     game.prepareBattlefield204();check(NativeBridge.calls==3);
   }
   NativeBridge.calls=0; Hd2SpritePack.value.directory=new File("damaged");Hd2SpritePack.value.enabled=true; NativeBridge.works=false;
   MenuPrep damaged=new MenuPrep();damaged.applyHd2Selection(true);
   check(damaged.activity.warned==0);damaged.prepareBattlefield204();
   check(damaged.activity.warned==1 && damaged.activeHd2Directory.isEmpty() && !Hd2SpritePack.value.enabled);
   check(NativeBridge.calls==2 && NativeBridge.last.isEmpty() && !damaged.battlefieldSpritesPending204);
   MenuPrep noPack=new MenuPrep();Hd2SpritePack.value.directory=null;NativeBridge.calls=0;
   noPack.applyHd2Selection(true);noPack.prepareBattlefield204();
   check(NativeBridge.calls==0 && !noPack.battlefieldSpritesPending204);
   MenuPrep app=new MenuPrep();GameLocales149.current=new GameLocales149.Selection();
   app.launchLanguages204=GameLocales149.current;check(app.consumeLaunchLanguages204(null,null));
   check(!app.consumeLaunchLanguages204(null,null));app.launchLanguages204=GameLocales149.current;
   GameLocales149.current=new GameLocales149.Selection();check(!app.consumeLaunchLanguages204(null,null));
   System.out.println("PASS "+checks+" preparation checks and six gameplay routes");
 }
}
"""
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)/'MenuPrep.java'
    path.write_text(tests)
    jdk = Path(os.environ.get('JAVA_HOME',str(root/'.tools/temurin17')))/'bin'
    java = shutil.which('java') or jdk/'java'
    subprocess.run([java, str(path)],check=True)
