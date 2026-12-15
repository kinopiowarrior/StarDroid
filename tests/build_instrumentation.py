#!/usr/bin/env python3
"""Build Android instrumentation against the current or legacy APK compiler output."""
import argparse
import os
import shutil
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET
import zipfile

ROOT = Path(__file__).resolve().parents[1]
TEST = 'org.openbw.androidtest.NativeReplayObserver198Instrumentation'

def main(focused=False):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tools', default=os.environ.get('STARDROID_ANDROID_TOOLS',os.environ.get('OPENBW_ANDROID_TOOLS',ROOT/'.tools')), type=Path)
    parser.add_argument('--java-home', default=os.environ.get('JAVA_HOME'), type=Path)
    parser.add_argument('--app-classes', type=Path)
    parser.add_argument('--only',choices=['pc-lan','pc-lan-201'],help='Compile one opt-in instrumentation entry')
    parser.add_argument('--output', type=Path)
    parser.add_argument('--unsigned', action='store_true', help='Build a test APK for local signing')
    parser.add_argument('--keystore', default=os.environ.get('STARDROID_TEST_KEYSTORE'), type=Path, help='Local key used to sign the test app')
    parser.add_argument('--key-alias', default=os.environ.get('STARDROID_TEST_KEY_ALIAS'))
    parser.add_argument('--password-env', help='Keystore password environment variable for noninteractive local signing')
    args = parser.parse_args()
    tools = args.tools.resolve()
    if args.java_home:
        jdk = args.java_home.resolve()/'bin'
    else:
        installed = sorted(tools.glob('jdk*/bin/javac'))
        javac = installed[0] if installed else shutil.which('javac')
        if not javac:
            parser.error('Supply --java-home or JAVA_HOME')
        jdk = Path(javac).resolve().parent
    android, build = tools/'android-35/android.jar', tools/'android-15'
    outputs = [ROOT/'build-native/offline-apk/classes.jar',ROOT/'build-native/apk/classes.jar']
    app = args.app_classes.resolve() if args.app_classes else next((p for p in outputs if p.is_file()),None)
    if not app or not app.is_file():
        parser.error('Build the app first or supply --app-classes')
    unsigned_only = args.unsigned or (focused and args.keystore is None)
    default_name = 'unsigned.apk' if unsigned_only else 'native-tests.apk'
    output = (args.output or ROOT/'build-native/instrumentation'/default_name).resolve()
    key = args.keystore or ROOT/'signing/test-key.p12'
    if not unsigned_only and not key.is_file():
        parser.error('Supply the local app --keystore or use --unsigned')
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as temporary:
        tmp = Path(temporary)
        classes, dex, manifest = tmp/'classes', tmp/'dex', tmp/'AndroidManifest.xml'
        classes.mkdir()
        dex.mkdir()
        tree = ET.parse(ROOT/'tests/AndroidManifest.xml')
        ns = 'http://schemas.android.com/apk/res/android'
        ET.register_namespace('android', ns)
        if args.only:
            selected='org.openbw.androidtest.NativePcLan'+('201' if args.only=='pc-lan-201' else '200')+'Instrumentation'
        else:
            selected=TEST if focused else None
        if selected:
            for node in tree.getroot().findall('instrumentation'):
                if node.attrib['{'+ns+'}name'] != selected:
                    tree.getroot().remove(node)
            assert len(tree.getroot().findall('instrumentation')) == 1
        sources = [ROOT/'tests/NativeInstrumentation.java',ROOT/'tests/NativeReplayObserver198Instrumentation.java'] if focused else sorted((ROOT/'tests').glob('Native*Instrumentation.java'))
        if args.only:
            sources=[ROOT/'tests'/(selected.rsplit('.',1)[1]+'.java')]
        tree.write(manifest, encoding='utf-8', xml_declaration=True)
        subprocess.run([jdk/'javac','-encoding','UTF-8','-source','8','-target','8','-classpath',
                        str(android)+':'+str(app),'-d',classes,
                        *sources], check=True)
        jar = tmp/'tests.jar'
        subprocess.run([jdk/'jar','cf',jar,'-C',classes,'.'],check=True)
        subprocess.run([jdk/'java','-cp',build/'lib/d8.jar','com.android.tools.r8.D8','--min-api','26',
                        '--lib',android,'--classpath',app,'--output',dex,jar],check=True)
        unsigned = tmp/'unsigned.apk'
        subprocess.run([build/'aapt2','link','-I',android,'--manifest',manifest,'-o',unsigned],check=True)
        with zipfile.ZipFile(unsigned, 'a') as apk:
            apk.write(dex/'classes.dex','classes.dex')
        aligned = output if unsigned_only else tmp/'aligned.apk'
        subprocess.run([build/'zipalign','-f','4',unsigned,aligned],check=True)
        if not unsigned_only:
            signing=[jdk/'java','-jar',build/'lib/apksigner.jar','sign','--ks',key]
            if args.key_alias:
                signing+=['--ks-key-alias',args.key_alias]
            if args.password_env:
                signing+=['--ks-pass','env:'+args.password_env]
            elif not args.keystore:
                signing+=['--ks-key-alias','openbw-test','--ks-pass','pass:android','--key-pass','pass:android']
            subprocess.run([*signing,'--out',output,aligned],check=True)
    print(output)

if __name__=='__main__':
    main()
