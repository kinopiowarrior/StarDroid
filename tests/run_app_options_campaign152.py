#!/usr/bin/env python3
"""Exercise the exact MainActivity campaign option method with host adapters."""
import argparse,hashlib,json,os,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/test-deps/json.jar');p.add_argument('--output',type=Path,default=ROOT/'build-native/app-options-campaign152');p.add_argument('--build',type=int,default=152);p.add_argument('--report',type=Path);a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 paths=[SRC/'MainActivity.java',SRC/'CampaignProgress.java',SRC/'CampaignCatalog.java',ROOT/'tests/AppOptionsCampaign152Test.java.in',Path(__file__).resolve()]
 sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest();before={str(f.relative_to(ROOT)):sha(f)for f in paths}
 activity=paths[0].read_text();start=activity.index('  private void setCampaignUnlock152(');end=activity.index('  private ProfileBackup151.Preferences profilePreferences151()',start)
 method=activity[start:end].strip();source=(ROOT/'tests/AppOptionsCampaign152Test.java.in').read_text().replace('@PRODUCTION_METHOD@',method)
 generated=out/'MainActivity.java';generated.write_text(source)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-cp',str(a.json_jar),'-d',str(out/'classes'),str(generated),str(paths[1]),str(paths[2])],check=True)
 r=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.MainActivity'],text=True,capture_output=True)
 (out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr);r.check_returncode()
 result=json.loads(next(x[7:]for x in r.stdout.splitlines()if x.startswith('RESULT ')))
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in paths},'Source changed during validation'
 result.update(testedBuild=a.build,sourceSha256=before,extractedMethodSha256=hashlib.sha256(method.encode()).hexdigest(),scope='Exact production MainActivity option mutation with real CampaignProgress/CampaignCatalog and controlled preferences/UI/worker-delegation adapters. Profile isolation, completed/earned access preservation, immutable IDs, legacy records, missing IDs, commit failure, busy operation and resumed/destroyed Activity success/error callbacks. Does not run Android dialogs, real SharedPreferences or NativeSurface worker implementation.')
 (a.report or ROOT/'validation/app-options-campaign152.json').write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
