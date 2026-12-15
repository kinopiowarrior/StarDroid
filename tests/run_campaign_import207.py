#!/usr/bin/env python3
"""Synthetic multilingual import; generates one small campaign and validates it with the native MPQ reader."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--classes', type=Path, default=root/'build-native/offline-apk/classes')
parser.add_argument('--json-jar', type=Path, default=root/'build-native/json-20240303.jar')
args = parser.parse_args()
jdk = Path(os.environ.get('JAVA_HOME', next((root/'.tools').glob('jdk*/bin/javac'),Path('/usr/bin/javac')).parents[1]))
src = root/'app/src/main/java/org/openbw/androidtest'
with tempfile.TemporaryDirectory() as path:
    tmp = Path(path)
    cp = os.pathsep.join(map(str, (tmp, args.classes, args.json_jar)))
    # Use the same native reader as the existing multilingual converter regression.
    subprocess.run(['g++','-std=c++17','-O1','-shared','-fPIC','-I'+str(root/'native-engine'),
                    '-I'+str(jdk/'include'),'-I'+str(jdk/'include/linux'),root/'tests/locale_map_reader149.cpp',
                    '-lz','-o',tmp/'liblocaleimport149.so'],check=True)
    bridge = tmp/'NativeBridge.java'
    bridge.write_text('package org.openbw.androidtest; final class NativeBridge { static int decodes; '
                      'static byte[] mapScenario(String path) throws java.io.IOException { decodes++; '
                      'return LocaleImport149Test.asset(path,"staredit\\\\scenario.chk"); } }')
    subprocess.run([jdk/'bin/javac','-encoding','UTF-8','-cp',cp,'-d',tmp,bridge,
                    src/'RemasteredLocales149.java',root/'tests/LocaleImport149Test.java',
                    root/'tests/CampaignImport207Test.java'],check=True)
    subprocess.run([jdk/'bin/java','-ea','-Djava.library.path='+str(tmp),'-cp',cp,
                    'org.openbw.androidtest.CampaignImport207Test',tmp/'work'],check=True)
