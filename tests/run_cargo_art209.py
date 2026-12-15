#!/usr/bin/env python3
"""Exercise the production cargo renderer with the caller's extracted Classic files.
Optionally supply an imported HD generation to use its real DDS layers and borders.
"""
import argparse
import ast
import struct
import subprocess
import tempfile
from pathlib import Path

from run_normal_wire192 import methods

ROOT = Path(__file__).resolve().parents[1]
JAVA = ROOT / 'app/src/main/java/org/openbw/androidtest'
PACKAGE = 'org/openbw/androidtest/'

def write_sources(out, sources):
    for name, body in sources.items():
        file = out / name
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_text(body)

def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--jdk', type=Path, required=True)
    cli.add_argument('--fixtures', type=Path, required=True, help='tranwire.grp, pcmdbtns.grp and statdata.bin')
    cli.add_argument('--hd', type=Path, help='imported directory containing hd2/')
    args = cli.parse_args()
    fixtures = args.fixtures.resolve()
    tree = ast.parse((ROOT / 'tests/run_results46.py').read_text())
    sources = next(ast.literal_eval(n.value) for n in tree.body if isinstance(n, ast.Assign)
                   and any(isinstance(t, ast.Name) and t.id == 'sources' for t in n.targets))
    sources = {k: v for k, v in sources.items() if k.startswith('android/graphics/')}
    def extend(name, anchor, body):
        key = 'android/graphics/' + name + '.java'
        assert anchor in sources[key]
        sources[key] = sources[key].replace(anchor, body + anchor)
    sources['android/graphics/Rect.java'] = '''package android.graphics;
public class Rect {public int left,top,right,bottom;
public Rect(int l,int t,int r,int b){left=l;top=t;right=r;bottom=b;}
public boolean isEmpty(){return right<=left||bottom<=top;}public int width(){return right-left;} public int height(){return bottom-top;}}'''
    extend('RectF', 'public float width()', 'public float centerX(){return (left+right)/2;}public float centerY(){return (top+bottom)/2;}')
    extend('Bitmap','public void recycle()', '''public int revision=1;public int getGenerationId(){return revision;}
public void setPixels(int[] a,int off,int stride,int x,int y,int w,int h){image.setRGB(x,y,w,h,a,off,stride);revision++;}
public int getAllocationByteCount(){return getWidth()*getHeight()*4;}''')
    extend('Canvas','public void translate(', '''public void clipRect(RectF r){clipRect(r.left,r.top,r.right,r.bottom);}
public void drawBitmap(Bitmap b,Rect s,RectF d,Paint p){if(s==null)s=new Rect(0,0,b.getWidth(),b.getHeight());
g.drawImage(b.image,Math.round(d.left),Math.round(d.top),Math.round(d.right),Math.round(d.bottom),s.left,s.top,s.right,s.bottom,null);}''')
    sources[PACKAGE+'LaunchTiming205.java'] = '''package org.openbw.androidtest;
class LaunchTiming205 {static void count(String a,String b,long v){}static Span span(String a,String b){return new Span();}
static class Span implements AutoCloseable {public void close(){}}}'''
    for name, body in {
        'CarbotPack141': 'static boolean isRenderDirectory(java.io.File f){return false;}',
        'GameLocales149': 'static java.io.File mediaFile(String p){return null;}'
    }.items(): sources[PACKAGE+name+'.java'] = f'package org.openbw.androidtest; class {name} {{{body}}}'
    art = (JAVA/'RemasteredArt.java').read_text()
    start = art[:art.index('  static void draw(Canvas')]
    sources[PACKAGE+'RemasteredArt.java'] = start + methods(art, [
        'wire','wireFallback192','over','visibleBounds','drawPassenger','group','texture','u16','u32',
        'color565','mix','channel','decodeDds'
    ]) + '\n}'
    hud = (JAVA/'NativeHud.java').read_text()
    sources[PACKAGE+'CargoArt209Harness.java'] = (ROOT/'tests/CargoArt209Harness.java.in').read_text().replace(
        '/* production */', methods(hud,['number','drawCargo']))
    # For a quick host run, create a valid DDS group with visibly distinct damage/shield layers.
    # Full data runs read the retail atlas directly. Never copy these files into an APK.
    with tempfile.TemporaryDirectory(prefix='cargo209-') as work:
        root = Path(work)
        hd = args.hd.resolve() if args.hd else root / 'generated'
        if not args.hd:
            dds = bytearray(128)
            dds[:4] = b'DDS '
            struct.pack_into('<IIIII',dds,4,124,0x100F,128,768,768*4)
            struct.pack_into('<IIIIIIII',dds,76,32,0x41,0,32,0x00ff0000,0x0000ff00,0x000000ff,0xff000000)
            struct.pack_into('<I',dds,108,0x1000)
            body = bytearray(768*128*4)
            for y in range(5,123):
                for layer in range(6):
                    for x in range(45,50):
                        off = (y*768+128*layer+x+layer*5)*4
                        body[off:off+4] = b'\xff'*4
            dds.extend(body)
            n=106
            record=struct.pack('<IHHI',0,768,128,len(dds))+dds
            target=hd/'hd2/unit/wirefram/wirefram.dds.grp'
            target.parent.mkdir(parents=True)
            target.write_bytes(struct.pack('<IHBB',8+n*len(record),n,2,16)+record*n)
        write_sources(root/'src',sources)
        subprocess.run([args.jdk/'bin/javac','--release','8','-d',root/'classes',
                        *sorted((root/'src').rglob('*.java'))],check=True)
        subprocess.run([args.jdk/'bin/java','-Djava.awt.headless=true','-cp',root/'classes',
                        'org.openbw.androidtest.CargoArt209Harness',fixtures,hd],check=True)

if __name__ == '__main__':
    main()
