#!/usr/bin/env python3
"""Run real profile ZIP/filesystem transactions with fault-injected preferences."""
from pathlib import Path
import argparse, hashlib, json, os, shutil, subprocess
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--java-home',type=Path,required=True)
 p.add_argument('--json-jar',type=Path,required=True)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/profile-backup156')
 p.add_argument('--build',type=int,default=156)
 p.add_argument('--report',type=Path)
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 fixtures=out/'fixtures';shutil.rmtree(fixtures,ignore_errors=True)
 files=[SRC/'ProfileBackup151.java',SRC/'CampaignProgress.java',SRC/'CampaignCatalog.java',ROOT/'tests/ProfileBackup156Test.java']
 tracked=files+[Path(__file__)];sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
 before={str(f.relative_to(ROOT)):sha(f) for f in tracked}
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,files)],check=True)
 r=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.ProfileBackup156Test',str(fixtures)],capture_output=True,text=True)
 (out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr);r.check_returncode()
 result=json.loads(next(line[7:] for line in r.stdout.splitlines() if line.startswith('RESULT ')))
 assert before=={str(f.relative_to(ROOT)):sha(f) for f in tracked},'Source changed during run'
 result.update(testedBuild=a.build,sourceSha256=before,physicalAndroidTested=False,
  scope='Optional per-player startedCampaigns and unlockAll/unlocked validation, started-without-completion roundtrips, start-state rollback, legacy manifest compatibility, completion-versus-access isolation, six-save owner UUID preservation and progression rollback. Production ZIP export/import and actual filesystem rename/recovery with six synthetic save byte streams, real CampaignProgress, injected preference write failures before/after write, malformed archives, 12 interrupted transaction states, empty profiles and AtomicFile backup selection. Android picker/SharedPreferences/device lifecycle are not emulated; native save payloads are opaque roundtrip fixtures.')
 (a.report or ROOT/'validation/profile-backup156.json').write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
