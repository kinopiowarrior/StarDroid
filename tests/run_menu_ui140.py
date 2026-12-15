#!/usr/bin/env python3
"""Production menu, panel-border and briefing-text captures using actual imported art."""
from pathlib import Path
import argparse, ast, json, os, subprocess, textwrap, hashlib, re, importlib.util
TEST_ROOT=Path(__file__).resolve().parents[1];ROOT=TEST_ROOT;SRC=ROOT/'app/src/main/java/org/openbw/androidtest'

def main():
 global ROOT,SRC
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['classic-data','generation','java-home','json-jar','output','extractor']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--classic-loose',type=Path)
 p.add_argument('--classic-movies',type=Path)
 p.add_argument('--layout-overrides',type=Path)
 p.add_argument('--briefing-chk',type=Path,action='append',default=[])
 p.add_argument('--harness',type=Path,default=TEST_ROOT/'tests/Menus140Harness.java.in')
 p.add_argument('--reuse-assets',action='store_true')
 p.add_argument('--respect-paint-antialias',action='store_true',help='Respect Android Paint path antialias flags in the host raster adapter')
 p.add_argument('--source-root',type=Path,default=TEST_ROOT);p.add_argument('--baseline',action='store_true')
 p.add_argument('--tested-build',type=int,default=140)
 p.add_argument('--presentation-assets',type=Path,help='Overlay locally extracted fonts and retail layout metadata')
 p.add_argument('--report',type=Path,default=ROOT/'validation/menu-ui140.json');a=p.parse_args();ROOT=a.source_root.resolve();SRC=ROOT/'app/src/main/java/org/openbw/androidtest';a.harness=a.harness.resolve();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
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
 for folder in ([] if a.reuse_assets else ['hd2/glue','glue','interstitials','hd2/portrait']):
  for movie in sorted((generation/folder).rglob('*.webm')):
   if folder=='hd2/portrait' and movie.parent.name not in ['tmarine','utassadar','ukerr','tdugal','zdrone','pdragoon']:continue
   relative=movie.relative_to(generation);frame=movies/str(relative).replace('.webm','.png');frame.parent.mkdir(parents=True,exist_ok=True)
   if frame.is_file():continue
   probe=json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries','stream=codec_name','-of','json',str(movie)],text=True))
   codec='libvpx' if probe['streams'][0]['codec_name']=='vp8' else 'libvpx-vp9'
   seek=['-ss','0'] if folder!='interstitials' or movie.stem.endswith('5') else ['-ss','3']
   subprocess.run(['ffmpeg','-v','error','-threads','1','-c:v',codec,'-i',str(movie),*seek,'-frames:v','1','-threads','1','-y',str(frame)],check=True)
   if not frame.is_file():subprocess.run(['ffmpeg','-v','error','-threads','1','-c:v',codec,'-i',str(movie),'-frames:v','1','-threads','1','-y',str(frame)],check=True)

 if a.classic_movies:
  for movie in sorted((a.classic_movies/'classic-webm/glue').rglob('*.webm')):
   frame=movies/'classic-webm'/str(movie.relative_to(a.classic_movies/'classic-webm')).replace('.webm','.png');frame.parent.mkdir(parents=True,exist_ok=True)
   if frame.is_file():continue
   probe=json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries','stream=codec_name','-of','json',str(movie)],text=True))
   codec='libvpx'if probe['streams'][0]['codec_name']=='vp8'else'libvpx-vp9'
   subprocess.run(['ffmpeg','-v','error','-threads','1','-c:v',codec,'-i',str(movie),'-frames:v','1','-threads','1','-y',str(frame)],check=True)
 sequence_files=['glue/readyz/start.webm','glue/readyz/starton.webm','glue/readyp/glow.webm','glue/readyp/ring.webm']
 timed=out/'timed';timed.mkdir(exist_ok=True)
 for name in sequence_files:
  movie=generation/name;directory=timed/name;directory.mkdir(parents=True,exist_ok=True)
  meta=directory/'duration.txt'
  if not meta.is_file():
   value=float(subprocess.check_output(['ffprobe','-v','error','-show_entries','format=duration','-of','default=nw=1:nk=1',str(movie)],text=True))
   subprocess.run(['ffmpeg','-v','error','-threads','1','-c:v','libvpx','-i',str(movie),'-vf','fps=4','-threads','1','-y',str(directory/'%03d.png')],check=True)
   meta.write_text(str(round(value*1000)))
 targets={'game/'+r+n+'.pcx' for r in 'ztp' for n in ['console','conover','pbrempt','pbrfull']}
 targets|={'unit/cmdbtns/ticon.pcx','game/tfontgam.pcx','unit/cmdbtns/cmdicons.grp','arr/portdata.dat','arr/portdata.tbl','game/icons.grp','font/font.gid','rez/stat_txt.tbl','rez/statdata.bin','tileset/badlands.wpe'}
 targets|={'unit/wirefram/'+n+'.grp' for n in ['wirefram','grpwire','tranwire']}
 targets|={'unit/cmdbtns/'+r+'cmdbtns.grp' for r in 'ztp'}|{'dlgs/'+r+'.grp' for r in ['zerg','terran','protoss']}|{'rez/statbtn'+r+'.bin' for r in 'ztp'}
 targets|={prefix+'font'+size+'.fnt' for prefix in ['font/','files/font/'] for size in ['8','10','12','14','16','16x','32','50']}
 targets|={'glue/'+pal+'/'+n+'.pcx' for pal in ['palnl','palmm','palrz','palrt','palrp','palcs','palpc','paltc','palzc'] for n in ['backgnd','tfont','teffect']}
 targets|={'rez/'+n+'.bin' for n in ['glumain','glurdyz','glurdyt','glurdyp','glucmpgn','gluexpcmpgn','glulogin','glugamemode','gluconn','gluchat','glujoin','glucustm','gluhist']}
 targets|={'glue/'+p+'/'+f+'.grp' for p in ['palnl','palcs','palmm'] for f in ['dlg','tile']}
 targets|={'tileset/'+tileset+suffix for tileset in ['badlands','desert'] for suffix in ['.cv5','.vf4','.vx4','.vr4','.wpe']}
 targets|={'glue/campaign/phist.pcx','glue/palmm/retail_ex.pcx','glue/readyt/starton.smk','glue/title/title.pcx','rez/gluscore.bin'}
 targets|={'glue/pal'+r+outcome+'/'+n+'.pcx' for r in 'ztp' for outcome in 'vd' for n in ['backgnd','tfont','teffect']}
 targets|={'glue/score'+r+outcome+'/'+n for r in 'ztp' for outcome in 'vd' for n in ['pmain.pcx','pinset.pcx','scorebox.pcx','untab.pcx','iscore.grp']}
 if (a.presentation_assets or generation).is_dir():
  for script in (a.presentation_assets or generation).rglob('*_hd.txt'):
   targets|={x.decode('utf8').replace('\\','/').lower() for x in re.findall(rb'(?:BACKGROUND|FONTCOLOR) ([^>]+)',script.read_bytes())}
 for slot,archive in ([] if a.reuse_assets else enumerate(['StarDat.mpq','BrooDat.mpq','patch_rt.mpq'])):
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
 subprocess.run([str(a.extractor),str(ROOT/'app/src/main/assets/native/weave.scx'),'staredit/scenario.chk',str(out/'weave.chk')],check=True,capture_output=True)
 adapter=(ROOT/'tests/run_ui113.py').read_text();start=adapter.index(' tree=ast.parse(');end=adapter.index(' spec=importlib.util.spec_from_file_location',start);env={'ROOT':ROOT,'SRC':SRC,'ast':ast}
 exec(compile(textwrap.dedent(adapter[start:end]),'<retained Canvas adapter>','exec'),env);sources=env['sources'];sources.pop('org/openbw/androidtest/NativeScenarioText.java',None)
 sources['android/graphics/RectF.java']=sources['android/graphics/RectF.java'].replace('public boolean contains', 'public boolean intersect(RectF r){float l=Math.max(left,r.left),t=Math.max(top,r.top),rr=Math.min(right,r.right),b=Math.min(bottom,r.bottom);if(l>=rr||t>=b)return false;set(l,t,rr,b);return true;}public boolean contains')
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
 sources['org/openbw/androidtest/Hd2Movie.java']='package org.openbw.androidtest;import android.graphics.*;class Hd2Movie {static java.nio.file.Path root,frames;static int draws;static boolean available=true;static long duration=3340;static float lastX,lastY,lastW,lastH;static String lastPath="";static void closeClassicResources140(){}final String path;final Bitmap image;Hd2Movie(java.io.File f,int w,int h){path=f.toString();try{String relative=root.relativize(f.toPath()).toString().replace(".webm",".png");java.awt.image.BufferedImage read=javax.imageio.ImageIO.read(frames.resolve(relative).toFile());image=Bitmap.createBitmap(read.getRGB(0,0,read.getWidth(),read.getHeight(),null,0,read.getWidth()),read.getWidth(),read.getHeight(),Bitmap.Config.ARGB_8888);}catch(Exception e){throw new IllegalArgumentException(path,e);}}boolean draw(Canvas c,float x,float y,float w,float h,double t,boolean l,Paint p){draws++;lastPath=path;lastX=x;lastY=y;lastW=w;lastH=h;if(!available)return false;c.drawBitmap(image,null,new RectF(x,y,x+w,y+h),p);return true;}boolean failed(){return false;}long durationMs(){return duration;}int displayWidth(){return image.getWidth();}int displayHeight(){return image.getHeight();}void close(){}}'
 sources['org/openbw/androidtest/NativeData.java']='package org.openbw.androidtest;class NativeData{static byte[] read(java.io.InputStream in,int max)throws java.io.IOException{java.io.ByteArrayOutputStream out=new java.io.ByteArrayOutputStream();byte[] b=new byte[4096];int n;while((n=in.read(b))!=-1){if(out.size()+n>max)throw new java.io.IOException();out.write(b,0,n);}return out.toByteArray();}}'
 sources['android/graphics/Typeface.java']=sources['android/graphics/Typeface.java'].replace('public int style;', 'public java.awt.Font loaded;public static Typeface createFromFile(java.io.File f){try{Typeface t=new Typeface();t.loaded=java.awt.Font.createFont(java.awt.Font.TRUETYPE_FONT,f);return t;}catch(Exception e){throw new IllegalArgumentException(e);}}public int style;')
 sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('new java.awt.Font("SansSerif",typeface.style,1).deriveFont(size)', '(typeface.loaded==null?new java.awt.Font("SansSerif",typeface.style,1):typeface.loaded).deriveFont(size)').replace('public float measureText(String text)', 'public boolean hasGlyph(String text){return font().canDisplayUpTo(text)<0;}public float measureText(String text)')
 sources['org/openbw/androidtest/NativeBridge.java']=sources['org/openbw/androidtest/NativeBridge.java'].replace('static int[] movieOpen(byte[] b,boolean audio){throw new UnsupportedOperationException();}', 'static int[] movieOpen(byte[] b,boolean audio){if(b.length<24)throw new IllegalArgumentException();int w=NativeArt.u32(b,4),h=NativeArt.u32(b,8),n=NativeArt.u32(b,12);if(w<1||h<1||w>2048||h>2048||n<1)throw new IllegalArgumentException();return new int[]{1,w,h,n,67};}')
 sources['org/openbw/androidtest/NativePortrait.java']=sources['org/openbw/androidtest/NativePortrait.java'].replace('void close(){}','void refreshGraphics(NativeArt a){}void close(){}')
 harness=a.harness.read_text();surface_methods='/* PRODUCTION_SURFACE_METHODS */' in harness
 if surface_methods:
  spec=importlib.util.spec_from_file_location('methods131',ROOT/'tests/run_lobby_ui94.py');helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
  surface=(SRC/'NativeSurface.java').read_text()
  methods=['uiLine','menuHot','menuColor','redBorder','redButton','redNavigationButton','mapSettingButton','customLabel','drawMapThumbnail','drawMapDetailsThumbnail','drawNearby','drawCustom','customMapStatus140','clearMapPreview113','drawMatchOptionsButton113','showEudOptionsButton107','font','text','body','add','queueMenuButton','queueMenuButtonVisual','flushMenuButtons','glueButton','lobbyColorArgb','drawColorSwatch','lobbyColorButton','button','dialog','drawHistory','historyLabel','missionMaxOffset','drawMissionCheck','drawMissionScrollbar']
  for optional in []:
   if re.search(r'\b'+optional+r'\s*\(',surface):methods.append(optional)
  draw_briefing=helper.method(surface,'drawBriefing')
  briefing_text=draw_briefing[draw_briefing.index('    NativeArt.Widget textBox'):draw_briefing.index('    glue.label(c, 65535')]
  harness=harness.replace('/* PRODUCTION_SURFACE_METHODS */','\n'.join(helper.method(surface,n) for n in methods)+'\nprivate void drawBriefingText140(Canvas c){\n'+briefing_text+'\n}')
 sources['org/openbw/androidtest/RemasteredUiHarness.java']=harness
 # Production portrait placement/shading executes; only video decoding is replaced
 # by a deterministic actual WebM frame decoded above with FFmpeg.
 sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('public void setXfermode(PorterDuffXfermode x){}','public PorterDuffXfermode xfer;public void setXfermode(PorterDuffXfermode x){xfer=x;}')
 sources['android/graphics/PorterDuffXfermode.java']='package android.graphics;public class PorterDuffXfermode{public final PorterDuff.Mode mode;public PorterDuffXfermode(PorterDuff.Mode m){mode=m;}}'
 cv=sources['android/graphics/Canvas.java']
 cv=cv.replace('ArrayList<Graphics2D>stack=new ArrayList<>();','ArrayList<Graphics2D>stack=new ArrayList<>();java.util.Map<Integer,java.awt.image.BufferedImage>layers=new java.util.HashMap<>();java.util.Map<Integer,Integer>layerAlpha=new java.util.HashMap<>();public int saveLayer(float l,float t,float r,float b,Paint p){int n=save();g.dispose();java.awt.image.BufferedImage layer=new java.awt.image.BufferedImage(canvasWidth,canvasHeight,java.awt.image.BufferedImage.TYPE_INT_ARGB);g=layer.createGraphics();g.setTransform(stack.get(n-1).getTransform());g.setClip(stack.get(n-1).getClip());clipRect(l,t,r,b);layers.put(n,layer);layerAlpha.put(n,255);return n;}private java.awt.Composite blend(Paint p){java.awt.Composite old=g.getComposite();if(p!=null&&p.xfer!=null&&p.xfer.mode==PorterDuff.Mode.DST_IN)g.setComposite(java.awt.AlphaComposite.DstIn);return old;}')
 cv=cv.replace('int n=save();g.setComposite(java.awt.AlphaComposite.getInstance(java.awt.AlphaComposite.SRC_OVER,alpha/255f));return n;','int n=saveLayer(l,t,r,b,null);layerAlpha.put(n,alpha);return n;')
 cv=cv.replace('public void restore(){g.dispose();g=stack.remove(stack.size()-1);}','public void restore(){int depth=stack.size();java.awt.image.BufferedImage layer=layers.remove(depth);g.dispose();g=stack.remove(depth-1);if(layer!=null){Graphics2D copy=(Graphics2D)g.create();copy.setTransform(new AffineTransform());copy.setComposite(java.awt.AlphaComposite.getInstance(java.awt.AlphaComposite.SRC_OVER,layerAlpha.remove(depth)/255f));copy.drawImage(layer,0,0,null);copy.dispose();}}')
 cv=cv.replace('g.drawImage(colored(b,p),AffineTransform.getTranslateInstance(x,y),null);','java.awt.Composite old=blend(p);g.drawImage(colored(b,p),AffineTransform.getTranslateInstance(x,y),null);g.setComposite(old);').replace('g.drawImage(img,t,null);','java.awt.Composite old=blend(p);g.drawImage(img,t,null);g.setComposite(old);')
 sources['android/graphics/Canvas.java']=cv
 sources.pop('org/openbw/androidtest/NativePortrait.java',None)
 sources['android/util/Log.java']='package android.util;public class Log{public static int w(String a,String b,Throwable e){e.printStackTrace();return 0;}}'
 sources['org/openbw/androidtest/Hd2Movie.java']=sources['org/openbw/androidtest/Hd2Movie.java'].replace('boolean failed(){','boolean hasFrame(){return true;}void hold(){}boolean drawLastFrame(Canvas c,float x,float y,float w,float h,Paint p){return draw(c,x,y,w,h,0,false,p);}boolean failed(){')
 # The time-aware adapter selects actual decoded alpha frames at 250 ms intervals.
 sources['org/openbw/androidtest/Hd2Movie.java']='''package org.openbw.androidtest;import android.graphics.*;import java.nio.file.*;import java.nio.file.Path;class Hd2Movie {
 static Path root,frames,timed,classicRoot140;static int draws;static boolean available=true;static long duration=3340;static float lastX,lastY,lastW,lastH;static String lastPath="";static java.util.List<String> trace=new java.util.ArrayList<>();
 static void closeClassicResources140(){}final String path;final Bitmap image;final Path sequence;final int frameCount;final long actualDuration;
 Hd2Movie(java.io.File f,int w,int h){this(f,w,h,false);}Hd2Movie(java.io.File f,int w,int h,boolean original){path=f.toString();try{String relative=(original?classicRoot140:root).relativize(f.toPath()).toString();sequence=original||timed==null?null:timed.resolve(relative);if(sequence!=null&&Files.isRegularFile(sequence.resolve("duration.txt"))){actualDuration=Long.parseLong(new String(Files.readAllBytes(sequence.resolve("duration.txt"))).trim());try(java.util.stream.Stream<Path> p=Files.list(sequence)){frameCount=(int)p.filter(x->x.toString().endsWith(".png")).count();}}else{actualDuration=duration;frameCount=0;}image=read(frames.resolve((original?"classic-webm/":"")+relative.replace(".webm",".png")));}catch(Exception e){throw new IllegalArgumentException(path,e);}}
 static Bitmap read(Path p)throws Exception{java.awt.image.BufferedImage b=javax.imageio.ImageIO.read(p.toFile());return Bitmap.createBitmap(b.getRGB(0,0,b.getWidth(),b.getHeight(),null,0,b.getWidth()),b.getWidth(),b.getHeight(),Bitmap.Config.ARGB_8888);}
 boolean draw(Canvas c,float x,float y,float w,float h,double t,boolean l,Paint p){draws++;lastPath=path;lastX=x;lastY=y;lastW=w;lastH=h;if(!available)return false;Bitmap b=image;int index=-1;if(frameCount>0){double time=l?t%actualDuration:Math.min(t,actualDuration-1);index=Math.min(frameCount-1,Math.max(0,(int)(time/250)));try{b=read(sequence.resolve(String.format("%03d.png",index+1)));}catch(Exception e){throw new IllegalStateException(e);}}trace.add(root.relativize(Paths.get(path))+"|"+index+"|"+t+"|"+x+","+y+","+w+","+h+"|"+(p==null?255:p.alpha));c.drawBitmap(b,null,new RectF(x,y,x+w,y+h),p);return true;}
 boolean prepareHandoffFrame(double time,boolean loop){return available;}void prepareFrame(double time,boolean loop){}boolean hasFrame(){return available;}boolean failed(){return false;}long durationMs(){return actualDuration;}int displayWidth(){return image.getWidth();}int displayHeight(){return image.getHeight();}void close(){}void hold(){}boolean drawLastFrame(Canvas c,float x,float y,float w,float h,Paint p){return draw(c,x,y,w,h,0,false,p);}}
'''
 sources['org/openbw/androidtest/NativeBridge.java']=sources['org/openbw/androidtest/NativeBridge.java'].replace('static void wire(Bitmap b,int n){}','static void wire(Bitmap b,int n){RemasteredUiHarness.wire(b,n);}')
 sources['android/graphics/Canvas.java']=sources['android/graphics/Canvas.java'].replace('new java.awt.Color(p.color,true)','new java.awt.Color((p.color&0xffffff)|((p.color>>>24)*p.alpha/255)<<24,true)')
 if a.respect_paint_antialias:
  sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('public static int ANTI_ALIAS_FLAG=1;', 'public static int ANTI_ALIAS_FLAG=1,FILTER_BITMAP_FLAG=2;').replace('public Paint(int f){}','public boolean antiAlias;public Paint(int f){antiAlias=(f&ANTI_ALIAS_FLAG)!=0;filtered=(f&FILTER_BITMAP_FLAG)!=0;}')
  sources['android/graphics/Canvas.java']=sources['android/graphics/Canvas.java'].replace('public void shape(java.awt.Shape shape,Paint p){','public void shape(java.awt.Shape shape,Paint p){g.setRenderingHint(RenderingHints.KEY_ANTIALIASING,p.antiAlias?RenderingHints.VALUE_ANTIALIAS_ON:RenderingHints.VALUE_ANTIALIAS_OFF);')
 sources['org/openbw/androidtest/NativeBridge.java']=sources['org/openbw/androidtest/NativeBridge.java'].replace('root.resolve(key)', '(System.getProperty("stardroid.classicLoose")==null?root.resolve(key):java.nio.file.Paths.get(System.getProperty("stardroid.classicLoose")).resolve(name))')
 sources['org/openbw/androidtest/NativeBridge.java']=sources['org/openbw/androidtest/NativeBridge.java'].replace('static byte[] archiveText', 'static void sound(byte[]b,int channel,boolean loop){}static boolean playing(int channel){return false;}static int campaignSound(int id){return 10000;}static void seekSound(int channel,int position){}static void campaignEffect(int id){}static byte[] archiveText')
 sources['android/util/Base64.java']='package android.util;public final class Base64{public static final int DEFAULT=0;public static byte[] decode(String s,int flags){return java.util.Base64.getMimeDecoder().decode(s);}}'
 sources['org/openbw/androidtest/NativeHud.java']='package org.openbw.androidtest;final class NativeHud{static int number(String[]s,int i,int fallback){try{return Integer.parseInt(s[i]);}catch(Exception e){return fallback;}}}'
 files=[]
 for name,body in sources.items():f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body);files.append(f)
 names=['NativeArt','NativeGlue','RemasteredArt','RemasteredMenu','RemasteredFont','PortText','GameLanguage','ClassicFontCipher','MenuLabels','NativeScenarioText','NativeMapInfo','MapExpansion116','PortraitLayout134','FrontendViewport131','MatchSetup','NativeResults','MenuHotkeys','MapDetailsLayout','NativeMapPreview','NativeTerrain110','NativeCampaign','BriefingText','ClassicMovies140','ClassicLayouts140']
 production=[SRC/(n+'.java') for n in names];tracked=production+[Path(__file__),a.harness,*[ROOT/'tests'/n for n in ['run_ui113.py','run_results46.py','run_menu_recovery.py']],ROOT/'app/src/main/assets/native/ui-languages.tsv']+([SRC/'NativeSurface.java',ROOT/'tests/run_lobby_ui94.py'] if surface_methods else []);before={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in tracked if f.is_relative_to(ROOT)};test_before={str(f.relative_to(TEST_ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in tracked if not f.is_relative_to(ROOT) and f.is_relative_to(TEST_ROOT)}
 def digest(path):
  h=hashlib.sha256()
  with path.open('rb') as stream:
   for block in iter(lambda:stream.read(4*1024*1024),b''):h.update(block)
  return h.hexdigest()
 def input_binding():
  value={str(f.relative_to(generation)):digest(f)for f in sorted(generation.rglob('*'))if f.is_file()}
  value.update({'classic-extracted/'+str(f.relative_to(out/'classic')):digest(f)for f in sorted((out/'classic').rglob('*'))if f.is_file()})
  value.update({'timed-frame/'+str(f.relative_to(timed)):digest(f)for f in sorted(timed.rglob('*'))if f.is_file()})
  value.update({'decoded-frame/'+str(f.relative_to(movies)):digest(f)for f in sorted(movies.rglob('*.png'))})
  if a.classic_loose:value.update({'classic-loose/'+str(f.relative_to(a.classic_loose)):digest(f)for f in sorted(a.classic_loose.rglob('*'))if f.is_file()})
  if a.classic_movies:value.update({'classic-movie/'+str(f.relative_to(a.classic_movies/'classic-webm')):digest(f)for f in sorted((a.classic_movies/'classic-webm').rglob('*.webm'))})
  return value
 inputs=input_binding()
 for fixture in ([]if a.layout_overrides is None else a.layout_overrides.glob('*.bin')):inputs['layout/'+fixture.name]=digest(fixture)
 for fixture in a.briefing_chk:inputs['briefing/'+fixture.name]=digest(fixture)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,files+production)],check=True)
 q=subprocess.run([str(a.java_home/'bin/java'),'-Xmx768m','-Djava.awt.headless=true',*(['-Dstardroid.classicLoose='+str(a.classic_loose.resolve())]if a.classic_loose else []),*(['-Dstardroid.classicMovies='+str(a.classic_movies.resolve())]if a.classic_movies else []),*(['-Dstardroid.layoutOverrides='+str(a.layout_overrides.resolve())]if a.layout_overrides else []),'-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.RemasteredUiHarness',str(out/'classic'),str(generation),str(out),str(ROOT/'app/src/main/assets/native/ui-languages.tsv'),str(out/'weave.chk'),*[str(f.resolve())for f in a.briefing_chk],'baseline' if a.baseline else 'candidate'],text=True,capture_output=True);print(q.stdout);print(q.stderr);q.check_returncode()
 assert "Can't read input file" not in q.stderr,'Missing decoded fixture frame'
 verified_inputs=input_binding()
 result=json.loads(next(x[7:] for x in q.stdout.splitlines() if x.startswith('RESULT ')));report={'passed':result['passed'] and all(hashlib.sha256((ROOT/n).read_bytes()).hexdigest()==h for n,h in before.items()),'result':result,'metrics':[json.loads(line[7:])for line in q.stdout.splitlines()if line.startswith('METRIC ')],'assetSha256':inputs,'assetsVerifiedBeforeAndAfter':all(verified_inputs.get(n)==h for n,h in inputs.items()if not n.startswith(('briefing/','layout/'))) and all(inputs['briefing/'+f.name]==digest(f)for f in a.briefing_chk) and all(inputs['layout/'+f.name]==digest(f)for f in ([]if a.layout_overrides is None else a.layout_overrides.glob('*.bin'))),'sourceSha256':before,'testSha256':test_before,'physicalAndroidTested':False,'decodedPresentationMovies':len(list(movies.rglob('*.png'))),'testedBuild':a.tested_build,'renders':[{'file':f.name,'sha256':hashlib.sha256(f.read_bytes()).hexdigest()} for f in sorted(out.glob('*.png'))],'limits':['Production Java DDS and interface drawing run against an AWT Canvas adapter. Actual imported menu frames are decoded by FFmpeg and drawn through production menu placement. Video scheduling and device GPU behavior are tested separately.']}
 report['passed']=report['passed'] and report['assetsVerifiedBeforeAndAfter'] and all(hashlib.sha256((TEST_ROOT/n).read_bytes()).hexdigest()==h for n,h in test_before.items())
 a.report.write_text(json.dumps(report,indent=2)+'\n')
 if not report['passed']:raise RuntimeError('Production sources changed during validation; rerun after freeze.')
if __name__=='__main__':main()
