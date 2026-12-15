#!/usr/bin/env python3
"""Compile production Java cinematic cancellation with isolated graphics/audio stubs."""
from pathlib import Path
import argparse,hashlib,json,os,shutil,subprocess
root=Path(__file__).resolve().parents[1];out=root/'build-native/ums-cinematic111-java';out.mkdir(parents=True,exist_ok=True)
src=root/'app/src/main/java/org/openbw/androidtest';files=[src/(name+'.java') for name in ['NativeMapInfo','NativeScenarioText','NativeCampaign','GameLanguage']]+[root/'tests/CinematicSkip111Test.java']
p=argparse.ArgumentParser();p.add_argument('--json-jar',type=Path,required=True);p.add_argument('--java-home',type=Path);a=p.parse_args();jar=a.json_jar.resolve();java=a.java_home.resolve()/'bin/java' if a.java_home else Path(os.environ['JAVA_HOME'])/'bin/java' if os.environ.get('JAVA_HOME') else Path(shutil.which('java'))
compiler=java.with_name('javac');template=root/'tests/CinematicBack111Test.java.in';source_files=files+[src/'NativeSurface.java',template,Path(__file__)]
surface=(src/'NativeSurface.java').read_text();start=surface.index('  void back() {');end=surface.index('  private void drawGameChat96',start)
back=out/'CinematicBack111Test.java';back.write_text(template.read_text().replace('__PRODUCTION_BACK__',surface[start:end]))
files=files+[back]
def source_hashes():return {str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in source_files}
before=source_hashes();commands=[[str(compiler),'-encoding','UTF-8','--release','8','-proc:none','-nowarn','-classpath',str(jar),'-d',str(out),*map(str,files)],[str(java),'-cp',str(out)+os.pathsep+str(jar),'org.openbw.androidtest.CinematicSkip111Test'],[str(java),'-cp',str(out)+os.pathsep+str(jar),'org.openbw.androidtest.CinematicBack111Test']];steps=[]
for command in commands:
    run=subprocess.run(command,text=True,encoding='utf-8',capture_output=True);output=run.stdout+run.stderr;print(output,end='',flush=True);steps.append(dict(command=command,passed=run.returncode==0,output=output))
    if run.returncode:break
stable=before==source_hashes();report=dict(build=111,passed=len(steps)==3 and all(s['passed'] for s in steps) and stable,inputSha256={str(jar):hashlib.sha256(jar.read_bytes()).hexdigest()},physicalDevices=False,sourcesUnchangedDuringRun=stable,sourceSha256=before,steps=steps)
(root/'validation/ums-cinematic111-java.json').write_text(json.dumps(report,indent=2)+'\n');raise SystemExit(0 if report['passed'] else 1)
