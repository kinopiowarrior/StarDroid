#!/usr/bin/env python3
"""Exercise production HUD cache and command methods against exact delivered164 methods.
A controlled Bitmap/JNI adapter counts preparation and compares exact HD pixels.
No Android device execution or device-FPS claim.
"""
from pathlib import Path
import argparse, hashlib, json, re, shutil, subprocess, zipfile
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1]; SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
BASELINE='0fd0acd55c4cff65d2df7c830954b2a983f16f4ba3a9c2e4ab6fd2884aab6659'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def methods(source,names):
    # Existing extractor recognizes visibility modifiers, so expose package statics in the adapter only.
    source=re.sub(r'^  static ', '  public static ', source, flags=re.M)
    return '\n'.join(method(source,n).replace('private ','') for n in names)
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-source',type=Path,required=True);p.add_argument('--java-home',type=Path,default=ROOT/'.tools/jdk-17.0.21+9')
    a=p.parse_args();assert sha(a.baseline_source)==BASELINE,'Wrong delivered baseline archive'
    out=ROOT/'build-native/hud165';source=out/'src';classes=out/'classes';shutil.rmtree(out,ignore_errors=True);source.mkdir(parents=True);classes.mkdir()
    tracked=[SRC/n for n in ['HudCache165.java','NativeHud.java','RemasteredArt.java','NativeArt.java','CommandSlots.java']]+[Path(__file__),ROOT/'tests/Hud165Harness.java.in']
    before={str(p.relative_to(ROOT)):sha(p) for p in tracked}
    z=zipfile.ZipFile(a.baseline_source)
    def old(n):return z.read(next(s for s in z.namelist() if s.endswith('/'+n+'.java'))).decode()
    hud=(SRC/'NativeHud.java').read_text();art=(SRC/'RemasteredArt.java').read_text();font=(SRC/'NativeArt.java').read_text()
    files={}
    files['android/graphics/Bitmap.java']='''package android.graphics;import java.util.*;public class Bitmap{
      public enum Config{ARGB_8888} public static int allocations,reads,writes;public final int width,height;public int generation=1;public final int[] pixels;
      Bitmap(int w,int h){width=w;height=h;pixels=new int[w*h];allocations++;}
      public static Bitmap createBitmap(int w,int h,Config c){return new Bitmap(w,h);}
      public int getWidth(){return width;}public int getHeight(){return height;}public int getGenerationId(){return generation;}
      public void getPixels(int[]p,int off,int stride,int x,int y,int w,int h){reads++;for(int r=0;r<h;r++)System.arraycopy(pixels,(y+r)*width+x,p,off+r*stride,w);}
      public void setPixels(int[]p,int off,int stride,int x,int y,int w,int h){writes++;generation++;for(int r=0;r<h;r++)System.arraycopy(p,off+r*stride,pixels,(y+r)*width+x,w);}
    }'''
    files['org/openbw/androidtest/HudCache165.java']=(SRC/'HudCache165.java').read_text()
    files['org/openbw/androidtest/CommandSlots.java']=(SRC/'CommandSlots.java').read_text()
    files['org/openbw/androidtest/NativeBridge.java']='''package org.openbw.androidtest;import android.graphics.Bitmap;class NativeBridge{
      static int frame=100,life=1,cursor=0,wireCalls;static int[] nextPixels;
      static int value(int key,int n){return key==8?frame:key==68?life:key==0?cursor:0;}
      static void wire(Bitmap b,int n){wireCalls++;if(nextPixels!=null)System.arraycopy(nextPixels,0,b.pixels,0,b.pixels.length);}
    }'''
    common='''package org.openbw.androidtest;import android.graphics.*;import java.util.*;import org.json.*;
    class NAME {final NativeArt.Font small=new NativeArt.Font(),tiny=new NativeArt.Font(),large=new NativeArt.Font(),errorShadow=new NativeArt.Font();int page;String previous="";JSONObject maps=new JSONObject("{\\"trainingSlots\\":{}}");
    static class Hit{int slot=-1;String[]fields;boolean more;}
    int map(String category,String name){return -1;}
    '''
    names=['commandBindings','commandHitForSlot','number']
    files['org/openbw/androidtest/NativeHud164.java']=common.replace('NAME','NativeHud164')+methods(old('NativeHud'),names)+'}'
    cache_fields=hud[hud.index('  private final HudCache165.Rows'):hud.index('  final NativePortrait portrait;')].replace('private ', '')
    files['org/openbw/androidtest/NativeHud.java']=common.replace('NAME','NativeHud')+cache_fields+methods(hud,names)+'}'
    # wire method and helper are identical code paths to the app, with only art I/O supplied by the adapter.
    for name,original in [('RemasteredArt164',old('RemasteredArt')),('RemasteredArt',art)]:
        state=original[original.index('  private static final class WireState'):original.index('  private static long textureBytes')].replace('private ', '')
        body='''package org.openbw.androidtest;import android.graphics.*;import java.util.*;
        class NAME {static boolean on=true;static Map<String,Bitmap> atlases=new HashMap<>();
        static Map<Bitmap,Bitmap> replacements=new IdentityHashMap<>();static Map<Bitmap,WireState> wireStates=new WeakHashMap<>();
        static int groups;static boolean enabled(){return on;}
        static Bitmap group(String p,int id){groups++;return atlases.get(p+":"+id);}
        static void register(Bitmap b,Bitmap hd){replacements.put(b,hd);}
        '''.replace('NAME',name)+state+methods(original,['wire','over','u16','u32'])+'}'
        files['org/openbw/androidtest/'+name+'.java']=body
    for name,original in [('NativeArt164',old('NativeArt')),('NativeArt',font)]:
        nested=re.sub(r'^    ', '  ', original, flags=re.M)
        cache=original[original.index('    // Each immutable font'):original.index('    Font withShadedColor')].replace('private ','') if name=='NativeArt' else ''
        files['org/openbw/androidtest/'+name+'.java']='package org.openbw.androidtest;import java.util.*;import java.io.*;import java.text.*;class '+name+'{static final class Font{int calls,face=1;int advance(int c){calls++;return c<32?0:(c==32?3:c>127?11:7)*face+(RemasteredArt.on?1:0)+(GameLanguage.code.equals("ru")?2:0)+metrics;}static int metrics;'+cache+methods(nested,['measure','lines'])+'}}'
    files['org/openbw/androidtest/PortText.java']='package org.openbw.androidtest;class PortText{static String language="en";static String text(String s){return s.equals("Ready")&&language.equals("fr")?"Prêt":s;}}'
    files['org/openbw/androidtest/GameLanguage.java']='package org.openbw.androidtest;class GameLanguage{static String code="en";static String dataCode(){return code;}}'
    files['org/openbw/androidtest/GameLocales149.java']='package org.openbw.androidtest;import java.io.File;class GameLocales149{static File current;static File generation(){return current;}}'
    files['org/openbw/androidtest/Hud165Harness.java']=(ROOT/'tests/Hud165Harness.java.in').read_text()
    for name,body in files.items():
        target=source/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_text(body)
    jar=ROOT/'build-native/test-deps/json.jar'
    compile=subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-cp',str(jar),'-d',str(classes),*map(str,source.rglob('*.java'))],capture_output=True,text=True)
    (out/'compile.log').write_text(compile.stdout+compile.stderr);print(compile.stdout+compile.stderr,end='');compile.check_returncode()
    run=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(classes)+':'+str(jar),'org.openbw.androidtest.Hud165Harness'],capture_output=True,text=True)
    (out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr,end='');run.check_returncode()
    result=json.loads(next(line[7:] for line in run.stdout.splitlines()if line.startswith('RESULT ')))
    assert before=={str(p.relative_to(ROOT)):sha(p)for p in tracked},'HUD sources changed during run'
    report={'build':165,'passed':True,'baselineSourceSha256':BASELINE,'sourceSha256':before,'sourceUnchangedDuringRun':True,'physicalDeviceTested':False,'results':result,
      'scope':'Exact production HUD selected-wire preparation, cache lifecycle and command binding methods; full HudCache165; exact production Font measure/wrap/invalidation with controlled glyph metrics against delivered164; exact production RemasteredArt wire recoloring against delivered build164. Synthetic bitmaps/GRP and controlled JNI/art adapters isolate presentation work. Native minimap and full Android Java compile are separate reports.',
      'limits':['Host tests do not measure phone FPS or exercise Android Canvas/GPU.','JNI input fixtures include damage-band, shield, morph, command, language and lifecycle changes; native fingerprint correctness is independently reviewed/tested in native suite.','Cargo native drawing remains live because cargo text lacks shield and fixed-point damage.'],
      'logSha256':sha(out/'run.log')}
    (ROOT/'validation/hud165.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
