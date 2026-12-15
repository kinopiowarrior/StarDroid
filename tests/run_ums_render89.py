#!/usr/bin/env python3
"""Render production UMS board/Draw UI with original local artwork and AWT Canvas."""
from pathlib import Path
import argparse,hashlib,json,os,re,shutil,subprocess

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('--extractor',type=Path,required=True);a=p.parse_args()
out=root/'build-native/ums-render89';out.mkdir(parents=True,exist_ok=True);assets=out/'assets'
src=root/'app/src/main/java/org/openbw/androidtest';base=root/'build-native/menu76'
if not (base/'classes').is_dir():raise SystemExit('Prepare the existing menu76 AWT drawing fixtures first.')
shutil.copytree(base/'android',out/'android',dirs_exist_ok=True)
names=['game/tfontgam.pcx','game/tminimap.pcx','tileset/badlands.wpe','rez/gluscore.bin']
names += [prefix+'font'+size+'.fnt' for prefix in ['font/','files/font/'] for size in ['8','10','14','16','16x']]
for key in ['tv','zv','pv','td','zd','pd']:
    names += ['glue/score'+key+'/'+name for name in ['pmain.pcx','pinset.pcx','scorebox.pcx','untab.pcx','iscore.grp']]
    names += ['glue/pal'+key+'/'+name for name in ['backgnd.pcx','tfont.pcx','teffect.pcx']]
for slot,archive in enumerate(['STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq']):
    for name in names:
        target=assets/str(slot)/name;target.parent.mkdir(parents=True,exist_ok=True)
        result=subprocess.run([str(a.extractor),str(a.data/archive),name,str(target)],capture_output=True)
        if result.returncode:target.unlink(missing_ok=True)
paint=out/'android/graphics/Paint.java';code=paint.read_text();code=code.replace('public class Paint{','public class Paint{public enum Style{FILL,STROKE}public void setStyle(Style s){}')
paint.write_text(code,encoding='utf-8')
canvas=out/'android/graphics/Canvas.java';code=canvas.read_text()
code=code.replace('public void drawBitmap(Bitmap b,float x,float y,Paint p){','public void drawBitmap(Bitmap b,float x,float y,Paint p){filter(p);').replace('public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){','public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){filter(p);')
code=code.replace('public int save(){','private void filter(Paint p){g.setRenderingHint(RenderingHints.KEY_INTERPOLATION,p!=null&&p.filtered?RenderingHints.VALUE_INTERPOLATION_BILINEAR:RenderingHints.VALUE_INTERPOLATION_NEAREST_NEIGHBOR);}public int save(){')
canvas.write_text(code,encoding='utf-8')
bridge=(base/'org/openbw/androidtest/NativeBridge.java').read_text().replace('static Path root;','static String board="";static boolean timer;static String text(int query){return query==15?board:"";}static int value(int query,int arg){return query==32&&timer?1:0;}static Path root;')
testdir=out/'org/openbw/androidtest';testdir.mkdir(parents=True,exist_ok=True);(testdir/'NativeBridge.java').write_text(bridge,encoding='utf-8')
(testdir/'NativeHud.java').write_text('''package org.openbw.androidtest;import java.util.*;import android.graphics.*;
final class NativeHud {
 static final int WORLD_BOTTOM=376;final int[] palette;final NativeArt.Font small,large;
 NativeHud(NativeArt art){NativeArt.PCX colors=art.pcx("game/tfontgam.pcx",false,-1);palette=colors.palette.clone();byte[] wpe=art.read("tileset/badlands.wpe");for(int i=0;i<256;i++)palette[i]=Color.rgb(wpe[i*4]&255,wpe[i*4+1]&255,wpe[i*4+2]&255);small=art.font("10",colors,palette,0);large=art.font("16",colors,palette,1);}
 static int number(String[] f,int i,int fallback){try{return Integer.parseInt(f[i]);}catch(Exception e){return fallback;}}
}
''',encoding='utf-8')
surface=(src/'NativeSurface.java').read_text(encoding='utf-8')
def method(name):
    start=re.search(r'^  private [^\n]+\b'+name+r'\(',surface,re.M).start();brace=surface.index('{',start);depth=1;end=brace+1
    while depth:
        if surface[end]=='{':depth+=1
        elif surface[end]=='}':depth-=1
        end+=1
    return surface[start:end]
