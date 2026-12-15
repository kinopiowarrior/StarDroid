#!/usr/bin/env python3
"""Run the game route suite using a local JDK, the StarDroid source and loopback sockets."""
import argparse
from pathlib import Path
import subprocess
import uuid
import zipfile
from tempfile import TemporaryDirectory

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--jdk',type=Path,required=True)
parser.add_argument('--json',type=Path,default=root/'build-native/json-20240303.jar')
parser.add_argument('--adb',type=Path,help='Also run the route tests on one attached Android device')
parser.add_argument('--android-jar',type=Path)
parser.add_argument('--d8-jar',type=Path)
args=parser.parse_args()
if args.adb and (not args.android_jar or not args.d8_jar):
    parser.error('--adb requires --android-jar and --d8-jar')
jbin=args.jdk.resolve()/'bin'
with TemporaryDirectory(prefix='stardroid-routes-') as tmp:
    sources=root/'app/src/main/java'
    lib=sources/'org/openbw/androidtest'
    subprocess.run([jbin/'javac','-J-Xmx256m','--release','8','-encoding','UTF-8','-cp',args.json.resolve(),
                    '-sourcepath',sources,'-d',tmp,lib/'InternetRoutes204.java',root/'tools/internet204/GameRelayServer204.java',
                    root/'tests/InternetRoutes204Test.java',root/'tests/InternetOperator204Test.java'],check=True)
    for suite in ('InternetRoutes204Test','InternetOperator204Test'):
        subprocess.run([jbin/'java','-Xmx128m','-cp',str(tmp)+':'+str(args.json.resolve()),
                        'org.openbw.androidtest.'+suite],check=True)

    if args.adb:
        path=Path(tmp)
        classes=path/'routes-classes.jar'
        with zipfile.ZipFile(classes,'w') as jar:
            for member in (path/'org').rglob('*.class'):
                jar.write(member,member.relative_to(path))
        dex=path/'routes-art.jar'
        subprocess.run([jbin/'java','-Xmx192m','-cp',args.d8_jar,'com.android.tools.r8.D8','--min-api','26',
                        '--lib',args.android_jar,'--output',dex,classes],check=True)
        remote='/data/local/tmp/routes204-'+uuid.uuid4().hex+'.jar'
        try:
            subprocess.run([args.adb,'push',dex,remote],check=True)
            subprocess.run([args.adb,'shell','env','CLASSPATH='+remote,'app_process','/system/bin',
                            'org.openbw.androidtest.InternetRoutes204Test'],check=True,timeout=140)
        finally:
            subprocess.run([args.adb,'shell','rm','-f',remote],check=False)
