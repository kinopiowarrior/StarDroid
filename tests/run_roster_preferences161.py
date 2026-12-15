#!/usr/bin/env python3
"""Run roster/preference policy and unmodified frontend callbacks with host adapters."""
from pathlib import Path
import argparse, hashlib, json, os, subprocess
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1]
JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'
METHODS=['setObserverRole159','openLocalRace159','drawLocalRace159','drawCustomPlayers160','newCustomSetup113','rememberMatchChoices161','rememberGameSpeed161','selectCustomMap','cycleCustomMode','matchOptionsForMap114','lobbyColorEditable','selectLobbyColor','closeLobbyColors','changeLobbySetting','drawCustom','validateCustomSetup','drawSpeedOptions136','closeMapError161','drawMapError161','campaignParagraph153','campaignChoiceButton156','redBorder','menuHot']
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def digest(text):return hashlib.sha256(text.encode()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,default=ROOT/'.tools/jdk-17.0.21+9');p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/test-deps/json.jar');args=p.parse_args()
 out=ROOT/'build-native/roster-preferences161';out.mkdir(parents=True,exist_ok=True)
 tracked=[JAVA/'MatchSetup.java',JAVA/'MatchPreferences161.java',ROOT/'tests/ObserverRoster161Test.java',ROOT/'tests/MatchPreferences161Test.java',ROOT/'tests/MatchChoicesUi161Harness.java.in',Path(__file__).resolve()]
 before={str(f.relative_to(ROOT)):sha(f) for f in tracked}
 source=(JAVA/'NativeSurface.java').read_text();methods={name:method(source,name)for name in METHODS}
 harness=out/'MatchChoicesUi161Harness.java';harness.write_text((ROOT/'tests/MatchChoicesUi161Harness.java.in').read_text().replace('/* PRODUCTION_METHODS */','\n'.join(m.replace('private ','',1)for m in methods.values())))
 results={}
 def run(name,command):
  result=subprocess.run(list(map(str,command)),capture_output=True,text=True,cwd=ROOT);(out/(name+'.log')).write_text(result.stdout+result.stderr)
  if result.returncode:raise RuntimeError(result.stdout+result.stderr)
  for line in result.stdout.splitlines():
   if line.startswith('RESULT '):results[name]=json.loads(line[7:]);print(name,line)
 classes=out/'classes';classes.mkdir(parents=True,exist_ok=True)
 run('compile',[args.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',args.json_jar,'-d',classes,*tracked[:4],harness])
 for name in ['ObserverRoster161Test','MatchPreferences161Test','MatchChoicesUi161Harness']:run(name,[args.java_home/'bin/java','-cp',str(classes)+os.pathsep+str(args.json_jar),'org.openbw.androidtest.'+name])
 # Dispatch checks bind tested red-dialog methods to production input/draw paths.
 assert 'if (drawMapError161(c)) return;' in method(source,'drawModal')
 assert 'if(modal.equals("map-error")){closeMapError161();return;}' in method(source,'modalBack')
 assert 'if(symbol==13){if(down&&modal.equals("map-error")){resetDesktop(false);closeMapError161();}' in method(source,'desktopKey')
 assert 'if(multiplayerSetup)nearbySetup=newCustomSetup113(true);else customSetup=newCustomSetup113(false);' in method(source,'showCustom')
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Owned sources changed during test'
 after=(JAVA/'NativeSurface.java').read_text();assert all(method(after,n)==m for n,m in methods.items()),'Production methods changed during test'
 report={'passed':all(r['passed']for r in results.values()),'build':161,'sourceSha256':before,'nativeSurfaceMethodsSha256':{n:digest(m)for n,m in methods.items()},'jsonJarSha256':sha(args.json_jar),'results':results,'dispatchChecks':4,'scope':'Production MatchSetup role transitions for all 255 controller masks on one through eight starts; minimum added computers, retained opponents, color/race/team relocation, explicit edits, capacity, UMS/network exclusion, legacy eight-AI save round trips. Production preferences JSON and exact NativeSurface local/host callbacks, map changes, UMS round trip, process restart via copied storage, in-game standard speed, observer dropdown and start validation. Campaign-style error draw calls and OK action at three widths with/without menu artwork.','limits':['Host Canvas/font and preference/room adapters; not physical Android artwork, touch, or SharedPreferences disk tests.','Match frame/timing and campaign AI are not changed or tested here.','Only the seven existing lobby speeds persist into new lobbies; extended in-game speed multipliers remain in-game choices.']}
 (ROOT/'validation/roster-preferences161.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
