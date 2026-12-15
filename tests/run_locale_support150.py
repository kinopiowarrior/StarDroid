#!/usr/bin/env python3
"""Read-only locale capability audit using an offline, caller-owned CASC inventory.

No game assets are written to the source tree. This does not simulate possession
of another language pack. The retained generation and inventory must come from
that same installation; the exact149 importer executable is source/hash checked.
"""
import argparse,collections,hashlib,json,re,subprocess,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
TAGS=['enus','ruru','dede','eses','esmx','frfr','itit','plpl','ptbr','zhcn','zhtw','kokr','jajp']
MARKERS=['sound/terran/marine/tmawht00.wav','sound/terran/marine/tmayes00.wav','sound/terran/marine/tmapss00.wav',
 'campaign/terran/terran01/staredit/wav/t1b00tad.wav','campaign/terran/terran01/staredit/wav/t1b01udu.wav',
 'campaign/expterran/terran01/staredit/wav/t1b00tad.wav','campaign/expterran/terran01/staredit/wav/t1b01gal.wav']
def sha(path):
 h=hashlib.sha256()
 with Path(path).open('rb') as f:
  for b in iter(lambda:f.read(1048576),b''):h.update(b)
 return h.hexdigest()
def bare(tail):
 for prefix in ('sd/','hd2/'):
  if tail.startswith(prefix):return tail[len(prefix):]
 return tail
def admitted(path):
 match=re.fullmatch(r'locales/([a-z]{4})/assets/(.+)',path)
 if not match:return False
 tag,tail=match.groups()
 if re.fullmatch(r'rez/[^/]+\.(json|txt)',tail):return True # Existing shared layout admission, including NOLA.
 if tag not in TAGS:return False
 tail=bare(tail);category=tail.split('/',1)[0]
 suffixes={'rez':('.txt','.json','.tbl'),'campaign':('.chk','.wav','.ogg'),'sound':('.wav','.ogg'),
 'smk':('.webm','.srt'),'interstitials':('.webm','.wav','.ogg'),'font':('.fnt','.dds','.ttf','.otf','.krf'),'glue':('.webm','.dds')}
 return category in suffixes and tail.endswith(suffixes[category])
def has(paths,path):
 choices=[path]
 if path.endswith('.wav'):choices.append(path[:-4]+'.ogg')
 return any(v in paths or 'sd/'+v in paths for v in choices)
