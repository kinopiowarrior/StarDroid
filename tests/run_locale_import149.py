#!/usr/bin/env python3
"""Locale import/projection regression. Requires user-owned offline data; ships no assets."""
import argparse,hashlib,json,subprocess,time,os
from pathlib import Path
R=Path(__file__).resolve().parents[1]
NAMES='ArchiveImports NativeArchive ZipImportBounds ProjectFiles CampaignCatalog CampaignData CinematicCatalog InterfaceData MissionBundle GameContent ContentImportTransaction GameContentImport StoryData MusicData NativeData NativeMapArchive NearbyProtocol Hd2SpritePack RemasteredPack CarbotPack141 InstallationArchive140 ClassicImages140 ClassicStrings140 ClassicLayouts140 RemasteredClassic140 RemasteredLocales149'.split()
def sha(p):
 h=hashlib.sha256()
 with Path(p).open('rb') as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--jdk',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True);p.add_argument('--installation',type=Path,required=True);p.add_argument('--starcraft',type=Path,required=True);p.add_argument('--broodwar',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 if any(out.iterdir()):raise SystemExit('Output must be empty')
 sources=[R/'app/src/main/java/org/openbw/androidtest'/(n+'.java') for n in NAMES]+[R/'tests/LocaleImport149Test.java',R/'tests/locale_map_reader149.cpp',R/'tests/casc_locale_import149.cpp',R/'native/remastered/casc_import.cpp',R/'native/remastered/casc_import.h',Path(__file__).resolve(),R/'native-engine/data_loading.h']
 before={str(x.relative_to(R)):sha(x) for x in sources};steps=[]
 def run(label,cmd,timeout=1200):
  started=time.monotonic();r=subprocess.run(list(map(str,cmd)),text=True,capture_output=True,timeout=timeout);(out/(str(len(steps))+'.log')).write_text(r.stdout+r.stderr)
  if r.returncode:raise RuntimeError(label+': '+(r.stdout+r.stderr)[-5000:])
  steps.append({'name':label,'seconds':round(time.monotonic()-started,2),'stdout':r.stdout.strip()[-1500:]});print(label,'PASS',flush=True);return r.stdout
 v=R/'third_party/casclib';build=json.loads((v/'BUILD.json').read_text());native=out/'import'
 run('Compile production CASC importer',['g++','-std=c++17','-O2','-I'+str(v/'src')]+['-D'+x for x in build['defines']]+[v/x for x in build['sources']]+[R/'tests/casc_locale_import149.cpp','-lz','-o',native])
 # Active-row tag parsing is independent of available-file evidence.
 preferences=out/'preferences';preferences.mkdir()
 (preferences/'.build.info').write_text('Branch!STRING:0|Active!DEC:1|Tags!STRING:0\nold|0|deDE text? deDE speech?\nnew|1|Windows ruRU text?:Windows koKR speech? enUS speech?\n')
 prefs=run('Active row and independent text/speech tags',[native,'--preferences',preferences]).strip().split('\t');assert prefs[:2]==['ruru','kokr'];assert json.loads(prefs[2])==['ruru'];assert json.loads(prefs[3])==['enus','kokr']
 paths=out/'paths.txt';markers=[]
 tags=['enus','kokr','dede','eses','esmx','frfr','itit','plpl','ptbr','ruru','jajp','zhcn','zhtw']
 for tag in tags:markers+=['locales/'+tag+'/assets/rez/stat_txt.json','locales/'+tag+'/assets/campaign/terran/terran01/staredit/wav/t1b00tad.ogg']
 markers+=['locales/nola/assets/rez/stat_txt.json','locales/nola/assets/sound/terran/marine/tmawht00.wav']
 paths.write_text('\n'.join(markers));evidence=run('All locale categories and NOLA exclusion',[native,'--evidence',paths]);rows=[x.split('\t') for x in evidence.splitlines()];assert len(rows)==13 and all(x[1]=='1' and x[-1]=='1' for x in rows)
 run('Import complete user-owned installation',[native,a.installation.resolve(),out/'generation'])
 metadata=json.loads((out/'generation/locale-info149.json').read_text());assert metadata['preferredText']=='enus' and metadata['preferredAudio']=='enus';assert metadata['textLocales']==metadata['audioLocales']==metadata['campaignLocales']==['enus'],metadata
 assert not (out/'generation/locales/ruru/assets/rez/stat_txt.json').exists()
 assert (out/'generation/locales/enus/assets/campaign/terran/terran01/staredit/wav/t1b00tad.ogg').is_file()
 jdk=a.jdk.resolve();lib=out/'liblocaleimport149.so'
 run('Compile native MPQ consumer',['g++','-std=c++17','-O2','-shared','-fPIC','-I'+str(R/'native-engine'),'-I'+str(jdk/'include'),'-I'+str(jdk/'include/linux'),R/'tests/locale_map_reader149.cpp','-lz','-o',lib])
 stub=out/'src/org/openbw/androidtest/NativeBridge.java';stub.parent.mkdir(parents=True)
 stub.write_text('package org.openbw.androidtest; final class NativeBridge { static {System.loadLibrary("localeimport149");} static native byte[] mapScenario(String path) throws java.io.IOException; }\n')
 classes=out/'classes';classes.mkdir()
 run('Compile actual Java language converter',[jdk/'bin/javac','--release','8','-cp',a.json_jar.resolve(),'-d',classes,*[x for x in sources if x.suffix=='.java'],stub])
 output=run('Original campaigns and all locale presentation projections',[jdk/'bin/java','-Xmx512m','-ea','-Djava.library.path='+str(out),'-cp',str(classes)+':'+str(a.json_jar.resolve()),'org.openbw.androidtest.LocaleImport149Test',out/'generation',out/'java',R/'app/src/main/assets/missions',a.starcraft.resolve(),a.broodwar.resolve()],1800)
 result=json.loads([line[7:] for line in output.splitlines() if line.startswith('RESULT ')][-1]);assert result['originalCampaigns']==result['freshCampaigns']==64 and result['syntheticLocales']==13
 assert before=={str(x.relative_to(R)):sha(x) for x in sources},'Source changed during gate'
 report={'passed':True,'build':149,'sourceSha256':before,'sourceUnchangedDuringRun':True,'realInstalledLanguages':['enus'],'syntheticLanguages':tags,'localeMetadata':metadata,'result':result,'inputSha256':{'.build.info':sha(a.installation/'.build.info'),'StarCraft.mpq':sha(a.starcraft),'BroodWar.mpq':sha(a.broodwar)},'steps':steps,'scope':'Real offline CASC extraction, active metadata, local language availability, modern non-SD campaign/audio retention, original64campaign and fresh64campaign conversion consumers using native MPQ reader, gameplay-byte preservation, Ogg voice embedding, synthetic13locale UTF8 projections, audio-only and edited-map protection. No other real language pack or physical Android execution is claimed.'}
 (R/'validation/locale-import149.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
