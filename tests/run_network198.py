#!/usr/bin/env python3
"""Exercise room admission and lockstep with authored peers and real loopback transports."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import uuid
import zipfile

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--jdk',type=Path)
    parser.add_argument('--core',type=Path,help='Also exercise live native recording and playback with installed classic MPQs')
    parser.add_argument('--json-jar',type=Path,default=ROOT/'build-native/json-20240303.jar')
    parser.add_argument('--android-jar',type=Path,help='Android platform jar for an optional ART test bundle')
    parser.add_argument('--d8-jar',type=Path,help='Android build-tools lib/d8.jar')
    parser.add_argument('--art-bundle',type=Path,help='Write the runnable Android DEX archive here')
    parser.add_argument('--adb',type=Path,help='Run the ART suite on the attached device using this adb')
    args=parser.parse_args()
    if (args.art_bundle or args.adb) and not (args.android_jar and args.d8_jar):
        parser.error('Android bundle or device run requires --android-jar and --d8-jar')
    compiler=str(args.jdk/'bin/javac') if args.jdk else shutil.which('javac')
    if not compiler:
        compiler=str(next((ROOT/'.tools').glob('jdk-*/bin/javac')))
    java=str(Path(compiler).with_name('java'))
    source='GameChat203 PortText MatchSetup RoomProtocol RoomSnapshot RoomMatch NearbyProtocol NearbyMapCodec NearbyMatch MatchSnapshot EudPause104 PlayerNames96 CoreDataDiagnostics139 LocalTransport RoomWire198 LanRoom198'.split()
    tests='RoomObserver204Test GameChat203Test RoomMatchTest RoomDrop105Test RoomFeatures198Test LocalTransportTest RoomSocketTest'.split()
    with tempfile.TemporaryDirectory(prefix='stardroid-room198-') as temp:
        out=Path(temp)
        locale=out/'GameLocales149.java'
        locale.write_text('package org.openbw.androidtest; final class GameLocales149 { static String installedText(String s){return null;} }')
        subprocess.run([compiler,'--release','8','-encoding','UTF-8','-cp',args.json_jar,'-d',out,locale,
                        *[SRC/(n+'.java') for n in source],*[ROOT/'tests'/(n+'.java') for n in tests]],check=True)
        for suite in ['GameChat203Test','RoomFeatures198Test','RoomSocketTest','RoomObserver204Test']:
            subprocess.run([java,'-cp',os.pathsep.join(map(str,[out,args.json_jar])),'org.openbw.androidtest.'+suite],check=True)
        if args.art_bundle or args.adb:
            classes=out/'classes.jar'
            with zipfile.ZipFile(classes,'w') as archive:
                for item in out.rglob('*.class'):
                    archive.write(item,item.relative_to(out))
            dex=out/'room-tests.jar'
            subprocess.run([java,'-cp',args.d8_jar,'com.android.tools.r8.D8','--min-api','26','--lib',args.android_jar,'--output',dex,classes],check=True)
            if args.art_bundle:
                shutil.copyfile(dex,args.art_bundle)
            if args.adb:
                target='/data/local/tmp/stardroid-room198-'+uuid.uuid4().hex+'.jar'
                try:
                    subprocess.run([args.adb,'push',dex,target],check=True)
                    subprocess.run([args.adb,'shell','chmod','444',target],check=True)
                    for suite in ('RoomFeatures198Test','RoomObserver204Test'):
                        subprocess.run([args.adb,'shell','env','CLASSPATH='+target,'app_process','/system/bin','org.openbw.androidtest.'+suite],check=True)
                finally:
                    subprocess.run([args.adb,'shell','rm','-f',target],check=False)
    subprocess.run([sys.executable,ROOT/'tests/loopback_nat198.py'],check=True)
    if args.core:
        with tempfile.TemporaryDirectory(prefix='stardroid-latency198-') as temp:
            out=Path(temp)
            subprocess.run([os.environ.get('CC','cc'),'-O0','-c','vendor/libsmacker/smacker.c','-o',out/'smacker.o'],cwd=ROOT,check=True)
            flags=[os.environ.get('CXX','c++'),'-std=c++17','-O0','-g0','-w','-pthread',
                   '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
                   '-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
            subprocess.run([*flags,'-c','native/generated/wasm_backend.cpp','-o',out/'backend.o'],cwd=ROOT,check=True)
            for test, data in [('native_network_latency198',[args.core.resolve()]),
                               ('native_room_observer204',[args.core.resolve(),ROOT/'app/src/main/assets/native/weave.scx'])]:
                subprocess.run([*flags,'tests/'+test+'.cpp',out/'backend.o',out/'smacker.o','-o',out/test],cwd=ROOT,check=True)
                subprocess.run([out/test,*data],cwd=ROOT,check=True)


if __name__=='__main__':
    main()
