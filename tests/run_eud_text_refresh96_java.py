#!/usr/bin/env python3
"""Compile production Java text presentation with isolated graphics/audio stubs."""
from pathlib import Path
import hashlib,json,os,shutil,subprocess
root=Path(__file__).resolve().parents[1];out=root/'build-native/eud-text-refresh96-java';out.mkdir(parents=True,exist_ok=True)
src=root/'app/src/main/java/org/openbw/androidtest';files=[src/(name+'.java') for name in ['NativeMapInfo','NativeScenarioText','NativeCampaign','GameLanguage']]+[root/'tests/EudTextRefresh96Test.java']
jar=root/'build-native/json-20240303.jar';java=Path(os.environ['JAVA_HOME'])/'bin/java' if os.environ.get('JAVA_HOME') else Path(shutil.which('java'))
compiler=java.with_name('javac');source_files=files+[src/'NativeSurface.java',root/'native-engine/web/eud_text96.h',Path(__file__)]
def source_hashes():return {str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in source_files}
before=source_hashes();commands=[[str(compiler),'-encoding','UTF-8','--release','8','-proc:none','-nowarn','-classpath',str(jar),'-d',str(out),*map(str,files)],[str(java),'-cp',str(out)+os.pathsep+str(jar),'org.openbw.androidtest.EudTextRefresh96Test']];steps=[]
for command in commands:
    run=subprocess.run(command,text=True,encoding='utf-8',capture_output=True);output=run.stdout+run.stderr;print(output,end='',flush=True);steps.append(dict(command=command,passed=run.returncode==0,output=output))
    if run.returncode:break
stable=before==source_hashes();report=dict(passed=len(steps)==2 and all(s['passed'] for s in steps) and stable,physicalDevices=False,sourcesUnchangedDuringRun=stable,sourceSha256=before,steps=steps)
(root/'validation/eud-text-refresh96-java.json').write_text(json.dumps(report,indent=2)+'\n');raise SystemExit(0 if report['passed'] else 1)
