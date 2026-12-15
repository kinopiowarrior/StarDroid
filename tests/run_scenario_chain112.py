#!/usr/bin/env python3
"""Execute actual map imports, action41 presenter and extracted production result transition."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,shutil,subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--json-jar',type=Path,required=True);p.add_argument('--java-home',type=Path,required=True);a=p.parse_args()
out=root/'build-native/scenario-chain112';out.mkdir(parents=True,exist_ok=True);classes=out/'classes';classes.mkdir(exist_ok=True)
src=root/'app/src/main/java/org/openbw/androidtest'
files=[src/(name+'.java') for name in ['NativeMaps','NativeScenarioChain112','MatchSetup','NativeMapInfo','NativeScenarioText','NativeCampaign','GameLanguage']]+[root/'tests/ScenarioChain112Test.java',root/'tests/MapFiles92Test.java',root/'tests/CinematicSkip111Test.java']
template=root/'tests/ScenarioAdvance112Harness.java.in';surface=src/'NativeSurface.java';text=surface.read_text();harness=template.read_text()
for marker,name in [('__PRODUCTION_ADVANCE__','advanceMission'),('__PRODUCTION_FOLLOW__','followScenario112')]:
 start=text.index('  private void '+name+'(');brace=text.index('{',start);depth=1;at=brace+1
 while depth:
  if text[at]=='{':depth+=1
  elif text[at]=='}':depth-=1
  at+=1
 harness=harness.replace(marker,text[start:at])
generated=out/'ScenarioAdvance112Harness.java';generated.write_text(harness)
tracked=files+[surface,template,Path(__file__),root/'app/src/main/assets/native/ui-languages.tsv',root/'tests/create_ums_fixtures89.py']
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def snapshot():return {str(path.relative_to(root)):sha(path) for path in tracked}
jar=a.json_jar.resolve();inputs={str(jar):sha(jar)};before=snapshot();fixture=out/'fixtures';subprocess.run(['python3',str(root/'tests/create_ums_fixtures89.py'),'--output-dir',str(fixture)],cwd=root,stdout=subprocess.DEVNULL,check=True)
java=a.java_home.resolve()/'bin/java';commands=[[str(java.with_name('javac')),'-encoding','UTF-8','--release','8','-cp',str(jar),'-d',str(classes),*map(str,files),str(generated)],[str(java),'-cp',str(classes)+os.pathsep+str(jar),'org.openbw.androidtest.ScenarioChain112Test',str(fixture/'ums89-settings.chk')],[str(java),'-cp',str(classes)+os.pathsep+str(jar),'org.openbw.androidtest.MapFiles92Test']]
steps=[]
for command in commands:
 result=subprocess.run(command,cwd=root,capture_output=True,text=True,timeout=180);output=result.stdout+result.stderr;print(output,end='',flush=True);steps.append(dict(command=command,exitCode=result.returncode,passed=result.returncode==0,output=output))
 if result.returncode:break
stable=before==snapshot();report=dict(build=112,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=len(steps)==len(commands) and all(step['passed'] for step in steps) and stable and all(sha(Path(path))==value for path,value in inputs.items()),sourcesUnchangedDuringRun=stable,sourceSha256=before,inputSha256=inputs,generatedHarnessSha256=sha(generated),generatedInputSha256={str(path):sha(path) for path in sorted(classes.rglob('*.class'))},steps=steps,scope='Production import metadata and resolver; actual NativeCampaign action41 poll/save/restore; extracted unchanged NativeSurface advanceMission/followScenario112 with UI/native-launch adapters. Win-only local imported UMS transitions, preserved campaign catalog, no replay/multiplayer chain, path/case/parent normalization, ambiguity, missing files, aliases, legacy .name and saved-map content identity. Retained map-import92 tests. Not a physical Android or full campaign playthrough test.')
(root/'validation/scenario-chain112.json').write_text(json.dumps(report,indent=2)+'\n');raise SystemExit(0 if report['passed'] else 1)
