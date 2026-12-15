#!/usr/bin/env python3
"""Render imported HD interface art with the production Java renderer on a host Canvas adapter."""
from pathlib import Path
import argparse, ast, json, os, subprocess, textwrap, hashlib, re, importlib.util
ROOT=Path(__file__).resolve().parents[1]; SRC=ROOT/'app/src/main/java/org/openbw/androidtest'

def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['classic-data','generation','java-home','json-jar','output','extractor']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--harness',type=Path,default=ROOT/'tests/RemasteredUiHarness.java.in')
 p.add_argument('--tested-build',type=int,default=127)
 p.add_argument('--presentation-assets',type=Path,help='Overlay locally extracted fonts and retail layout metadata')
 p.add_argument('--report',type=Path,default=ROOT/'validation/remastered-ui127.json');a=p.parse_args();a.harness=a.harness.resolve();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert not out.is_relative_to(ROOT),'Keep private assets and captures outside source'
 # Preserve the complete prior generation and add the newly imported presentation files.
 generation=a.generation.resolve()
 if a.presentation_assets:
  merged=out/'generation';merged.mkdir(exist_ok=True)
  for base in [generation,a.presentation_assets.resolve()]:
   for original in base.rglob('*'):
    if not original.is_file():continue
    relative=original.relative_to(base)
    if base!=generation and relative.parts[0].lower() not in ['font','sd','rez','locales','interstitials']:continue
    dest=merged/str(relative).lower();dest.parent.mkdir(parents=True,exist_ok=True)
    if dest.is_symlink():dest.unlink()
    if not dest.exists():dest.symlink_to(original)
  generation=merged
 # Decode real frames separately. The Java adapter still exercises production
 # geometry, layering, tint, and typography; it does not pretend to be Android's codec.
 movies=out/'movies';movies.mkdir(exist_ok=True)
 for folder in ['hd2/glue','glue','interstitials','hd2/portrait']:
  for movie in sorted((generation/folder).rglob('*.webm')):
   if folder=='hd2/portrait' and movie.relative_to(generation/folder).as_posix() not in ['tmarine/tmafid00.webm','utassadar/utafid00.webm','ukerr/ukefid00.webm','tdugal/udgfid00.webm']:continue
   relative=movie.relative_to(generation);frame=movies/str(relative).replace('.webm','.png');frame.parent.mkdir(parents=True,exist_ok=True)
   if frame.is_file():continue
   probe=json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries','stream=codec_name','-of','json',str(movie)],text=True))
   codec='libvpx' if probe['streams'][0]['codec_name']=='vp8' else 'libvpx-vp9'
   seek=['-ss','0'] if folder!='interstitials' or movie.stem.endswith('5') else ['-ss','3']
   subprocess.run(['ffmpeg','-v','error','-threads','1','-c:v',codec,'-i',str(movie),*seek,'-frames:v','1','-threads','1','-y',str(frame)],check=True)
   if not frame.is_file():subprocess.run(['ffmpeg','-v','error','-threads','1','-c:v',codec,'-i',str(movie),'-frames:v','1','-threads','1','-y',str(frame)],check=True)

 targets={'game/'+r+n+'.pcx' for r in 'ztp' for n in ['console','conover','pbrempt','pbrfull']}
 targets|={'unit/cmdbtns/ticon.pcx','game/tfontgam.pcx','unit/cmdbtns/cmdicons.grp','arr/portdata.dat','arr/portdata.tbl','game/icons.grp','font/font.gid','rez/stat_txt.tbl','rez/statdata.bin','tileset/badlands.wpe'}
 targets|={'unit/wirefram/'+n+'.grp' for n in ['wirefram','grpwire','tranwire']}
 targets|={'unit/cmdbtns/'+r+'cmdbtns.grp' for r in 'ztp'}|{'dlgs/'+r+'.grp' for r in ['zerg','terran','protoss']}|{'rez/statbtn'+r+'.bin' for r in 'ztp'}
 targets|={prefix+'font'+size+'.fnt' for prefix in ['font/','files/font/'] for size in ['8','10','12','14','16','16x','32','50']}
 targets|={'glue/'+pal+'/'+n+'.pcx' for pal in ['palnl','palmm','palrz','palrt','palrp','palcs','palpc','paltc','palzc'] for n in ['backgnd','tfont','teffect']}
 targets|={'rez/'+n+'.bin' for n in ['glumain','glurdyz','glurdyt','glurdyp','glucmpgn','gluexpcmpgn']}
 targets|={'glue/readyt/starton.smk','glue/title/title.pcx','rez/gluscore.bin'}
 targets|={'glue/pal'+r+outcome+'/'+n+'.pcx' for r in 'ztp' for outcome in 'vd' for n in ['backgnd','tfont','teffect']}
 targets|={'glue/score'+r+outcome+'/'+n for r in 'ztp' for outcome in 'vd' for n in ['pmain.pcx','pinset.pcx','scorebox.pcx','untab.pcx','iscore.grp']}
 if (a.presentation_assets or generation).is_dir():
  for script in (a.presentation_assets or generation).rglob('*_hd.txt'):
   targets|={x.decode('utf8').replace('\\','/').lower() for x in re.findall(rb'(?:BACKGROUND|FONTCOLOR) ([^>]+)',script.read_bytes())}
 for slot,archive in enumerate(['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']):
  extra=set()
  for name in sorted(targets):
   dest=out/'classic'/str(slot)/name;dest.parent.mkdir(parents=True,exist_ok=True)
   result=subprocess.run([str(a.extractor),str(a.classic_data/archive),name,str(dest)],capture_output=True)
   if result.returncode:dest.unlink(missing_ok=True);continue
   if name.endswith('.bin'):
    extra|={x.decode('cp1252').replace('\\','/').lower() for x in re.findall(rb'(?i:glue)[^\x00]*?\.(?i:pcx|smk)',dest.read_bytes())}
  for name in sorted(extra-targets):
   dest=out/'classic'/str(slot)/name;dest.parent.mkdir(parents=True,exist_ok=True)
   if subprocess.run([str(a.extractor),str(a.classic_data/archive),name,str(dest)],capture_output=True).returncode:dest.unlink(missing_ok=True)
 # Campaign selection movies and optional story images live on the original CDs.
 extra=set()
 for binary in (out/'classic').rglob('*.bin'):
  extra|={x.decode('cp1252').replace('\\','/').lower() for x in re.findall(rb'(?i:glue)[^\x00]*?\.(?i:pcx|smk)',binary.read_bytes())}
 for archive in ['StarCraft.mpq','BroodWar.mpq']:
  for name in sorted(targets|extra):
   dest=out/'classic'/'4'/name
   if dest.is_file():continue
   dest.parent.mkdir(parents=True,exist_ok=True)
   if subprocess.run([str(a.extractor),str(a.classic_data/archive),name,str(dest)],capture_output=True).returncode:dest.unlink(missing_ok=True)
 adapter=(ROOT/'tests/run_ui113.py').read_text();start=adapter.index(' tree=ast.parse(');end=adapter.index(' spec=importlib.util.spec_from_file_location',start);env={'ROOT':ROOT,'SRC':SRC,'ast':ast}
 exec(compile(textwrap.dedent(adapter[start:end]),'<retained Canvas adapter>','exec'),env);sources=env['sources'];sources.pop('org/openbw/androidtest/NativeScenarioText.java',None)
 sources['android/graphics/Bitmap.java']=sources['android/graphics/Bitmap.java'].replace('public void recycle(){}','public int getAllocationByteCount(){return getWidth()*getHeight()*4;}public static Bitmap createBitmap(Bitmap src,int x,int y,int w,int h){Bitmap b=new Bitmap(w,h);b.image.setData(src.image.getSubimage(x,y,w,h).getData());return b;}public void recycle(){}')
 sources['android/graphics/PorterDuff.java']=sources['android/graphics/PorterDuff.java'].replace('DST_IN','DST_IN,MULTIPLY,CLEAR')
 sources['android/graphics/Color.java']=sources['android/graphics/Color.java'].replace('class Color{','class Color{public static final int TRANSPARENT=0;')
 sources['android/graphics/PorterDuffColorFilter.java']='package android.graphics;public class PorterDuffColorFilter extends ColorMatrixColorFilter {public final int color;public PorterDuffColorFilter(int c,PorterDuff.Mode m){super(null);color=c;}}'
 sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('public void setColorFilter(ColorMatrixColorFilter c){}','public ColorMatrixColorFilter filter;public void setColorFilter(ColorMatrixColorFilter c){filter=c;}')
 canvas=sources['android/graphics/Canvas.java'];canvas=canvas.replace('Graphics2D g;',r'''java.awt.image.BufferedImage colored(Bitmap b,Paint p){if(p==null||!(p.filter instanceof PorterDuffColorFilter))return b.image;int color=((PorterDuffColorFilter)p.filter).color;java.awt.image.BufferedImage out=new java.awt.image.BufferedImage(b.getWidth(),b.getHeight(),java.awt.image.BufferedImage.TYPE_INT_ARGB);for(int y=0;y<b.getHeight();y++)for(int x=0;x<b.getWidth();x++){int v=b.getPixel(x,y);out.setRGB(x,y,(v&0xff000000)|((((v>>>16)&255)*((color>>>16)&255)/255)<<16)|((((v>>>8)&255)*((color>>>8)&255)/255)<<8)|(v&255)*(color&255)/255);}return out;}Graphics2D g;''').replace('g.drawImage(b.image,AffineTransform','g.drawImage(colored(b,p),AffineTransform').replace('java.awt.image.BufferedImage img=b.image;','java.awt.image.BufferedImage img=colored(b,p);')
 sources['android/graphics/ColorMatrixColorFilter.java']='package android.graphics;public class ColorMatrixColorFilter{public final float[] matrix;public ColorMatrixColorFilter(float[]m){matrix=m;}}'
 begin=canvas.index('java.awt.image.BufferedImage colored(');end=canvas.index('Graphics2D g;',begin)
 canvas=canvas[:begin]+r'''int clamp(float n){return Math.max(0,Math.min(255,Math.round(n)));}java.awt.image.BufferedImage colored(Bitmap b,Paint p){if(p==null||p.filter==null&&p.alpha==255)return b.image;java.awt.image.BufferedImage out=new java.awt.image.BufferedImage(b.getWidth(),b.getHeight(),java.awt.image.BufferedImage.TYPE_INT_ARGB);for(int y=0;y<b.getHeight();y++)for(int x=0;x<b.getWidth();x++){int v=b.getPixel(x,y),r=v>>>16&255,g=v>>>8&255,blue=v&255,a=v>>>24;if(p.filter instanceof PorterDuffColorFilter){int color=((PorterDuffColorFilter)p.filter).color;r=r*(color>>>16&255)/255;g=g*(color>>>8&255)/255;blue=blue*(color&255)/255;}else if(p.filter!=null&&p.filter.matrix!=null){float[]m=p.filter.matrix;int nr=clamp(m[0]*r+m[1]*g+m[2]*blue+m[3]*a+m[4]),ng=clamp(m[5]*r+m[6]*g+m[7]*blue+m[8]*a+m[9]),nb=clamp(m[10]*r+m[11]*g+m[12]*blue+m[13]*a+m[14]);a=clamp(m[15]*r+m[16]*g+m[17]*blue+m[18]*a+m[19]);r=nr;g=ng;blue=nb;}out.setRGB(x,y,(a*p.alpha/255)<<24|r<<16|g<<8|blue);}return out;}'''+canvas[end:]
 canvas=canvas.replace('public int save(){', 'public int saveLayerAlpha(float l,float t,float r,float b,int alpha){int n=save();g.setComposite(java.awt.AlphaComposite.getInstance(java.awt.AlphaComposite.SRC_OVER,alpha/255f));return n;}public void restoreToCount(int n){while(stack.size()>=n)restore();}public int save(){')
 canvas=canvas.replace('public void drawBitmap(Bitmap b,float x,float y,Paint p){','public void drawBitmap(Bitmap b,float x,float y,Paint p){g.setRenderingHint(RenderingHints.KEY_INTERPOLATION,p!=null&&p.filtered?RenderingHints.VALUE_INTERPOLATION_BILINEAR:RenderingHints.VALUE_INTERPOLATION_NEAREST_NEIGHBOR);').replace('public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){','public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){g.setRenderingHint(RenderingHints.KEY_INTERPOLATION,p!=null&&p.filtered?RenderingHints.VALUE_INTERPOLATION_BILINEAR:RenderingHints.VALUE_INTERPOLATION_NEAREST_NEIGHBOR);')
 canvas=canvas.replace('public Canvas(Bitmap b){','final int canvasWidth,canvasHeight;public int getWidth(){return canvasWidth;}public int getHeight(){return canvasHeight;}public int getMaximumBitmapWidth(){return 8192;}public int getMaximumBitmapHeight(){return 8192;}public void drawColor(int color){g.setColor(new java.awt.Color(color,true));g.fillRect(0,0,canvasWidth,canvasHeight);}public void drawBitmap(Bitmap b,Rect src,Rect dst,Paint p){drawBitmap(b,src,new RectF(dst.left,dst.top,dst.right,dst.bottom),p);}public Canvas(Bitmap b){canvasWidth=b.getWidth();canvasHeight=b.getHeight();')
 sources['android/graphics/Canvas.java']=canvas
 sources['android/graphics/Canvas.java']=sources['android/graphics/Canvas.java'].replace('public void drawColor(int color){','public void drawColor(int color,PorterDuff.Mode mode){java.awt.Composite old=g.getComposite();if(mode==PorterDuff.Mode.CLEAR)g.setComposite(java.awt.AlphaComposite.Clear);try{drawColor(color);}finally{g.setComposite(old);}}public void drawColor(int color){')
 sources['org/openbw/androidtest/Hd2Movie.java']='package org.openbw.androidtest;import android.graphics.*;class Hd2Movie {static java.nio.file.Path root,frames;static int draws;static boolean available=true;static long duration=3340;static float lastX,lastY,lastW,lastH;final Bitmap image;Hd2Movie(java.io.File f,int w,int h){try{String relative=root.relativize(f.toPath()).toString().replace(".webm",".png");java.awt.image.BufferedImage read=javax.imageio.ImageIO.read(frames.resolve(relative).toFile());image=Bitmap.createBitmap(read.getRGB(0,0,read.getWidth(),read.getHeight(),null,0,read.getWidth()),read.getWidth(),read.getHeight(),Bitmap.Config.ARGB_8888);}catch(Exception e){throw new IllegalArgumentException(e);}}boolean draw(Canvas c,float x,float y,float w,float h,double t,boolean l,Paint p){draws++;lastX=x;lastY=y;lastW=w;lastH=h;if(!available)return false;c.drawBitmap(image,null,new RectF(x,y,x+w,y+h),p);return true;}void prepareFrame(double time,boolean loop){}boolean hasFrame(){return available;}boolean failed(){return false;}long durationMs(){return duration;}int displayWidth(){return image.getWidth();}int displayHeight(){return image.getHeight();}void close(){}}'
 sources['org/openbw/androidtest/NativeData.java']='package org.openbw.androidtest;class NativeData{static byte[] read(java.io.InputStream in,int max)throws java.io.IOException{java.io.ByteArrayOutputStream out=new java.io.ByteArrayOutputStream();byte[] b=new byte[4096];int n;while((n=in.read(b))!=-1){if(out.size()+n>max)throw new java.io.IOException();out.write(b,0,n);}return out.toByteArray();}}'
 sources['android/graphics/Typeface.java']=sources['android/graphics/Typeface.java'].replace('public int style;', 'public java.awt.Font loaded;public static Typeface createFromFile(java.io.File f){try{Typeface t=new Typeface();t.loaded=java.awt.Font.createFont(java.awt.Font.TRUETYPE_FONT,f);return t;}catch(Exception e){throw new IllegalArgumentException(e);}}public int style;')
 sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('new java.awt.Font("SansSerif",typeface.style,1).deriveFont(size)', '(typeface.loaded==null?new java.awt.Font("SansSerif",typeface.style,1):typeface.loaded).deriveFont(size)').replace('public float measureText(String text)', 'public boolean hasGlyph(String text){return font().canDisplayUpTo(text)<0;}public float measureText(String text)')
 sources['org/openbw/androidtest/NativeBridge.java']=sources['org/openbw/androidtest/NativeBridge.java'].replace('static int[] movieOpen(byte[] b,boolean audio){throw new UnsupportedOperationException();}', 'static int[] movieOpen(byte[] b,boolean audio){if(b.length<24)throw new IllegalArgumentException();int w=NativeArt.u32(b,4),h=NativeArt.u32(b,8),n=NativeArt.u32(b,12);if(w<1||h<1||w>2048||h>2048||n<1)throw new IllegalArgumentException();return new int[]{1,w,h,n,67};}')
 sources['org/openbw/androidtest/NativePortrait.java']=sources['org/openbw/androidtest/NativePortrait.java'].replace('void close(){}','void refreshGraphics(NativeArt a){}void close(){}')
 harness=a.harness.read_text();surface_methods='/* PRODUCTION_SURFACE_METHODS */' in harness
 if surface_methods:
  spec=importlib.util.spec_from_file_location('methods131',ROOT/'tests/run_lobby_ui94.py');helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
  surface=(SRC/'NativeSurface.java').read_text()
  methods=['renderCanvas','frontendBounds131','lx','ly']
  harness=harness.replace('/* PRODUCTION_SURFACE_METHODS */','\n'.join(helper.method(surface,n) for n in methods))
 sources['org/openbw/androidtest/RemasteredUiHarness.java']=harness
 files=[]
 for name,body in sources.items():f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body);files.append(f)
 names=['NativeArt','NativeHud','RemasteredArt','RemasteredMenu','RemasteredFont','RemasteredStory','StoryLayout','FrontendViewport131','NativeGlue','NativeResults','GameMessageLayout113','PortText','GameLanguage','ClassicFontCipher','CommandHint','CommandSlots','MenuLabels','MenuHotkeys','BriefingText','NativeMapInfo','NativeScenarioText','MapExpansion116']
 names += [n for n in ['PortraitLayout134'] if (SRC/(n+'.java')).is_file()]
 production=[SRC/(n+'.java') for n in names];tracked=production+[Path(__file__),a.harness]+([SRC/'NativeSurface.java',ROOT/'tests/run_lobby_ui94.py'] if surface_methods else []);before={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in tracked}
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,files+production)],check=True)
 q=subprocess.run([str(a.java_home/'bin/java'),'-Xmx768m','-Djava.awt.headless=true','-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.RemasteredUiHarness',str(out/'classic'),str(generation),str(out),str(ROOT/'app/src/main/assets/native/ui-languages.tsv')],text=True,capture_output=True);print(q.stdout);print(q.stderr);q.check_returncode()
 result=json.loads(next(x[7:] for x in q.stdout.splitlines() if x.startswith('RESULT ')));report={'passed':result['passed'] and all(hashlib.sha256((ROOT/n).read_bytes()).hexdigest()==h for n,h in before.items()),'result':result,'sourceSha256':before,'physicalAndroidTested':False,'decodedPresentationMovies':len(list(movies.rglob('*.png'))),'testedBuild':a.tested_build,'renders':[{'file':f.name,'sha256':hashlib.sha256(f.read_bytes()).hexdigest()} for f in sorted(out.glob('presentation-*.png'))],'limits':['Production Java DDS and interface drawing run against an AWT Canvas adapter. Actual imported menu frames are decoded by FFmpeg and drawn through production menu placement. Video scheduling and device GPU behavior are tested separately.']}
 a.report.write_text(json.dumps(report,indent=2)+'\n')
 if not report['passed']:raise RuntimeError('Production sources changed during validation; rerun after freeze.')
if __name__=='__main__':main()