methods='\n'.join(method(n) for n in ['scenarioPlayerName','scenarioLabel','drawScenarioLeaderboard','controlGroupScale','controlGroupRows'])
harness=r'''package org.openbw.androidtest;
import android.graphics.*;import java.nio.file.*;import java.util.*;import javax.imageio.ImageIO;import org.json.*;
public final class UmsRender89Test {
 static int checks;static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
 NativeArt art;NativeHud hud,leaderboardHud;String leaderboardWire="",selectedProfile="Local player";UmsLeaderboard leaderboard;int[]leaderboardColors=new int[12];
 int logicalWidth=640,groupPercent=100,resourcePercent=100,descriptionPercent=100,commandPercent=100,touchPercent=100;Paint paint=new Paint();boolean replayGame;Map<Integer,String>replayNames=new HashMap<Integer,String>();
 MatchSetup customSetup=new MatchSetup(false);JSONObject currentMission;Roster nearby;Campaign campaign=new Campaign();Controls controls=new Controls();
 static class Roster {String[] names=new String[8];int[] occupants=new int[8];}
 static class Campaign {String text(int id){return id==1?"\u0003Defense challenge":id==2?"A deliberately long custom leaderboard title that must fit":"";}}
 static class Controls {boolean controlGroups;int selectionButton;}
''' + methods + r'''
 static int differences(Bitmap a,Bitmap b,int l,int t,int r,int z){int n=0;for(int y=t;y<z;y++)for(int x=l;x<r;x++)if(a.image.getRGB(x,y)!=b.image.getRGB(x,y))n++;return n;}
 static void board(UmsRender89Test h,Path output,int index)throws Exception {
  Bitmap image=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);h.drawScenarioLeaderboard(new Canvas(image));int painted=0;
  float safeBottom=Math.min(368,480-126*h.commandPercent/100f-8),safeRight=640-8-(h.controls.selectionButton==2?44*h.touchPercent/100f+8:0);
  for(int y=0;y<480;y++)for(int x=0;x<640;x++)if((image.image.getRGB(x,y)>>>24)!=0){painted++;check(y<safeBottom&&x<safeRight,"Board overlaps lower HUD/right-side touch controls");check(y>=6+24*h.resourcePercent/100f,"Board overlaps resources");}
  check(painted>1000,"Board did not render");ImageIO.write(image.image,"png",output.resolve("leaderboard-"+index+".png").toFile());
 }
 public static void main(String[] args)throws Exception {
  NativeBridge.root=Paths.get(args[0]);Path output=Paths.get(args[1]);PortText.load(Files.newInputStream(Paths.get(args[2])));PortText.select("en");
  NativeArt art=new NativeArt();UmsRender89Test h=new UmsRender89Test();h.art=art;h.hud=new NativeHud(art);h.nearby=new Roster();
  for(int i=0;i<8;i++){h.nearby.names[i]="Player "+(i+1);h.nearby.occupants[i]=i;}
  for(int mode=0;mode<4;mode++) {
   h.controls.controlGroups=mode>=1;h.controls.selectionButton=mode>=2?2:1;h.groupPercent=mode>=2?150:100;h.resourcePercent=mode>=2?150:100;h.descriptionPercent=mode>=2?150:100;h.commandPercent=mode>=2?120:100;h.touchPercent=mode>=2?150:100;
   NativeBridge.timer=mode>=1;StringBuilder wire=new StringBuilder((mode==3?"40\t2\t4294967295":"20\t1\t0"));
   for(int i=0;i<8;i++)wire.append('\n').append(i).append('\t').append(i).append('\t').append(8589934590L-i*100000L);
   NativeBridge.board=wire.toString();NativeArt.setSmoothGraphics(mode%2==0);board(h,output,mode);
  }
  char[] chars=new char[65536];Arrays.fill(chars,'W');long started=System.nanoTime();String fitted=h.scenarioLabel(new String(chars),100);
  check(h.hud.small.measure(fitted)<=100,"Long title exceeds its column");check(System.nanoTime()-started<5000000000L,"Long title fitting takes unbounded quadratic time");
  String raw="1\t2400\n1\t1\t0\t1\t2\t3\t4\t5\t6\t7\t8\t9\t10\t11\t12\t13\t0\t3\t5\t";
  for(int race=0;race<3;race++) {
   NativeResults draw=new NativeResults(art,race,3,raw),defeat=new NativeResults(art,race,false,raw);draw.animationElapsed=defeat.animationElapsed=1000;draw.progress=defeat.progress=1;
   Bitmap actual=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888),lost=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);draw.draw(new Canvas(actual),0);defeat.draw(new Canvas(lost),0);
   NativeArt.Widget title=draw.layout.get(2);int total=differences(actual,lost,0,0,640,480),heading=differences(actual,lost,title.x,title.y,title.x+title.w,title.y+title.h);
   check(draw.outcome==3&&!draw.won&&total>0&&total==heading,"Draw title must differ without changing score artwork/data");
   ImageIO.write(actual.image,"png",output.resolve("draw-"+race+".png").toFile());
  }
  System.out.println("PASS "+checks+" production UMS rendering checks;4 leaderboard layouts,3 Draw screens, original fonts/colors, UI size/control bounds");
 }
}
'''
(testdir/'UmsRender89Test.java').write_text(harness,encoding='utf-8')
java=Path(os.environ['JAVA_HOME'])/'bin'/('java.exe' if os.name=='nt' else 'java') if os.environ.get('JAVA_HOME') else shutil.which('java')
if not java:raise SystemExit('Set JAVA_HOME to a JDK before running this test.')
compiler=Path(java).with_name('javac.exe' if os.name=='nt' else 'javac');jar=root/'build-native/json-20240303.jar'
production=[src/(n+'.java') for n in ['NativeArt','NativeGlue','NativeResults','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','MatchSetup','UmsLeaderboard']]
files=list((out/'android').rglob('*.java'))+list(testdir.glob('*.java'))+production
classpath=os.pathsep.join(map(str,[out/'classes',base/'classes',jar]))
subprocess.run([str(compiler),'-encoding','UTF-8','--release','8','-cp',classpath,'-d',str(out/'classes'),*map(str,files)],check=True)
run=subprocess.run([str(java),'-Djava.awt.headless=true','-cp',classpath,'org.openbw.androidtest.UmsRender89Test',str(assets),str(out),str(root/'app/src/main/assets/native/ui-languages.tsv')],text=True,encoding='utf-8',capture_output=True,timeout=60)
print(run.stdout+run.stderr,end='');run.check_returncode()
report={'passed':True,'physicalAndroid':False,'renderer':'Production Java methods, AWT Canvas shim and imported original artwork','output':run.stdout.strip(),'images':[x.name for x in sorted(out.glob('*.png'))],'sourceSha256':{str(f.relative_to(root)):hashlib.sha256(f.read_bytes()).hexdigest() for f in production+[src/'NativeSurface.java',Path(__file__)]}}
(root/'validation/ums-render89.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
