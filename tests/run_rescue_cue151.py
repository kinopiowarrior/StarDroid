#!/usr/bin/env python3
"""Run real NativeCampaign rescue/transmission policy with synthetic native audio."""
from pathlib import Path
import argparse, hashlib, json, subprocess, os
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True);a=p.parse_args()
out=root/'build-native/audio151/java';out.mkdir(parents=True,exist_ok=True)
src=root/'app/src/main/java/org/openbw/androidtest';sources=[src/(n+'.java') for n in ['NativeCampaign','NativeMapInfo','NativeScenarioText','MapExpansion116','GameLanguage']]+[root/'tests/RescueCue151Test.java']
subprocess.run([a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',a.json_jar,'-d',out,*sources],check=True)
r=subprocess.run([a.java_home/'bin/java','-cp',str(out)+os.pathsep+str(a.json_jar),'org.openbw.androidtest.RescueCue151Test'],text=True,capture_output=True);print(r.stdout+r.stderr);r.check_returncode()
sources.append(Path(__file__))
(root/'validation/rescue-cue151.json').write_text(json.dumps({'passed':True,'scope':'Actual NativeCampaign presenter, synthetic CHK and native audio adapter. Eight-event handover trace matches the retained original expterran03 audit; no live campaign or phone playback.','output':r.stdout.splitlines(),'sourceSha256':{str(f.relative_to(root)):hashlib.sha256(f.read_bytes()).hexdigest() for f in sources},'jsonJarSha256':hashlib.sha256(a.json_jar.read_bytes()).hexdigest()},indent=2)+'\n')
