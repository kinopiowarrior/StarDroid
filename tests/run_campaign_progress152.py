#!/usr/bin/env python3
"""Per-profile campaign graph and exact worker-owned unlock override regression."""
from pathlib import Path
import argparse,subprocess,json,os,hashlib
R=Path(__file__).resolve().parents[1];S=R/'app/src/main/java/org/openbw/androidtest'
def main():
 p=argparse.ArgumentParser();p.add_argument('--java-home',type=Path,default=R/'.tools/jdk-17.0.21+9');p.add_argument('--json-jar',type=Path,default=R/'build-native/test-deps/json.jar');a=p.parse_args()
 out=R/'build-native/campaign-progress152';out.mkdir(parents=True,exist_ok=True)
 files=[S/'CampaignProgress.java',S/'CampaignCatalog.java',S/'NativeSurface.java',R/'tests/CampaignProgress152Test.java.in',Path(__file__).resolve(),S/'CinematicCatalog.java',R/'app/src/main/assets/native/missions.json']
 sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest();before={str(f.relative_to(R)):sha(f)for f in files}
 surface=files[2].read_text();a1=surface.index('  void setCampaignUnlockAll152(');b=surface.index('  private void loadGraphicsSettings()',a1)
 method=surface[a1:b]
 def method_body(name):
  start=surface.index('  private '+name);opening=surface.index('{',start);depth=1;end=opening+1
  while depth:
   depth+=(surface[end]=='{')-(surface[end]=='}');end+=1
  return surface[start:end]
 flows='\n'.join(method_body(name)for name in ['void recordCampaignCompletion(', 'JSONObject nextCampaignMission152(', 'JSONObject missionById152(', 'boolean missionAvailable152('])
 generated=out/'CampaignProgress152Test.java';generated.write_text(files[3].read_text().replace('@LIVE_METHOD@',method).replace('@FLOW_METHODS@',flows))
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-cp',str(a.json_jar),'-d',str(out/'classes'),str(generated),str(files[0]),str(files[1]),str(S/'CinematicCatalog.java')],check=True)
 r=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.CampaignProgress152Test',str(R/'app/src/main/assets/native/missions.json')],capture_output=True,text=True)
 print(r.stdout+r.stderr);(out/'run.log').write_text(r.stdout+r.stderr);r.check_returncode()
 result=json.loads(next(row[7:]for row in r.stdout.splitlines()if row.startswith('RESULT ')))
 assert before=={str(f.relative_to(R)):sha(f)for f in files},'Source changed during tests'
 result.update(sourceSha256=before,scope='Real CampaignProgress and exact NativeSurface worker mutation with controlled queue/preferences/UI adapters: all six campaign graphs, Terran skipped numbers, both BW Terran branches, six BW Zerg variants, earned secret mission, legacy JSON migration, immutable owners, deletion/recreation, per-profile override versus completed marks, commit false/exception rollback, busy/deleted/shutdown queues.',productionFlow='Exact result recording, authored/fallback scenario resolution, immutable save owner/replay/multiplayer exclusions and cinematic launch availability using current missions.json',limits=['No Android device or visual campaign UI test','Native scenario effects are not simulated'])
 (R/'validation/campaign-progress152.json').write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
