#!/usr/bin/env python3
"""Run exact campaign menu flows with controlled presentation and installed-file adapters."""
from pathlib import Path
import argparse,subprocess,json,os,hashlib
R=Path(__file__).resolve().parents[1];S=R/'app/src/main/java/org/openbw/androidtest'
def main():
 p=argparse.ArgumentParser();p.add_argument('--java-home',type=Path,default=R/'.tools/jdk-17.0.21+9');p.add_argument('--json-jar',type=Path,default=R/'build-native/test-deps/json.jar');a=p.parse_args()
 out=R/'build-native/campaign-presentation156';out.mkdir(parents=True,exist_ok=True)
 files=[S/'CampaignProgress.java',S/'CampaignCatalog.java',S/'CinematicCatalog.java',S/'CampaignPresentation153.java',S/'NativeSurface.java',R/'tests/CampaignPresentation156Test.java.in',Path(__file__).resolve(),R/'app/src/main/assets/native/missions.json',R/'app/src/main/assets/native/ui-languages.tsv']
 sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest();before={str(f.relative_to(R)):sha(f)for f in files}
 source=(S/'NativeSurface.java').read_text()
 def method(name):
  start=source.index('  private '+name);opening=source.index('{',start);depth=1;end=opening+1
  while depth:
   depth+=(source[end]=='{')-(source[end]=='}');end+=1
  return source[start:end]
 names=['void missionList(', 'boolean missionAvailable152(', 'void openCampaign153(', 'void answerCampaign153(', 'void drawCampaignWarning152(', 'void campaignParagraph153(', 'boolean drawCampaignAdvisory153(', 'void campaignChoiceButton156(', 'void recordCampaignStarted156(', 'void startMission(']
 harness=out/'CampaignPresentation156Test.java';harness.write_text((R/'tests/CampaignPresentation156Test.java.in').read_text().replace('@METHODS@','\n'.join(method(n)for n in names)))
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-cp',str(a.json_jar),'-d',str(out/'classes'),str(harness),*[str(f)for f in files[:4]]],check=True)
 r=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.CampaignPresentation156Test',str(R/'app/src/main/assets/native/missions.json')],capture_output=True,text=True)
 print(r.stdout+r.stderr);(out/'run.log').write_text(r.stdout+r.stderr);r.check_returncode();result=json.loads(next(row[7:]for row in r.stdout.splitlines()if row.startswith('RESULT ')))
 # Verify production dispatch reaches the tested callbacks, including Escape and Enter.
 assert all(('glueButton(c, %s, null, () -> openCampaign153(%s));'%(widget,race))in source for widget,race in[(6,2),(7,1),(8,0)])
 assert 'if (drawCampaignAdvisory153(c)) return;' in source
 assert 'if(modal.equals("campaign-advisory153")){answerCampaign153(false);return;}' in method('void modalBack(')
 assert 'if(symbol==13){if(down&&modal.equals("campaign-advisory153")){resetDesktop(false);answerCampaign153(true);}' in source
 entries={row.split('\t')[0].replace('\\n','\n'):row.split('\t')for row in files[-1].read_text().splitlines()if row and not row.startswith('#')}
 keys=[race+' Campaign\nincomplete'for race in['Terran','Zerg','Protoss']]+['Do you wish to play the '+race+' Campaign anyway?'for race in['Terran','Zerg','Protoss']]+['We recommend that you complete the '+name+(' Campaigns'if' and 'in name else' Campaign')+' before playing this campaign.'for name in['Terran','Zerg','Protoss','Terran and Zerg','Protoss and Terran']]
 for key in keys:assert key in entries and len(entries[key])==9 and all(cell.strip()for cell in entries[key]),key
 assert before=={str(f.relative_to(R)):sha(f)for f in files},'Source changed during tests'
 assert method('void startMission(').rstrip().endswith('recordCampaignStarted156();\n  }')
 assert 'recordCampaignStarted156' not in method('void loadMission152(')
 assert 'recordCampaignStarted156' not in method('void answerCampaign153(')
 loaded=method('void loadSlot(');assert loaded.index('recordCampaignStarted156();')>loaded.index('renderWorld132(world,0,clock);music("game")') and loaded.index('recordCampaignStarted156();')<loaded.index('} catch(Exception e)')
 saves=method('void openSaves(');assert 'if(replayGame)return;' in saves and 'if(page.equals("game"))multiplayerSaves=nearby!=null;' in saves
 assert loaded.index('saved.close();return;')<loaded.index('NativeBridge.restoreState(saved.state)')
 for entry in ['void showMain(', 'void showCampaign(']:
  body=method(entry);assert 'replayGame=false;' in body and 'multiplayerGame=false;' in body
 result.update(testedBuild=156,sourceSha256=before,dispatchChecks=6,translationCells=99,scope='Exact NativeSurface mission list construction, availability, popup open/accept/cancel and Canvas/font draw calls. All six campaigns, completion masks, both override states, two profiles, missing files, cinematics, earned variants/secret, fixed portrait anchors, red popup borders/buttons and artwork fallback. Exact startMission and recordCampaignStarted156 run with injected start failure; serialized per-campaign starts, immutable saved owners, legacy wins, exclusions, cancellation, and no progress manufactured. loadSlot call ordering is checked against its successful restore branch.',limits=['Controlled Java Canvas/font adapters record presentation calls; this is not a phone screenshot or original-font raster test','Campaign data, progress and presentation policy are production Java; engine scenario scripts are not simulated'])
 (R/'validation/campaign-presentation156.json').write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
