#!/usr/bin/env python3
"""Exercise the installed story scripts and production page lifecycle without distributing assets."""
from pathlib import Path
import argparse, hashlib, json, subprocess
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'

def main():
 p=argparse.ArgumentParser()
 for n in ['assets','java-home','output']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/remastered-story127.json');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert not out.is_relative_to(ROOT)
 generation=out/'generation';generation.mkdir(exist_ok=True)
 for src in a.assets.rglob('*'):
  if not src.is_file():continue
  dst=generation/str(src.relative_to(a.assets)).lower();dst.parent.mkdir(parents=True,exist_ok=True)
  if not dst.exists():dst.symlink_to(src.resolve())
 scripts=sorted((generation/'locales/enus/assets/rez').glob('*_hd.txt'))
 assert len(scripts)==16
 sources={
 'android/graphics/Bitmap.java':'package android.graphics; public class Bitmap {}',
 'android/graphics/Paint.java':'package android.graphics; public class Paint {}',
 'android/graphics/RectF.java':'package android.graphics; public class RectF{public RectF(float a,float b,float c,float d){}}',
 'android/graphics/Canvas.java':'package android.graphics; public class Canvas{public void save(){} public int saveLayerAlpha(float a,float b,float c,float d,int e){return 1;} public void restore(){}public void restoreToCount(int n){}public void translate(float x,float y){}public void scale(float x,float y){}public void clipRect(float a,float b,float c,float d){}}',
 'org/openbw/androidtest/NativeData.java':'package org.openbw.androidtest; class NativeData{static byte[] read(java.io.InputStream in,int max)throws java.io.IOException{java.io.ByteArrayOutputStream o=new java.io.ByteArrayOutputStream();byte[] b=new byte[4096];int n;while((n=in.read(b))!=-1){if(o.size()+n>max)throw new java.io.IOException();o.write(b,0,n);}return o.toByteArray();}}',
 'org/openbw/androidtest/NativeBridge.java':'package org.openbw.androidtest;class NativeBridge{static byte[] asset(int s,String p){return new byte[]{1};}}',
 'org/openbw/androidtest/NativeArt.java':'''package org.openbw.androidtest;import android.graphics.*;import java.util.*;class NativeArt{static final Paint PIXELS=new Paint();static String normal(String p){return p.replace('\\\\','/').toLowerCase(Locale.ROOT);} static class PCX{Bitmap image=new Bitmap();int[] palette=new int[256];PCX(byte[] b,boolean a,int n){}} PCX pcx(String s,boolean b,int n){return new PCX(null,b,n);}Font font(String s,PCX p,int[] c,int n){return new Font();}static class Font{int height=16;Font presentation(boolean e){return this;}Font withColor(int c){return this;}Font withShadedColor(int c){return this;}java.util.List<String> lines(String s,int w){return java.util.Arrays.asList(s.split("\\n"));}int measure(String s){return s.length()*8;}void draw(Canvas c,String s,float x,float y,int w,int a,int b,int d){}}}''',
 'org/openbw/androidtest/RemasteredArt.java':'''package org.openbw.androidtest;import android.graphics.*;import java.io.*;class RemasteredArt{static File root;static boolean enabled(){return root!=null;}static File file(String p){if(root==null)return null;File f=new File(root,p);return f.isFile()?f:null;}static void pcx(String s,NativeArt.PCX p){}static void drawBackdrop(Canvas c,Bitmap b,float w,Paint p){}static void draw(Canvas c,Bitmap b,Object s,RectF d,Paint p){}}''',
 'org/openbw/androidtest/Hd2Movie.java':'''package org.openbw.androidtest;import android.graphics.*;class Hd2Movie{static int opened,closed;static boolean broken,available=true;static Hd2Movie latest;double time;boolean ownClosed;Hd2Movie(java.io.File f,int w,int h){opened++;latest=this;}long durationMs(){return 1000;}boolean failed(){return broken;}boolean draw(Canvas c,float x,float y,float w,float h,double t,boolean l,Paint p){time=t;return available&&!broken;}void close(){if(!ownClosed){closed++;ownClosed=true;}}}''',
 'org/openbw/androidtest/StoryTest.java':'''package org.openbw.androidtest;import java.nio.file.*;import java.util.*;import android.graphics.*;public class StoryTest{
 static int checks,pages,videos,automatic;static void check(boolean b,String s){checks++;if(!b)throw new AssertionError(s);}static void bad(String s){try{RemasteredStory.parse(s);throw new AssertionError("Accepted malformed script");}catch(IllegalArgumentException expected){checks++;}}
 public static void main(String[] args)throws Exception{RemasteredArt.root=Paths.get(args[0]).toFile();Set<String> seen=new HashSet<>();int scripts=0;
 try(java.util.stream.Stream<Path> files=Files.list(Paths.get(args[0],"locales/enus/assets/rez"))){for(Path path:(Iterable<Path>)files.filter(x->x.toString().endsWith("_hd.txt"))::iterator){scripts++;List<RemasteredStory.Page> parsed=RemasteredStory.parse(new String(Files.readAllBytes(path),java.nio.charset.StandardCharsets.UTF_8));for(RemasteredStory.Page p:parsed){pages++;check(p.duration>=0&&p.duration<=60000,"duration");if(!p.video.isEmpty()){videos++;check(seen.add(p.video),"duplicate video");check(RemasteredArt.file(p.video)!=null,"missing clip "+p.video);if(p.automatic){automatic++;check(p.text.isEmpty(),"transition has unintended text");}else check(p.textbox&&!p.text.isEmpty(),"missing caption");}else check(!p.background.isEmpty()&&!p.tint.isEmpty()&&p.lower,"static page mapping");}}}
 check(scripts==16&&videos==61&&automatic==16,"coverage");bad("</VIDEO ../bad.webm>\\n</PAGE>");bad("</DISPLAYTIME -1>\\ntext\\n</PAGE>");bad("</DISPLAYTIME 999999>\\ntext\\n</PAGE>");bad("</UNKNOWN>\\ntext\\n</PAGE>");bad("</VIDEO broken");bad("");
 NativeArt art=new NativeArt();check(RemasteredStory.open("rez/estt0t.txt",art,7,"fr")==null,"missing locale replaced by English");check(RemasteredStory.open("rez/estt01.txt",art,7,"en")==null,"invented mission scene");RemasteredStory r=RemasteredStory.open("rez/estt0t.txt",art,7,"en");check(r!=null,"real opening missing");Canvas c=new Canvas();Hd2Movie.available=false;for(int i=0;i<40;i++){check(!r.tick(100),"loading auto advances");r.draw(c);}check(Hd2Movie.latest.time==0,"loading consumes animation");Hd2Movie.available=true;r.draw(c);for(int i=0;i<80;i++){check(!r.tick(100),"duration zero auto advances");r.draw(c);}check(Hd2Movie.latest.time>=7900,"timeline not advancing");int opened=Hd2Movie.opened;r.next();check(Hd2Movie.opened==opened+1,"next clip not opened");r.next();r.next();r.draw(c);for(int i=0;i<4;i++)check(!r.tick(250),"transition ended full story");check(Hd2Movie.closed>=4,"transition decoder leaked");for(int i=0;i<27;i++)check(!r.tick(250),"static opening early end");check(r.tick(250),"static opening did not complete");int closed=Hd2Movie.closed;r.close();check(Hd2Movie.closed==closed,"double-close");
 r=RemasteredStory.open("rez/epilogx.txt",art,8,"en");check(r!=null&&r.pages.size()==7,"BW epilog missing");for(int i=0;i<6;i++)r.next();Hd2Movie.broken=true;check(!r.tick(250),"broken transition immediate end");check(r.tick(250),"broken transition traps reader");Hd2Movie.broken=false;RemasteredArt.root=null;check(RemasteredStory.open("rez/estt0t.txt",art,7,"en")==null,"classic mode uses HD script");
 System.out.println("RESULT {\\"passed\\":true,\\"checks\\":"+checks+",\\"scripts\\":"+scripts+",\\"pages\\":"+pages+",\\"videos\\":"+videos+",\\"automaticTransitions\\":"+automatic+"}");}}
 '''}
 files=[]
 for name,text in sources.items():
  dst=out/'src'/name;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_text(text);files.append(dst)
 production=[SRC/'RemasteredStory.java',SRC/'StoryLayout.java',SRC/'FrontendViewport131.java']
 tracked=production+[Path(__file__)]
 hashes={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in tracked}
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-d',str(out/'classes'),*map(str,files+production)],check=True)
 q=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(out/'classes'),'org.openbw.androidtest.StoryTest',str(generation)],check=True,capture_output=True,text=True);print(q.stdout)
 result=json.loads(q.stdout.strip().removeprefix('RESULT '));result['sourceSha256']=hashes;result['physicalAndroidTested']=False;result['limits']=['Production script parser and lifecycle use all installed scripts; decoder scheduling, text rasterization and artwork are validated separately. Caption band adapts the retail illustrations for the phone viewport; exact native retail textbox coordinates are not present in the installed scripts.']
 a.report.write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
