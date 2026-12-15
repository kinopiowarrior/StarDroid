#!/usr/bin/env python3
"""Verify storage volume selection, moves, interrupted commits and space budgets with the application classes."""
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
src = root/'app/src/main/java/org/openbw/androidtest'
jdk = Path(os.environ.get('JAVA_HOME', next((root/'.tools').glob('jdk*'), '/usr')))/'bin'
if not args.classes.is_dir():
    raise SystemExit('Build the APK Java classes first or supply --classes.')
with tempfile.TemporaryDirectory() as tmp:
    cp = os.pathsep.join(map(str, (tmp, args.classes, args.json_jar)))
    names = ('GraphicsStorage207','ArchiveImports','RemasteredPack','RemasteredClassic140','ContentImportTransaction','ImportRecovery210','NativeCache')
    subprocess.run([jdk/'javac','-encoding','UTF-8','-cp',cp,'-d',tmp,*(src/(name+'.java') for name in names),
                    root/'tests/GraphicsStorage207Test.java',root/'tests/RemasteredImport126Test.java',
                    root/'tests/ColdImportRecovery210Test.java',root/'tests/ContentImportTransaction128Harness.java'],check=True)
    subprocess.run([jdk/'java','-ea','-cp',cp,'org.openbw.androidtest.GraphicsStorage207Test',Path(tmp)/'volumes'],check=True)
    subprocess.run([jdk/'java','-ea','-cp',cp,'org.openbw.androidtest.RemasteredImport126Test',Path(tmp)/'import'],check=True)

    subprocess.run([jdk/'java','-ea','-cp',cp,'org.openbw.androidtest.ColdImportRecovery210Test'],check=True)
    subprocess.run([jdk/'java','-ea','-cp',cp,'org.openbw.androidtest.ContentImportTransaction128Harness',Path(tmp)/'transaction'],check=True)
