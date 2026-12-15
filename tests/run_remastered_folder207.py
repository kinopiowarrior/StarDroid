#!/usr/bin/env python3
"""Exercise the production SAF folder router and read-only CASC source views."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile
import zipfile
from run_lobby_ui94 import method

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--jdk', type=Path, default=root/'.tools/jdk-17.0.21+9')
parser.add_argument('--json-jar', type=Path, default=root/'build-native/test-deps/json.jar')
parser.add_argument('--report', type=Path)
args = parser.parse_args()
java = root/'app/src/main/java'
p = java/'org/openbw/androidtest'
t = root/'tests'
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    # Use host adapters for Android document providers and native methods. All
    # routing, staging, size limits, metadata lookup and cleanup are production code.
    stub = out/'org/openbw/androidtest'
    stub.mkdir(parents=True)
    (stub/'NativeBridge.java').write_text('package org.openbw.androidtest; final class NativeBridge {static byte[] archiveText(String p){return null;} static byte[] mapScenario(String p)throws java.io.IOException{throw new java.io.IOException();}}')
    controller = (p/'MainActivity.java').read_text()
    worker = (t/'FolderImport199Harness.java.in').read_text().replace('/* METHODS */', '\n'.join(
        method(controller,name) for name in ('installGameContent199','importInstallationFolder199','beginRemasteredImport140')))
    harness = stub/'FolderImport199Harness.java'
    harness.write_text(worker)
    clock = out/'android/os/SystemClock.java'; clock.parent.mkdir(parents=True)
    clock.write_text('package android.os; public final class SystemClock {public static long uptimeMillis(){return System.nanoTime()/1000000;}}')
    sources = [p/(s+'.java') for s in ['GameFolderDocuments199','RemasteredDocuments','RemasteredPack']]
    sources += [harness,clock,t/'RemasteredFolder207Test.java',*sorted((t/'remastered_saf126').rglob('*.java'))]
    cp = str(args.json_jar)
    subprocess.run([args.jdk/'bin/javac','-encoding','UTF-8','-sourcepath',os.pathsep.join(map(str,[out,java])),
                    '-cp',cp,'-d',out,*sources],check=True)
    cp = os.pathsep.join([str(out),cp])
    def run(name, work):
        result = subprocess.check_output([args.jdk/'bin/java','--add-opens','java.base/java.io=ALL-UNNAMED',
                    '-cp',cp,'org.openbw.androidtest.'+name,out/work],text=True)
        print(result.strip())
        return result.strip()
    new = run('RemasteredFolder207Test','scratch')
    retained = json.loads(run('RemasteredSaf126Test','retained'))
    fixtures = out/'fixtures'
    fixtures.mkdir()
    with zipfile.ZipFile(fixtures/'base.zip','w') as archive:
        for index, name in enumerate(('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')):
            archive.writestr('Folder/Game/'+name,b'MPQ\x1a'+bytes(27)+bytes([index]))
    ui = subprocess.check_output([args.jdk/'bin/java','-cp',cp,'org.openbw.androidtest.FolderImport199Harness',out/'controller',
          fixtures,root/'app/src/main/assets/missions',root/'app/src/main/assets/native/ui-languages.tsv'],text=True)
    ui = json.loads(next(line[7:] for line in ui.splitlines() if line.startswith('RESULT ')))
    print(ui)
    if args.report:
        args.report.write_text(json.dumps({'build':207,'passed':True,'coverage':new,'retained':retained,'activityWorker':ui,
            'scope':'Production Java router and selected-volume staging against a generated Linux document provider with real seekable descriptors and a 16 MiB source segment. Physical Xiaomi provider and full Battle.net data were unavailable.'},indent=2)+'\n')
