#!/usr/bin/env python3
"""Exercise App Options actions and localized captions on the host."""
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

project=Path(__file__).resolve().parents[1]
src=project/'app/src/main/java/org/openbw/androidtest'
main=(src/'MainActivity.java').read_text()
screen=main[main.index('  private void showHome()'):main.index('    if(GameDataOperation.busy()) {', main.index('    button(panel, "Check for updates"'))]
start=screen.index('    if (!GameDataOperation.busy() && ready())')
buttons=screen[start:]
assert buttons.index('Return to main menu') < buttons.index('Check for updates')
settings=main[main.index('  private void showBattlefieldSprites('):main.index('  private void showRendererSettings(')]
assert settings.index('text(panel, "Graphic mode select"') < settings.index('String[] labels = {"Classic", "Remastered"}')
assert 'PortText.text("Registry")' in main
surface=(src/'NativeSurface.java').read_text()
assert 'fallbackMenu(c,"Registry"' in surface and 'glue.label(c, 9, null, true);' in surface
for path in src.rglob('*.java'):
 text=path.read_text()
 assert all(k not in text for k in ('"Content packs"','ContentPack198','selected-content-pack-v1','"gameplayPack"')),path
assert "'Registry',fontFor(w,registry.p)" in (project/'app/src/main/assets/game/title.js').read_text()
with TemporaryDirectory() as tmp:
 out=Path(tmp); pkg='package org.openbw.androidtest;'
 (out/'NativeArt.java').write_text(pkg+' class NativeArt { static class Widget {int flags; String text;} }')
 (out/'GameLocales149.java').write_text(pkg+' class GameLocales149 {static String installedText(String k){return null;} }')
 (out/'Labels.java').write_text(pkg+'''
import java.util.*; import java.nio.file.*; import java.io.*;
public class Labels {
 static boolean importBusy; boolean installed,suspended; boolean storageSuspendedGame;
 final List<String> rows=new ArrayList<>(); final Map<String,Runnable> actions=new HashMap<>();
 int menus,updates; int panel;
 void startTitle(){menus++;}
 class Update {void check(){updates++;}} final Update releaseUpdates=new Update();
 static class GameDataOperation {static boolean busy(){return importBusy;}}
 boolean busy(){return importBusy;} boolean ready(){return installed;}
 class Choice{void setEnabled(boolean b){}}
 Choice button(int p,String label,Runnable action){rows.add(label);actions.put(label,action);return new Choice();}
 void render() {
'''+buttons+''' }
 static void need(boolean ok){if(!ok)throw new AssertionError();}
 public static void main(String[] args)throws Exception {
  for(boolean i:new boolean[]{true,false}) for(boolean b:new boolean[]{false,true})
   for(boolean s:new boolean[]{true,false}){
    Labels l=new Labels(); l.installed=i; importBusy=b; l.storageSuspendedGame=s; l.render();
    String back=s?"Resume Game":"Return to main menu";
    need(l.rows.equals(i&&!b?Arrays.asList(back,"Check for updates"):Arrays.asList("Check for updates")));
    if(i&&!b){l.actions.get(back).run();need(l.menus==1);}
    l.actions.get("Check for updates").run();need(l.updates==1);
   }
  String[] locales={"en","ru","de","es","fr","zh","zh-TW","ko","ja"};
  List<String> keys=Arrays.asList("Registry","Graphic mode select","Return to main menu","Check for updates",
     "Room password: On","Room password: Off","Change password","Room password","Set room password",
     "Enter the room password","Incorrect password. Try again for %s.","Enter the password for %s.",
     "Host saved game","Save","Find","Host IPv4 address");
  Path data=Paths.get(args[0]);PortText.load(Files.newInputStream(data));int strings=0;
  for(String line:Files.readAllLines(data)){String[] cells=line.split("\\t",-1);if(!keys.contains(cells[0]))continue;
   need(cells.length==9);for(int i=0;i<9;i++){PortText.select(locales[i]);
    String label=cells[0].equals("Registry")?MenuLabels.forDialog("glulogin",9,"Select Player"):PortText.text(cells[0]);
    need(!cells[i].isEmpty() && label.equals(cells[i]));
    if(cells[0].contains("%s")){
     String room="R%2$s ひみつ";String result=String.format(Locale.ROOT,label,room);
     need(result.contains(room) && result.indexOf(room)==result.lastIndexOf(room));
    }strings++;}
  }need(strings==keys.size()*locales.length);
  System.out.println("PASS 8 App Options states, button order/actions, Registry, 144 localized labels and password prompts with literal room names");
 }
}
''')
 javabin=project/'.tools/jdk-17.0.21+9/bin'
 subprocess.run([javabin/'javac','--release','8','-encoding','UTF-8','-d',out,src/'MenuLabels.java',src/'PortText.java',*out.glob('*.java')],check=True)
 subprocess.run([javabin/'java','-cp',out,'org.openbw.androidtest.Labels',project/'app/src/main/assets/native/ui-languages.tsv'],check=True)
