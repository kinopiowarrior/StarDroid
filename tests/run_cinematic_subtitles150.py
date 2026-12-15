#!/usr/bin/env python3
"""Exercise imported film captions with production locale routing and movie geometry."""
from pathlib import Path
import argparse,ast,hashlib,importlib.util,json,shutil,subprocess,textwrap
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['generation','java-home','json-jar','output']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/cinematic-subtitles150.json')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 generation=a.generation.resolve();shutil.rmtree(out/'fixtures',ignore_errors=True)
 film=generation/'hd2/smk/starintr.webm'
 subprocess.run(['ffmpeg','-v','error','-threads','1','-ss','12.5','-i',str(film),'-frames:v','1','-threads','1','-y',str(out/'owned-frame150.png')],check=True)
 # Retain the existing AWT Canvas adapter, adding only a bounded host text-layout
 # adapter. Android StaticLayout/MediaPlayer/MediaCodec are not simulated as proof
 # of device behavior: host checks cover production parsing, routing and bounds.
 adapter=(ROOT/'tests/run_ui113.py').read_text();start=adapter.index(' tree=ast.parse(');end=adapter.index(" sources['android/os/SystemClock.java']",start)
 env={'ROOT':ROOT,'SRC':SRC,'ast':ast};exec(compile(textwrap.dedent(adapter[start:end]),'<retained Canvas adapter>','exec'),env)
 sources={n:s for n,s in env['sources'].items() if n.startswith('android/')}
 sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('public void setTextSize(', 'public void setShadowLayer(float a,float b,float c,int d){}public void setTextSize(')
 sources['android/text/TextPaint.java']='package android.text;public class TextPaint extends android.graphics.Paint {public TextPaint(int flags){super(flags);}}'
 sources['android/text/TextUtils.java']='package android.text;public class TextUtils {public enum TruncateAt{END}}'
 sources['android/text/TextDirectionHeuristics.java']='package android.text;public class TextDirectionHeuristics {public static final Object FIRSTSTRONG_LTR=new Object();}'
 sources['android/text/Layout.java']='package android.text;public class Layout {public enum Alignment{ALIGN_CENTER}public static final int BREAK_STRATEGY_SIMPLE=0;}'
 sources['android/text/StaticLayout.java']='''package android.text;
import java.util.*;import android.graphics.*;
public class StaticLayout extends Layout {
 public static String lastDrawn="";final String original;final TextPaint paint;final int width,height;final List<String> lines;
 StaticLayout(String text,TextPaint paint,int width,int max){this.original=text;this.paint=paint;this.width=width;lines=new ArrayList<>();
  for(String paragraph:text.split("\\n",-1)){String remaining=paragraph;while(!remaining.isEmpty()){int end=remaining.length();
   if(paint.measureText(remaining)>width){end=0;for(int i=0;i<remaining.length();){int next=i+Character.charCount(remaining.codePointAt(i));if(paint.measureText(remaining.substring(0,next))>width&&end>0)break;end=next;i=next;}int blank=remaining.lastIndexOf(' ',end);if(blank>0)end=blank;}
   lines.add(remaining.substring(0,end));remaining=remaining.substring(end).trim();}}
  while(lines.size()>max)lines.remove(lines.size()-1);if(lines.isEmpty())lines.add("");height=(int)Math.ceil(lines.size()*paint.getTextSize()*1.2);}
 public int getHeight(){return height;}
 public void draw(Canvas canvas){lastDrawn=original;float y=paint.getTextSize();for(String line:lines){canvas.drawText(line,(width-paint.measureText(line))/2,y,paint);y+=paint.getTextSize()*1.2f;}}
 public static class Builder {String text;TextPaint paint;int width,max=100;private Builder(String s,int start,int end,TextPaint p,int w){text=s.substring(start,end);paint=p;width=w;}
  public static Builder obtain(String s,int start,int end,TextPaint p,int w){return new Builder(s,start,end,p,w);}public Builder setAlignment(Alignment a){return this;}public Builder setIncludePad(boolean b){return this;}public Builder setTextDirection(Object o){return this;}public Builder setBreakStrategy(int n){return this;}public Builder setMaxLines(int n){max=n;return this;}public Builder setEllipsize(TextUtils.TruncateAt e){return this;}public StaticLayout build(){return new StaticLayout(text,paint,width,max);}}
}'''
 sources['org/openbw/androidtest/NativeBridge.java']='''package org.openbw.androidtest;import android.graphics.*;class NativeBridge {
 static byte[] archiveText(String p){throw new AssertionError("No core archive needed for this caption test");}
 static int[] movieOpen(byte[] b,boolean a){return new int[]{1,320,200,100,50,5000};}static int[] movieOpenAsset(int slot,String p,boolean a){return movieOpen(null,a);}static void movieFrame(int id,double t,boolean loop,Bitmap b){}static void movieClose(int id){}
}'''
 sources['org/openbw/androidtest/NearbyProtocol.java']='package org.openbw.androidtest;class NearbyProtocol {static final int MAX_MAP=64*1024*1024;}'
 sources['org/openbw/androidtest/NativeMapArchive.java']='package org.openbw.androidtest;class NativeMapArchive {static void inspect(java.io.File f,long max){throw new AssertionError("Unexercised map-import boundary");}}'
 sources['org/openbw/androidtest/RemasteredArt.java']='''package org.openbw.androidtest;class RemasteredArt {static boolean hdEnabled;static java.io.File hdFile;static boolean enabled(){return hdEnabled;}static java.io.File file(String path){return hdFile;}}'''
 sources['org/openbw/androidtest/ClassicMovies140.java']='''package org.openbw.androidtest;class ClassicMovies140 {static class Info{int width=320,height=200,duration=5000;}static Info info(java.io.File file){return new Info();}static Info infoCinematic149(java.io.File file){return new Info();}}'''
 sources['org/openbw/androidtest/CinematicAudio144.java']='''package org.openbw.androidtest;class CinematicAudio144 {static int position;CinematicAudio144(java.io.File file){}int positionMs(){return position;}void sync(boolean p,float g,boolean ready){}boolean completed(){return false;}void close(){}}'''
 sources['org/openbw/androidtest/Hd2Movie.java']='''package org.openbw.androidtest;import android.graphics.*;class Hd2Movie {
 static boolean ready=true;static int hdWidth=1280,hdHeight=520;final boolean hd;Hd2Movie(java.io.File f,int w,int h){hd=f.getName().equals("hd.webm");}Hd2Movie(java.io.File f,int w,int h,boolean a){this(f,w,h);}Hd2Movie(java.io.File f,int w,int h,boolean a,boolean b){this(f,w,h);}
 boolean failed(){return false;}boolean hasFrame(){return !hd||ready;}long durationMs(){return 5000;}int displayWidth(){return hd?hdWidth:320;}int displayHeight(){return hd?hdHeight:200;}void prepareFrame(double time,boolean loop){}boolean prepareHandoffFrame(double t,boolean l){return true;}void close(){}
 boolean draw(Canvas canvas,float x,float y,float w,float h,double time,boolean loop,Paint p){if(hd&&!ready)return false;Paint fill=new Paint();fill.setColor(hd?0xff304858:0xff354a42);canvas.drawRect(x,y,x+w,y+h,fill);return true;}
}'''
 spec=importlib.util.spec_from_file_location('extract150',ROOT/'tests/run_lobby_ui94.py');extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
 art=(SRC/'NativeArt.java').read_text();begin=art.index('  static final class Movie implements AutoCloseable {');end=art.index('\n  final Map<String, byte[]> bytes',begin)
 sources['org/openbw/androidtest/NativeArt.java']='package org.openbw.androidtest;import android.graphics.*;class NativeArt {static final Paint PIXELS=new Paint();static Paint bitmapPaint(Paint p){return p;}static String normal(String s){return s==null?"":s.toLowerCase(java.util.Locale.ROOT).replace((char)92,(char)47);}\n'+art[begin:end]+'\n}'
 surface=(SRC/'NativeSurface.java').read_text();begin=surface.index('      c.save(); c.translate(FrontendViewport131.left(frontendWidth131), 0);',surface.index('} else if (page.equals("movie")) {'))
 end=surface.index('      add(frontendBounds131(), this::finishCinematic, true);',begin)
 draw=surface[begin:end]
 close=extract.method(surface,'closeCinematic144').replace('private void','void')
 sources['org/openbw/androidtest/MovieSurface150.java']='package org.openbw.androidtest;import android.graphics.*;class MovieSurface150 {NativeArt.Movie cinematic;CinematicSubtitles150 cinematicSubtitles150=CinematicSubtitles150.EMPTY;Runnable cinematicDone;double clock,cinematicStart;float frontendWidth131;void draw(Canvas c){'+draw+'}\n'+close+'\n}'
 production=[SRC/(n+'.java')for n in 'CinematicSubtitles150 GameLocales149 LocaleAvailability150 InstalledLanguageKeys149 GameLanguage NativeScenarioText NativeMapInfo MapExpansion116 PortText StockText143 ClassicLayouts140 NativeData ProjectFiles CampaignData CampaignCatalog FrontendViewport131'.split()]
 tracked=production+[SRC/'NativeArt.java',SRC/'NativeSurface.java',SRC/'CinematicAudio144.java',Path(__file__),ROOT/'tests/CinematicSubtitles150Test.java']+[ROOT/'tests'/n for n in ['run_ui113.py','run_results46.py','run_menu_recovery.py','run_lobby_ui94.py']]+[ROOT/'app/src/main/assets/native/ui-languages.tsv']
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 assets={str(f.relative_to(generation)):sha(f)for f in generation.glob('locales/*/assets/smk/*.srt')}
 assets[str(film.relative_to(generation))]=sha(film)
 files=[]
 for name,body in sources.items():f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body);files.append(f)
 subprocess.run([str(a.java_home/'bin/javac'),'-encoding','UTF-8','--release','8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,files+production+[ROOT/'tests/CinematicSubtitles150Test.java'])],check=True)
 run=subprocess.run([str(a.java_home/'bin/java'),'-Xmx768m','-Djava.awt.headless=true','-cp',str(out/'classes')+':'+str(a.json_jar),'org.openbw.androidtest.CinematicSubtitles150Test',str(out),str(generation),str(ROOT/'app/src/main/assets/native/ui-languages.tsv')],text=True,capture_output=True)
 (out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode();result=json.loads(next(line[7:]for line in run.stdout.splitlines()if line.startswith('RESULT ')));assert result['passed']
 routing={'loadsOnMovieStart':'cinematicSubtitles150 = CinematicSubtitles150.load(path);'in extract.method(surface,'playCinematic'),'usesCapturedPresentationTime':'cinematic.cinematicPosition150()'in draw,'drawsAfterPicture':draw.index('cinematic.drawCinematic')<draw.index('cinematicSubtitles150.draw'),'closeResetsCaptions':'cinematicSubtitles150 = CinematicSubtitles150.EMPTY;'in close,'noAuthoredTextTranslation':'PortText.'not in (SRC/'CinematicSubtitles150.java').read_text(),'storyRenderingNotTouched':'cinematicSubtitles150'not in extract.method(surface,'drawStory')}
 assert all(routing.values());assert before=={n:sha(ROOT/n)for n in before},'Executed sources changed';assert assets=={n:sha(generation/n)for n in assets},'Owned scripts changed'
 report={'passed':True,'testedBuild':150,'result':result,'sourceSha256':before,'assetSha256':assets,'sourceRoutingChecks':routing,'physicalAndroidTested':False,'renders':{f.name:sha(f)for f in out.glob('subtitle150-*.png')},'scope':'Production SRT parser, production installed-locale catalogue/file resolution, extracted unchanged full Movie class and Surface movie draw/close methods. Actual English scripts and synthetic multilingual/malformed/missing/overlap fixtures. Bounded AWT text-layout/Canvas adapter and deterministic decoded-picture/audio-clock boundaries verify composition, captured timing, mode fallback and cleanup; Android codecs, device glyph fallback and real Android StaticLayout shaping are not claimed.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
