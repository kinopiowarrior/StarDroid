#!/usr/bin/env python3
"""Run current decoder/timing counterexamples without proprietary game data."""
import argparse,hashlib,json,shutil,subprocess
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/options-defaults111')
    p.add_argument('--report',type=Path,default=ROOT/'validation/options-defaults111.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    a.report.unlink(missing_ok=True)
    tracked=[SRC/'GameLanguage.java',SRC/'NativeScenarioText.java',ROOT/'native-engine/eud_timing99.h',ROOT/'native-engine/web/eud_graphics96.h',ROOT/'tests/OptionsDefaults111Test.java',ROOT/'tests/eud_options_defaults111.cpp',Path(__file__)]
    before={str(x.relative_to(ROOT)):sha(x) for x in tracked}
    graphics=(ROOT/'native-engine/web/eud_graphics96.h').read_text()
    (out/'options_graphics111.inc').write_text(graphics[:graphics.index('size_t eud96_graphics_header_end96(')])
    java=out/'org/openbw/androidtest';java.mkdir(parents=True,exist_ok=True)
    # Unused dependencies of the complete production decoder/language classes.
    # The tested decode and map-encoding methods run unchanged.
    (java/'NativeBridge.java').write_text('package org.openbw.androidtest; final class NativeBridge {static byte[] archiveText(String p){return null;}}\n')
    (java/'NativeMapInfo.java').write_text('''package org.openbw.androidtest;
import java.util.HashMap;
final class NativeMapInfo {
 static final class Section {int length,offset;}
 static final class Scan {final HashMap<String,Section> last=new HashMap<>();Section wideStrings,strings;}
 static boolean useWideStrings(Scan s,int v){throw new UnsupportedOperationException();}
 static int u16(byte[] b,int p){throw new UnsupportedOperationException();}
 static long u32(byte[] b,int p){throw new UnsupportedOperationException();}
}
''')
    compiler=['javac'] if shutil.which('javac') else ['java','-m','jdk.compiler/com.sun.tools.javac.Main']
    commands=[[*compiler,'-source','8','-target','8','-encoding','UTF-8','-d',str(out/'classes'),str(java/'NativeBridge.java'),str(java/'NativeMapInfo.java'),str(SRC/'GameLanguage.java'),str(SRC/'NativeScenarioText.java'),str(ROOT/'tests/OptionsDefaults111Test.java')],
              ['java','-cp',str(out/'classes'),'org.openbw.androidtest.OptionsDefaults111Test'],
              ['g++','-std=c++17','-O2','-I'+str(ROOT/'native-engine'),'-I'+str(out),str(ROOT/'tests/eud_options_defaults111.cpp'),'-o',str(out/'timing')],
              [str(out/'timing')]]
    results=[];steps=[]
    for i,cmd in enumerate(commands):
        run=subprocess.run(cmd,cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=120)
        log=out/(str(i)+'.log');log.write_text(run.stdout);steps.append({'command':cmd,'passed':run.returncode==0,'logSha256':sha(log)})
        if run.returncode:raise RuntimeError(run.stdout)
        for line in run.stdout.splitlines():
            if line.startswith('RESULT '):results.append(json.loads(line[7:]));print(line,flush=True)
    stable=before=={str(x.relative_to(ROOT)):sha(x) for x in tracked}
    report={'testedBuild':111,'passed':stable and len(results)==2 and all(r['passed'] for r in results),'sourceSha256':before,'sourcesUnchangedDuringRun':stable,'results':results,'steps':steps,'limits':['Exercises actual map string decoder and timing function, not a complete map run.','Wireframe test compiles unchanged production allocation/descriptor code with synthetic resource bytes and adapters for asset loading/cache payloads; it does not render pixels.','No physical Android test.']}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    if not report['passed']:raise RuntimeError('Source changed or a result is missing')
if __name__=='__main__':main()
