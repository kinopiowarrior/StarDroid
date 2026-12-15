#!/usr/bin/env python3
"""Validate installed music through production bundle/cache/native MPQ/mixer code.

--music uses caller-owned converted CASC music. Without it, FFmpeg generates
distinct CC0 tone recordings (the encoder is a test dependency only).
"""
from pathlib import Path
import argparse,hashlib,json,shlex,shutil,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
NAMES='ArchiveImports NativeArchive ZipImportBounds ProjectFiles CampaignCatalog CampaignData CinematicCatalog InterfaceData MissionBundle StoryData MusicData NativeData NativeMapArchive NearbyProtocol Hd2SpritePack RemasteredPack CarbotPack141 InstallationArchive140'.split()
TRACKS=[f'{race}{i}' for race in ['terran','protoss','zerg']for i in range(1,5)]+['trdyroom','prdyroom','zrdyroom','tvict','pvict','zvict','tdefeat','pdefeat','zdefeat','title']
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--jdk',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True)
 p.add_argument('--music',type=Path);p.add_argument('--output',type=Path,required=True)
 p.add_argument('--installed-game',type=Path,help='Also decode the exact music bundles from a fresh full import')
 p.add_argument('--baseline-include',type=Path)
 p.add_argument('--report',type=Path,default=ROOT/'validation/imported-music146.json');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert not any(out.iterdir()),'Use an empty output folder'
 steps=[]
 def run(label,command):
  started=time.monotonic();r=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=1200)
  log=out/(str(len(steps))+'-'+label+'.log');log.write_text(r.stdout+r.stderr)
  if r.returncode:raise RuntimeError(label+': '+(r.stdout+r.stderr)[-9000:])
  rows=[json.loads(line[7:])for line in r.stdout.splitlines()if line.startswith('RESULT ')]
  result=rows[-1]if rows else None
  steps.append(dict(name=label,seconds=round(time.monotonic()-started,3),logSha256=sha(log),result=result))
  print(label,result or 'PASS',flush=True);return result
 music=a.music.resolve()if a.music else out/'generated-music'
 if not a.music:
  music.mkdir()
  for i,name in enumerate(TRACKS):
   # Large encoder comment is valid Ogg metadata and makes zlib single-unit
   # compression certain; distinct tones detect asset/hash-slot mixups.
   rate=[32000,44100,48000][i%3];channels=1+i%2
   command=['ffmpeg','-v','error','-f','lavfi','-i',f'sine=frequency={220+i*19}:sample_rate={rate}:duration=2.5','-ac',channels,'-c:a','libvorbis','-q:a','3','-metadata','comment='+'0'*20000,'-f','ogg',music/(name+'.wav')]
   subprocess.run(list(map(str,command)),check=True,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
 assets={name:sha(music/(name+'.wav'))for name in TRACKS}
 # CASC also contains Radio Free Zerg, which is not part of MusicData.names().
 # Preserve and test exactly the 22 tracks used by normal game music playback.
 playback_music=out/'playback-music';playback_music.mkdir()
 for name in TRACKS:shutil.copyfile(music/(name+'.wav'),playback_music/(name+'.wav'))
 installed={name:sha(a.installed_game/name)for name in ['StarDroid-Music.zip','StarDroid-Music-BroodWar.zip']}if a.installed_game else {}
 app=ROOT/'app/src/main/java/org/openbw/androidtest';java=[app/(name+'.java')for name in NAMES]+[ROOT/'tests/ImportedMusic146Test.java']
 cpp=ROOT/'tests/native_imported_music146.cpp';engine=ROOT/'native-engine'
 patch=ROOT/'patches/native-mpq-single-unit146.patch'
 receipt=ROOT/'validation/source-reproduction145.json'
 deps={Path(__file__).resolve(),*java,cpp,patch,receipt}
 result=subprocess.check_output(['g++','-std=c++17','-I'+str(engine),'-MM','-MT','deps',cpp],text=True)
 for line in result.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):deps.add((ROOT/name).resolve())
 before={str(f.relative_to(ROOT)):sha(f)for f in sorted(deps)}
 baseline=a.baseline_include.resolve()if a.baseline_include else out/'baseline-include'
 if not a.baseline_include:
  baseline.mkdir();(baseline/'data_loading.h').write_bytes((engine/'data_loading.h').read_bytes())
  subprocess.run(['patch','--batch','--reverse','--no-backup-if-mismatch','-p1','-i',str(patch)],cwd=baseline,check=True,stdout=subprocess.DEVNULL)
 baseline_hash=sha(baseline/'data_loading.h')
 retained=json.loads(receipt.read_text())['preparedEngineSources']['data_loading.h']
 assert baseline_hash==retained,'Baseline reader must match delivered1.8.3'
 classes=out/'classes';classes.mkdir()
 run('compile-java',[a.jdk/'bin/javac','--release','8','-cp',a.json_jar,'-d',classes,*java])
 generated=out/'bundles'
 command=[a.jdk/'bin/java','-Xmx256m','-ea','-cp',str(classes)+':'+str(a.json_jar.resolve()),'org.openbw.androidtest.ImportedMusic146Test',music,generated]
 if a.installed_game:command.append(a.installed_game.resolve())
 bundle=run('production-import',command)
 for label,include in [('baseline',baseline),('fixed',engine)]:
  run('compile-'+label,['g++','-std=c++17','-O2','-g0','-pthread','-I'+str(include),'-I'+str(engine),cpp,'-o',out/label])
 old=run('baseline-music-failure',[out/'baseline',playback_music,generated/'compressed/content1.mpq','--baseline'])
 assert old['baselineFailures']>0 and old['compressedTracks']>0
 results=[]
 for form in ['compressed','raw']+(['installed']if a.installed_game else []):
  for slot in ['content1','content2']:
   result=run(form+'-'+slot,[out/'fixed',playback_music,generated/form/(slot+'.mpq')]);assert result['passed']and result['tracks']==22;results.append(result)
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in sorted(deps)},'Sources changed during music checks'
 assert assets=={name:sha(music/(name+'.wav'))for name in TRACKS},'Music fixtures changed'
 if a.installed_game:assert installed=={name:sha(a.installed_game/name)for name in installed},'Full-import bundles changed'
 report=dict(passed=True,build=146,physicalAndroid=False,sourceSha256=before,inputSha256=assets,baselineHeaderSha256=baseline_hash,
  callerOwnedMusic=bool(a.music),installedMusicBundlesSha256=installed,results=results,bundle=bundle,baseline=old,steps=steps,
  scope='Actual production installation MPQ writer, music export/validation, NativeData compact cache, native MPQ lookup/decompression, complete Ogg/WAV decode and channel63 mixing. All22 tracks in both original/expansion bundles and raw/compressed installation entries; optional exact full-import bundles. Native-rate sample comparison and48kHz device-rate output. Pause, mute, loop and EOF retained. No legacy game files mounted.',
  limitations=['Host native playback samples; no physical Android speaker output claim.','Only input music supplied to this run is represented.'])
 a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