def main():
 p=argparse.ArgumentParser();p.add_argument('--inventory',type=Path,required=True);p.add_argument('--generation',type=Path,required=True)
 p.add_argument('--native-executable',type=Path,required=True);p.add_argument('--work',type=Path,required=True);args=p.parse_args();args.work.mkdir(parents=True,exist_ok=True)
 prior=json.loads((ROOT/'validation/locale-import149.json').read_text())
 bound=['native/remastered/casc_import.cpp','native/remastered/casc_import.h','app/src/main/java/org/openbw/androidtest/RemasteredLocales149.java','app/src/main/java/org/openbw/androidtest/RemasteredPack.java']
 source={name:sha(ROOT/name) for name in bound}
 assert all(prior['sourceSha256'][name]==digest for name,digest in source.items()),'Importer changed: rebuild evidence probe before using this gate'
 assert sha(args.native_executable)==prior['compiledArtifactBindings']['cascExecutableSha256'],'Unbound native marker probe'
 rows=[]
 for line in args.inventory.read_text().splitlines():
  avail,size,path=line.split('\t',2);rows.append((avail=='1',int(size),path))
 positive=[path for available,size,path in rows if available and size>0]
 markers=args.work/'available-paths.txt';markers.write_text('\n'.join(positive)+'\n')
 run=subprocess.run([str(args.native_executable),'--evidence',str(markers)],text=True,capture_output=True,check=True)
 (args.work/'native-evidence.txt').write_text(run.stdout)
 evidence={}
 for line in run.stdout.splitlines():
  tag,labels,text,audio,campaign,speech=line.split('\t');evidence[tag]={'labels':labels=='1','text':int(text),'audio':int(audio),'campaign':int(campaign),'speech':int(speech)}
 assert set(evidence)==set(TAGS) and 'nola' not in evidence
 assert [tag for tag in TAGS if evidence[tag]['labels']]==['enus']
 assert [tag for tag in TAGS if evidence[tag]['speech']]==['enus']
 missing=[path for path in positive if admitted(path) and not (args.generation/path).is_file()]
 assert not missing,missing[:10]
 categories=collections.defaultdict(collections.Counter);available=collections.defaultdict(set)
 for path in positive:
  m=re.fullmatch(r'locales/([^/]+)/assets/(.+)',path)
  if not m:continue
  tag,tail=m.groups();available[tag].add(tail)
  normalized=bare(tail);categories[tag][normalized.split('/')[0]+'/*'+Path(tail).suffix]+=1
 matrix=[]
 for tag in TAGS:
  paths=available[tag]
  matrix.append({'locale':tag,'actualInstalledText':evidence[tag]['labels'],'actualInstalledSpeech':evidence[tag]['speech']>0,
   'positiveHumanSpeechMarkers':[m for m in MARKERS if has(paths,m)],'menuLabels':has(paths,'rez/rc3.json'),
   'unitLabels':has(paths,'rez/stat_txt.json') or has(paths,'rez/stat_txt.tbl'),
   'localizedHumanUnitResponses':sum(has(paths,m) for m in MARKERS if m.startswith('sound/')),
   'hdStoryPages':sum(x.endswith('_hd.txt') for x in paths),
   'rawScenarioFiles':sum(x.endswith('/staredit/scenario.chk') for x in paths),
   'rawMovieFiles':sum(bare(x).startswith('smk/') and x.endswith('.webm') for x in paths),
   'rawSubtitleFiles':sum(bare(x).startswith('smk/') and x.endswith('.srt') for x in paths),
   'rawAvailableCategories':dict(sorted(categories[tag].items())),
   'note':'The default English unit voices/cinematics may be supplied by shared base assets.' if tag=='enus' else 'Available raw files here are shared content, not a downloaded full language pack.'})
 signatures=collections.Counter();subtitles=[]
 for path in positive:
  f=args.generation/path
  if not f.is_file():continue
  if path.endswith(('.wav','.ogg','.webm')):
   with f.open('rb') as stream:magic=stream.read(12)
   codec='Ogg' if magic.startswith(b'OggS') else 'WAVE' if magic.startswith(b'RIFF') and magic[8:12]==b'WAVE' else 'WebM' if magic.startswith(bytes.fromhex('1a45dfa3')) else 'unknown'
   signatures[Path(path).suffix+':'+codec]+=1
  if path.endswith('.srt'):
   data=f.read_bytes();text=data.decode('utf-8-sig');cues=re.findall(r'(?m)^\d+\r?\n(\d\d:\d\d:\d\d,\d{3}) --> (\d\d:\d\d:\d\d,\d{3})',text)
   assert cues and '\ufffd' not in text
   subtitles.append({'path':path,'sha256':sha(f),'encoding':'UTF-8-BOM' if data.startswith(b'\xef\xbb\xbf') else 'UTF-8','cueCount':len(cues),'hasMultilineCue':any(len(block.strip().splitlines())>3 for block in re.split(r'\r?\n\r?\n',text)),'lineEndings':'CRLF' if b'\r\n' in data else 'LF'})
 assert not any(k.endswith(':unknown') for k in signatures),signatures
 movie_streams={}
 for rel in ['classic-webm/smk/starintr.webm','locales/dede/assets/sd/smk/protoss1.webm']:
  f=args.generation/rel
  probe=subprocess.run(['ffprobe','-v','error','-show_entries','stream=index,codec_type,codec_name,sample_rate,channels,width,height','-of','json',str(f)],capture_output=True,text=True,check=True)
  movie_streams[rel]={'sha256':sha(f),'streams':json.loads(probe.stdout)['streams']}
  assert any(s['codec_type']=='audio' for s in movie_streams[rel]['streams'])
 assert not any('/smk/' in path and path.endswith(('.wav','.ogg')) for _,_,path in rows),'External cinematic soundtrack layout needs review'
 source['tests/run_locale_support150.py']=sha(__file__)
 metadata=json.loads((args.generation/'locale-info149.json').read_text())
 report={'passed':True,'build':150,'kind':'Read-only importer and owned-pack coverage audit','sourceSha256':source,
  'inputSha256':{'rawLocaleInventory':sha(args.inventory),'retainedMetadata':sha(args.generation/'locale-info149.json'),'nativeMarkerExecutable':sha(args.native_executable)},
  'knownActualInstalledText':['enus'],'knownActualInstalledSpeech':['enus'],'localesAudited':TAGS,'rawInventoryEntries':len(rows),
  'nativeMarkerEvidence':evidence,'matrix':matrix,'retainedMediaSignatures':dict(signatures),'subtitleFormatFixtures':subtitles,'movieStreamFixtures':movie_streams,
  'admittedAvailableFilesMissing':missing,'metadata':metadata,
  'categoryContracts':{
   'appText':'Built-in app translations are independent of downloaded game language; imported rc3/stat_txt JSON gives positive game-label evidence.',
   'campaignText':'Use a validated locale campaign bundle, matching base-sha256, and text-language149 sidecar. A raw shared CHK is not proof of a translation.',
   'unitAndCampaignVoices':'Human response/opening speech markers show pack presence. .wav/.ogg resource variants and SD/no-SD namespaces are supported. Generic beeps/alien sounds do not prove a language pack.',
   'campaignCoverage':'Mission file allowlists contain obsolete/unreferenced sounds. Their missing-file count is not a completeness test; evaluate requested resources after base/shared fallback.',
   'storyText':'Translated *_hd.txt pages are positive story evidence. Shared plain-text scripts can appear in absent locales.',
   'cinematics':'Audio is embedded in the owned WebM fixtures. Shared unspoken movies do not prove translated movie voices. No external localized smk WAV/Ogg paths appear in this inventory.',
   'subtitles':'Importer retains localized SRT; standard UTF-8 with optional BOM, CRLF, numbered multiline cues. Playback support must be verified separately by its runtime gate.'},
  'intentionallyExcludedResources':['StarEdit help CHM/HTML/JS and localized DLLs','Localized XML duplicate label catalogs (JSON is consumed)','Localized template GOT files (gameplay templates are not presentation overrides)','Locale logo PNGs (not currently used by the port)'],
  'limits':['Actual owned installation contains English only; no other full real language pack was tested.','This audit does not claim all languages have complete campaign voices or dubbed movies.','All13 locale code paths were covered by synthetic fixtures in149; this150 audit does not repeat that full conversion gate.','No physical Android execution or new complete import is claimed.','No proprietary asset bytes are included in the report.']}
 (ROOT/'validation/locale-support150.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
 print(json.dumps({'passed':True,'locales':len(TAGS),'realLanguages':['enus'],'rawEntries':len(rows),'subtitleFiles':len(subtitles),'mediaSignatures':dict(signatures)}))
if __name__=='__main__':main()
