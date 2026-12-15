#!/usr/bin/env python3
"""Exercise real statistics, profile archives and extracted production lifecycle glue."""
from pathlib import Path
import argparse, hashlib, json, os, shutil, subprocess
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def method(source,token):
 start=source.index(token);brace=source.index('{',start);depth=1;i=brace+1
 while depth:
  if source[i]=='{':depth+=1
  elif source[i]=='}':depth-=1
  i+=1
 return source[start:i]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/stats195');p.add_argument('--report',type=Path,default=ROOT/'validation/normal247-stats.json');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 for name in ['classes','fixtures','legacy-fixtures','adapter']:shutil.rmtree(out/name,ignore_errors=True)
 adapter=out/'adapter';adapter.mkdir()
 files=[SRC/(n+'.java') for n in ['PlayerStatistics195','PlayerStatisticsText195','CampaignProgress','CampaignCatalog','PortText','ProfileBackup151']]+[ROOT/'tests/ProfileBackup152Test.java',ROOT/'tests/ProfileBackup156Test.java',ROOT/'tests/PlayerStatistics195Test.java']
 extra=[SRC/'MainActivity.java',SRC/'NativeSurface.java',ROOT/'native-engine/web/sandbox.h',ROOT/'native/save_state.h',ROOT/'app/src/main/assets/native/ui-languages.tsv',ROOT/'tests/PlayerStatisticsLifecycle195Test.java.in',Path(__file__)]
 tracked=files+extra;sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest();before={str(f.relative_to(ROOT)):sha(f) for f in tracked}
 surface=(SRC/'NativeSurface.java').read_text();activity=(SRC/'MainActivity.java').read_text()
 methods='\n'.join(method(surface,'  private void '+name+'(') for name in ['saveProfiles','beginPlayerStatistics195','recordPlayerStatistics195','restorePlayerStatistics195'])
 start=surface.index('      int outcome = replayGame?0:NativeBridge.value(7, 0);');end=surface.index('      advanceMusic();',start)
 template=(ROOT/'tests/PlayerStatisticsLifecycle195Test.java.in').read_text().replace('__METHODS__',methods).replace('__TICK__',surface[start:end]).replace('__PREFERENCES__',method(activity,'  private ProfileBackup151.Preferences profilePreferences151('))
 (adapter/'PlayerStatisticsLifecycle195Test.java').write_text(template)
 stubs={
  'GameLocales149.java':'package org.openbw.androidtest; final class GameLocales149 {static String installedText(String text){return null;}}',
  'SharedPreferences.java':'package android.content; public interface SharedPreferences {String getString(String key,String fallback);Editor edit();interface Editor {Editor putString(String key,String value);boolean commit();}}',
  'Log.java':'package android.util; public final class Log {public static int e(String tag,String text,Throwable failure){return 0;}}'}
 for name,text in stubs.items():(adapter/name).write_text(text)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,files),*map(str,adapter.glob('*.java'))],check=True)
 results={}
 for name,args in [('PlayerStatistics195Test',[str(ROOT/'app/src/main/assets/native/ui-languages.tsv'),str(out/'fixtures')]),('PlayerStatisticsLifecycle195Test',[]),('ProfileBackup156Test',[str(out/'legacy-fixtures')])]:
  r=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.'+name,*args],capture_output=True,text=True)
  (out/(name+'.log')).write_text(r.stdout+r.stderr);print(name+': '+r.stdout+r.stderr);r.check_returncode()
  results[name]=json.loads(next(line[7:] for line in r.stdout.splitlines() if line.startswith('RESULT ')))
 # Bind the wire field order to the actual native producer, not just a matching Java fixture.
 native=(ROOT/'native-engine/web/sandbox.h').read_text();score=method(native,'\tconst char* stats_text(')
 expected=['!observer159 && !defeated_observer169 && i == my_player ? 1 : 0','(int)st.players[i].race','st.players[i].color','st.total_non_buildings_ever_completed[i]','st.total_buildings_ever_completed[i]','st.total_minerals_gathered[i]','st.total_gas_gathered[i]','int(units + buildings)','score_killed[i]','score_lost[i]','score_razed[i]','score_buildings_lost[i]','int(units + kills)','int(buildings + razings)']
 positions=[score.index(token) for token in expected];assert positions==sorted(positions)
 assert 'defeated_observer169?4:outcome' in score
 state=(ROOT/'native/save_state.h').read_text()
 assert 'fields(u.outcome,u.score_killed,u.score_razed,u.score_lost,u.score_buildings_lost' in state
 for counter in ['score_killed','score_lost','score_razed','score_buildings_lost']:
  assert 'ui.'+counter+'=std::move(n.'+counter+');' in state
 # Integration paths outside the extracted helper test are bound to their actual callsites.
 assert 'button(panel,"Player statistics",this::showPlayerStatistics195)' in method(activity,'  private void showHome(')
 assert activity.count('button(panel,"Player statistics"')==1
 popup=method(activity,'  private void showPlayerStatistics195(String requested)')
 assert 'new AlertDialog.Builder(this)' in popup and 'new ScrollView(this)' in popup and 'setTextIsSelectable(true)' in popup
 assert 'prefs.edit()' not in popup and 'setTitle(PortText.text("Player statistics")+" — "+profile)' in popup
 assert 'info.put(PlayerStatistics195.SAVE_KEY,statisticsSession195.json())' in method(surface,'  private void saveSlot(')
 assert 'restorePlayerStatistics195(info)' in method(surface,'  private void loadSlot(')
 assert 'beginPlayerStatistics195(owner,PlayerStatistics195.CAMPAIGN)' in method(surface,'  private void loadMission152(')
 assert 'if(customSetup.localObserver159){statisticsSession195=null' in method(surface,'  private void startSkirmish(')
 engine=method(surface,'  private void openNearby(')
 assert 'statisticsResumed195=true;statisticsSession195=null;NativeBridge.multiplayerRestore(state)' in engine
 assert 'statisticsResumed195=false;statisticsSession195=null' in engine
 assert 'if(!statisticsResumed195&&!nearby.observing204())beginPlayerStatistics195(statisticsOwner195,PlayerStatistics195.MULTIPLAYER)' in engine
 for key in ['Player statistics','Choose player','Player IDs, statistics, campaign progress and saved games imported.','This replaces all current Player IDs, statistics, campaign progress and saved games. Export them first if you want to keep them.','Completed games','Units killed','Campaign stages completed','Match statistics are recorded for games started in 1.9.5 or later.','Replays, observers, old saved games and resumed multiplayer games are not counted.']:
  rows=[r.split('\t') for r in (ROOT/'app/src/main/assets/native/ui-languages.tsv').read_text().splitlines() if r.split('\t')[0]==key]
  assert len(rows)==1 and len(rows[0])==9 and all(rows[0]),key
 assert before=={str(f.relative_to(ROOT)):sha(f) for f in tracked},'Production source changed during run'
 report={'passed':True,'testedBuild':247,'versionName':'1.9.66','results':results,'sourceSha256':before,'physicalAndroidTested':False,'scope':'Real aggregation, strict wire/JSON parsing, stable profile identity, durable credited ranges, new-save reload deduplication, branch-aware existing progress, nine-language plain-text presentation, native wire ordering, actual ZIP/rollback transactions and older backup compatibility. Extracted production lifecycle/preferences methods run with deterministic SharedPreferences/native bridge adapters, including defeat before observer transition and commit failures. Android dialog drawing and physical multiplayer devices are not emulated.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
