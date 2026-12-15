#!/usr/bin/env python3
"""Check installed title selection and full decoded pixels without shipping original artwork."""
import argparse, os, shutil, struct, subprocess, tempfile
from pathlib import Path
import sys
from create_ums_fixtures89 import cipher, hash_name

ROOT=Path(__file__).resolve().parents[1]
JAVA=ROOT/'app/src/main/java'
TESTS=ROOT/'tests'
PKG=Path('org/openbw/androidtest')
def call(*args):
    cmd=list(map(str,args))
    if cmd[0] in ['java','javac'] and not shutil.which(cmd[0]):
        home=Path(os.getenv('JAVA_HOME',str(ROOT/'.tools/jdk-17.0.21+9')))
        cmd[0]=str(home/'bin'/cmd[0])
    subprocess.run(cmd,cwd=ROOT,check=True)
def write(path, data):
    path.parent.mkdir(parents=True,exist_ok=True)
    if isinstance(data,bytes):path.write_bytes(data)
    else:path.write_text(data)
def pcx(rgb):
    header=bytearray(128); header[0:4]=bytes([10,5,0,8]); header[65]=1;header[66]=1
    palette=bytearray(768); palette[3:6]=bytes.fromhex(rgb)
    return bytes(header)+b'\x01\x0c'+palette
def archive(data):
    name='glue\\title\\title.pcx'; hashes=bytearray(b'\xff'*128)
    struct.pack_into('<IIHHI',hashes,(hash_name(name,0)%8)*16,hash_name(name,1),hash_name(name,2),0,0,0)
    block=struct.pack('<4I',176,len(data),len(data),0x81000000)
    return (struct.pack('<4sIIHHIIII',b'MPQ\x1a',32,176+len(data),0,3,32,160,8,1)
            +cipher(hashes,hash_name('(hash table)',3),True)
            +cipher(block,hash_name('(block table)',3),True)+data)
def dds(rgb):
    header=bytearray(128)
    for offset,num in [(0,0x20534444),(4,124),(12,1),(16,1),(76,32),(80,0x41),(88,32),
                       (92,0xff0000),(96,0xff00),(100,0xff),(104,0xff000000)]:
        struct.pack_into('<I',header,offset,num)
    return bytes(header)+struct.pack('<I',0xff000000|int(rgb,16))
def fixtures(root):
    for file,rgb in [('STARDAT.MPQ','c12040'),('BROODAT.MPQ','2040c1')]:write(root/'mpq'/file,archive(pcx(rgb)))
    gen=root/'packs/pack-title'; car=gen/'carbot-render141';title='hd2/glue/title/title.dds'
    write(gen/title,dds('548f13'));write(car/title,dds('c87e33'))
    write(car/'carbot-ready141','StarDroid Cartooned presentation 141\n')
    markers=['main_000.anim','images.rel','hd2/unit/cmdicons/cmdicons.dds.grp']
    markers.extend('hd2/tileset/'+t+'.dds.vr4' for t in 'badlands platform install ashworld jungle desert ice twilight'.split())
    markers.extend('hd2/game/consoles/'+r+'/console_center.dds' for r in ['terran','zerg','protoss'])
    for marker in markers:write(car/marker,b'x')
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--classic-data',type=Path,help='optional directory containing both privately imported retail core MPQs')
    p.add_argument('--hd-title',type=Path,help='optional genuine Remastered hd2/glue/title/title.dds')
    p.add_argument('--carbot-title',type=Path,help='optional genuine Cartooned hd2/glue/title/title.dds')
    p.add_argument('--extractor',type=Path,help='optional prebuilt tests/native_mission_extract.cpp')
    p.add_argument('--android-classes',type=Path,help='optional Android app compilation from this checkout')
    p.add_argument('--android-jar',type=Path,default=ROOT/'.tools/android-35/android.jar')
    a=p.parse_args()
    with tempfile.TemporaryDirectory(prefix='stardroid-title200-') as temp:
        base=Path(temp);fixtures(base);host=base/'host';host.mkdir()
        sdk=a.android_jar.resolve();android=a.android_classes
        if android is None:
            android=base/'app';android.mkdir()
            build=base/PKG/'BuildConfig.java'
            write(build,'package org.openbw.androidtest; public final class BuildConfig { public static final boolean DEBUG=false; public static final String APPLICATION_ID="org.openbw.androidtest", BUILD_TYPE="release", VERSION_NAME="1.9.19"; public static final int VERSION_CODE=200;}')
            files=base/'sources.txt';files.write_text('\n'.join(str(f) for f in [*sorted(JAVA.rglob('*.java')),build]))
            call('javac','-encoding','UTF-8','-source','8','-target','8','-cp',sdk,'-d',android,'@'+str(files))
        extractor=a.extractor.resolve() if a.extractor else base/'extract'
        if not a.extractor:call(os.getenv('CXX','g++'),'-std=c++17','-O1','-Inative-engine','tests/native_mission_extract.cpp','-o',extractor)
        bitmap=(TESTS/'Bitmap197.java.in').read_text().replace('  public int getAllocationByteCount()', '  public int getHeight(){return pixels.length/width;} public int getWidth(){return width;}\n  public int getAllocationByteCount()')
        write(base/'android/graphics/Bitmap.java',bitmap)
        write(base/'android/graphics/Paint.java','package android.graphics; public class Paint {public void setFilterBitmap(boolean b){} public void setDither(boolean b){} }')
        write(base/'android/graphics/Color.java','package android.graphics; public class Color {public static int rgb(int r,int g,int b){return 0xff000000 | r<<16 | g<<8 | b;} }')
        write(base/PKG/'ImportedTitle200Test.java',(TESTS/'ImportedTitle200Test.java.in').read_text())
        cp=os.pathsep.join(map(str,[host,android,sdk]))
        call('javac','-cp',cp,'-d',host,*sorted((base/'android/graphics').glob('*.java')),base/PKG/'ImportedTitle200Test.java')
        args=['-','-','-']
        if a.classic_data or a.hd_title or a.carbot_title:
            from PIL import Image
            import hashlib
        if a.classic_data:
            args=[]
            real=base/'retail';real.mkdir()
            for name in ['StarDat.mpq','BrooDat.mpq']:
                archive_path=next(f for f in a.classic_data.iterdir() if f.name.lower()==name.lower())
                (real/name.upper()).symlink_to(archive_path.resolve())
                decoded=base/(name+'.pcx')
                call(extractor,archive_path.resolve(),'glue/title/title.pcx',decoded)
                with Image.open(decoded) as image:args.append(hashlib.sha256(image.convert('RGB').tobytes()).hexdigest())
            args.insert(0,real)
        for mode,file in [('remastered',a.hd_title),('carbot',a.carbot_title)]:
            if file is not None:
                with Image.open(file) as image:
                    args.extend([mode,file.resolve(),hashlib.sha256(image.convert('RGB').tobytes()).hexdigest()])
        call('java','-Dmpq.extract='+str(extractor),'-cp',cp,'org.openbw.androidtest.ImportedTitle200Test',base,*args)
    call(sys.executable,TESTS/'run_startup199.py')
if __name__=='__main__':main()
