#!/usr/bin/env python3
"""Verify final1.9.2 registry removal, retained App Options unlock, titles and progression."""
from pathlib import Path
import argparse, hashlib, json, os, subprocess, shutil
from run_lobby_ui94 import method
R=Path(__file__).resolve().parents[1];S=R/'app/src/main/java/org/openbw/androidtest'
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,default=R/'.tools/jdk-17.0.21+9');p.add_argument('--json-jar',type=Path,default=R/'build-native/json-20240303.jar');p.add_argument('--owned-generation',type=Path);p.add_argument('--report',type=Path,default=R/'validation/final-app192.json');a=p.parse_args()
 out=R/'build-native/final-app192';out.mkdir(parents=True,exist_ok=True);source=(S/'NativeSurface.java').read_text()
 production='CampaignProgress CampaignCatalog CinematicCatalog CampaignPresentation153 CampaignTitles192 StoryScript151 GameLocales149 LocaleAvailability150 InstalledLanguageKeys149 GameLanguage NativeScenarioText NativeMapInfo MapExpansion116 PortText StockText143 ClassicLayouts140 NativeData ProjectFiles CampaignData StoryData'.split()
 tracked=[S/(n+'.java')for n in production]+[S/'NativeSurface.java',S/'MainActivity.java',R/'tests/run_app_options_campaign152.py',R/'tests/AppOptionsCampaign152Test.java.in',R/'tests/FinalRegistry192Test.java.in',R/'tests/CampaignTitles192Test.java.in',R/'tests/CampaignProgress152Test.java.in',R/'tests/CampaignPresentation156Test.java.in',R/'tests/run_lobby_ui94.py',Path(__file__).resolve(),R/'app/src/main/assets/native/missions.json',R/'app/src/main/assets/native/ui-languages.tsv']
 before={str(f.relative_to(R)):sha(f)for f in tracked};results={}
 def execute(name,template,classes,args=(),stubs=None):
  folder=out/name;folder.mkdir(parents=True,exist_ok=True);harness=folder/(name+'.java');harness.write_text(template);extras=[]
  for filename,text in (stubs or {}).items():
   file=folder/filename;file.write_text(text);extras.append(file)
  subprocess.run([str(a.java_home/'bin/javac'),'-encoding','UTF-8','--release','8','-cp',str(a.json_jar),'-d',str(folder/'classes'),str(harness),*[str(S/(n+'.java'))for n in classes],*map(str,extras)],check=True)
  run=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(folder/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.'+name,*map(str,args)],capture_output=True,text=True);(folder/'run.log').write_text(run.stdout+run.stderr);print(name+': '+run.stdout+run.stderr);run.check_returncode();results[name]=json.loads(next(row[7:]for row in run.stdout.splitlines()if row.startswith('RESULT ')))
 progress=(R/'tests/CampaignProgress152Test.java.in').read_text().replace('@LIVE_METHOD@',method(source,'setCampaignUnlockAll152')).replace('@FLOW_METHODS@','\n'.join(method(source,n)for n in ['recordCampaignCompletion','nextCampaignMission152','missionById152','missionAvailable152']))
 execute('CampaignProgress152Test',progress,['CampaignProgress','CampaignCatalog','CinematicCatalog'],[R/'app/src/main/assets/native/missions.json'])
 presentation=(R/'tests/CampaignPresentation156Test.java.in').read_text().replace('@METHODS@','\n'.join(method(source,n)for n in ['missionList','missionAvailable152','openCampaign153','answerCampaign153','drawCampaignWarning152','campaignParagraph153','drawCampaignAdvisory153','campaignChoiceButton156','recordCampaignStarted156','startMission']))
 presentation=presentation.replace('final Map<String,Runnable> actions=', 'boolean requireCurrentImports160(){return true;}final Map<String,String> missionTitles192=new HashMap<>();String localizedMissionTitle192(JSONObject m){return m.optString("title");}\n    final Map<String,Runnable> actions=')
 execute('CampaignPresentation156Test',presentation,['CampaignProgress','CampaignCatalog','CinematicCatalog','CampaignPresentation153'],[R/'app/src/main/assets/native/missions.json'])
 registry=(R/'tests/FinalRegistry192Test.java.in').read_text().replace('@METHODS@',method(source,'drawRegistry'))
 execute('FinalRegistry192Test',registry,['CampaignProgress','CampaignCatalog'])
 app_report=R/'validation/final-app-options192.json'
 subprocess.run(['python3',str(R/'tests/run_app_options_campaign152.py'),'--java-home',str(a.java_home),'--json-jar',str(a.json_jar),'--output',str(out/'app-options'),'--build','179','--report',str(app_report)],check=True)
 results['AppOptionsCampaign152Test']=json.loads(app_report.read_text())
 titles=(R/'tests/CampaignTitles192Test.java.in').read_text().replace('@METHOD@',method(source,'localizedMissionTitle192'))
 stubs={'NativeBridge.java':'package org.openbw.androidtest;class NativeBridge {static final java.util.Map<String,byte[]> assets=new java.util.HashMap<>();static int lastSlot;static byte[] archiveText(String p){return null;}static byte[] asset(int slot,String path){lastSlot=slot;return assets.get(slot+":"+path);} }','NearbyProtocol.java':'package org.openbw.androidtest;class NearbyProtocol{static final int MAX_MAP=64*1024*1024;}','NativeMapArchive.java':'package org.openbw.androidtest;class NativeMapArchive{static void inspect(java.io.File f,long max){throw new AssertionError("Unused map import");}}'}
 execute('CampaignTitles192Test',titles,[n for n in production if n not in ['CampaignProgress','CampaignPresentation153']],([a.owned_generation,R/'app/src/main/assets/native/missions.json']if a.owned_generation else []),stubs)
 # Both original-art and fallback drawing routes use localized caption lookup.
 assert 'String label = historyLabel(m);' in method(source,'drawHistory')
 assert 'String title = historyLabel(m);' in method(source,'drawModal')
 assert all(name not in source for name in ['profile-campaign','openCampaignAccess192','confirmCampaignAccess192','drawCampaignAccess192','campaignAccessProfile192']), 'Registry-only unlock UI remains'
 activity=(S/'MainActivity.java').read_text()
 assert 'button(campaignProgress, "Unlock all missions", this::chooseCampaignUnlock152)' in activity
 assert 'setCampaignUnlock152(name,!unlocked)' in method(activity,'chooseCampaignUnlock152')
 assert 'game.setCampaignUnlockAll152(name,enabled,finished' in method(activity,'setCampaignUnlock152')
 assert 'campaignTitles192.clear();missionTitles192.clear();' in method(source,'loadArchives')
 assert 'NativeBridge.open(' not in method(source,'localizedMissionTitle192')
 assert 'scenarioTitle' not in (S/'CampaignTitles192.java').read_text()
 entries={row.split('\t')[0]:row.split('\t')for row in (R/'app/src/main/assets/native/ui-languages.tsv').read_text().splitlines()if row and not row.startswith('#')}
 for key in ['Campaign progress','Unlock all missions','All missions unlocked','Use normal progression','All campaign missions are unlocked for this Player ID.','Unlock every campaign mission for this Player ID without marking missions completed.']:
  assert key in entries and len(entries[key])==9 and all(cell.strip()for cell in entries[key]),key
 after={str(f.relative_to(R)):sha(f)for f in tracked};assert before==after,'Production source changed during run; rerun this current-source gate'
 owned={}
 if a.owned_generation:
  for m in json.loads((R/'app/src/main/assets/native/missions.json').read_text()):
   opening='rez/estz09bx.txt'if m['id']=='expbonus'else m.get('opening');f=a.owned_generation/'locales/enus/assets'/opening;owned[str(f.relative_to(a.owned_generation))]=sha(f)
 report={'passed':all(r['passed']for r in results.values()),'release':'1.9.2 normal','build':179,'sourceSha256':before,'sourcesUnchangedDuringRun':True,'results':results,'ownedEnglishTitlecardSha256':owned,'physicalAndroidTested':False,'scope':'Exact production registry rendering in24 combinations confirms the extra unlock control is absent in both original-art and fallback UI, with ordinary profile callbacks retained. Exact App Options mutation and Surface worker unlock mutation preserve profile isolation, rollback and earned progress. All-six campaign availability/presentation/progression and profile migration. Production titlecard parser/cache and exact localizedMissionTitle192 against actual locale resolver: independent menu/campaign choice, SD/HD language precedence, CP1251 and UTF8, malformed/missing fallback, archived story-slot boundary, secret title, cache file/locale/resource invalidation. Owned titlecards checked against every current mission; internal CHK titles deliberately excluded because real original maps contain wrong/placeholder filenames.','limits':['Canvas/font and native archive reads use controlled host adapters, not Android screenshots or a physical device','Non-English caption fixtures test encoding/selection only; caller-owned recovered retail campaign/story text is English','Captions follow Audio/Campaign language; without installed authored translated titlecards canonical English remains']}
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
