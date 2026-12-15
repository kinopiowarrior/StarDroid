#!/usr/bin/env python3
"""Exercise production UMS text, names and font control flow without Android/game data.

Font rasterization is a recording shim. The line wrap/draw and HUD name methods
are extracted verbatim from production sources so assertions test actual paths.
"""
from pathlib import Path
import hashlib,json,os,re,shutil,subprocess
root=Path(__file__).resolve().parents[1]
src=root/'app/src/main/java/org/openbw/androidtest'
out=root/'build-native/ums-text90';out.mkdir(parents=True,exist_ok=True)
def method(source,pattern):
    text=source.read_text();start=re.search(pattern,text,re.M).start();end=text.index('{',start)+1;depth=1
    while depth:
        if text[end]=='{':depth+=1
        elif text[end]=='}':depth-=1
        end+=1
    return text[start:end]
font=src/'NativeArt.java';hud=src/'NativeHud.java'
generated=out/'Text90Harness.java'
generated.write_text('''package org.openbw.androidtest;
import java.util.*;
final class Bitmap {final int code,color;Bitmap(int a,int b){code=a;color=b;}}
final class Canvas {final List<String> drawn=new ArrayList<>();void drawBitmap(Bitmap b,float x,float y,Object p){drawn.add(b.code+":"+b.color+":"+Math.round(x)+":"+Math.round(y));}}
final class PortText {static String text(String s){return s;}}
final class NativeArt {
 static final Object PIXELS=new Object();static String normal(String s){return s.replace('\\\\','/').toLowerCase(Locale.ROOT);}
 static class Font {
  int height=10;int advance(int c){return c==9?4:c<32?0:1;}Bitmap glyph(int c,int color){return new Bitmap(c,color);}
'''+method(font,r'^    int measure\(')+'\n'+method(font,r'^    List<String> lines\(')+'\n'+method(font,r'^    float draw\(')+'''
 }
}
final class HudNames90 {
 NativeScenarioText scenarioText;String[] names=new String[228];
 String string(int type,String fallback){return type>=0&&type<names.length&&names[type]!=null&&!names[type].isEmpty()?names[type]:fallback;}
 static int number(String[] fields,int at,int fallback){try{return Integer.parseInt(fields[at]);}catch(Exception invalid){return fallback;}}
'''+method(hud,r'^  String unitName\(')+'\n'+method(hud,r'^  String commandUnitLabel\(')+'''
}
''')
files=[src/(n+'.java') for n in ['NativeMapInfo','NativeScenarioText','NativeCampaign','GameLanguage']]+[generated,root/'tests/UmsText90Test.java']
java=Path(os.environ['JAVA_HOME'])/'bin/java' if os.environ.get('JAVA_HOME') else Path(shutil.which('java') or 'java')
jar=root/'build-native/json-20240303.jar'
subprocess.run([str(java.with_name('javac')),'-encoding','UTF-8','--release','8','-cp',str(jar),'-d',str(out),*map(str,files)],check=True)
run=subprocess.run([str(java),'-cp',str(out)+os.pathsep+str(jar),'org.openbw.androidtest.UmsText90Test'],capture_output=True,text=True)
print(run.stdout+run.stderr,end='');run.check_returncode()
inputs=files+[font,hud,src/'NativeSurface.java',root/'native/runtime.cpp',root/'patches/native-ums-text90.patch',Path(__file__)]
report={'passed':True,'scope':'Production Java scenario/message classes and verbatim font/HUD methods; recording drawing shim, no physical Android device','output':run.stdout.strip(),'sourceSha256':{str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in inputs}}
(root/'validation/ums-text90.json').write_text(json.dumps(report,indent=2)+'\n')
