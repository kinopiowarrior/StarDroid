#!/usr/bin/env python3
"""Seal test104 source and maps from final current-build receipts only.
The exact delivered103 source/APK/maps are the baseline. New fixture entries
come from the final release plan and must have passing native evidence.
"""
from pathlib import Path, PurePosixPath
import argparse, datetime, hashlib, json, re, stat, zipfile
ROOT=Path(__file__).resolve().parents[1]
LABEL='StarDroid-1.1.1-UMS-test104'
BASELINE_DIST=ROOT.parent/'StarDroid-1.1.1-UMS-test102/dist'
BASELINE_SOURCE_SHA256='58a9792fea7583844bfb0779ac09c404a1bdeb91e8f66b09a79a6d9ddbe7e9f5'
BASELINE_MAPS_SHA256='33dfacfdd93e71dcf16c2e05c0fc12554395f92eaaf63c765dc28c601e8245c8'
BASELINE_APK_SHA256='f052fa24188772df4728c98601050cc1ed2930423d61d7d69480d68aea2e3eb2'
EXCLUDED_PARTS={'.git','.tools','.gradle','.cache','.pytest_cache','__pycache__','node_modules','native-engine','build-native','dist','upload','game-data','game-data1161'}
FORBIDDEN_SUFFIXES={'.p12','.pfx','.jks','.keystore','.pem','.key','.exe','.apk','.mpq'}
FORBIDDEN_NAMES={'signing-details.txt','local.properties','keystore.properties','.env'}

def sha(data):return hashlib.sha256(data).hexdigest()
def file_sha(p):return sha(Path(p).read_bytes())
def fail(message):raise ValueError(message)
def require(ok,message):
 if not ok:fail(message)
def json_bytes(obj):return (json.dumps(obj,indent=2,ensure_ascii=False)+'\n').encode()
def safe_name(name):
 p=PurePosixPath(name)
 require(name and not p.is_absolute() and '..' not in p.parts and '\\' not in name and '\0' not in name,'Unsafe archive name: '+repr(name))
 return p
def disk(name):
 p=Path(name);return p if p.is_absolute() else ROOT/p
def check_hash(name,digest):
 p=disk(name);require(p.is_file() and not p.is_symlink(),'Missing or linked receipt input: '+str(p))
 require(re.fullmatch('[0-9a-f]{64}',str(digest)) and file_sha(p)==digest,'Receipt hash mismatch: '+str(p))
 return p

def archive_files(path):
 files={}
 with zipfile.ZipFile(path) as z:
  for info in z.infolist():
   if info.is_dir():continue
   safe_name(info.filename);require(not stat.S_ISLNK(info.external_attr>>16),'Linked ZIP entry: '+info.filename)
   require(info.filename not in files,'Duplicate ZIP entry: '+info.filename)
   files[info.filename]=z.read(info)
 return files

def source_files(original_files):
 allowed_top={PurePosixPath(n).parts[0] for n in original_files}
 # Newly added files are allowed within established source directories and as
 # root documentation/metadata. Unexpected directories are rejected.
 result={}
 for p in sorted(ROOT.rglob('*')):
  rel=p.relative_to(ROOT);name=rel.as_posix()
  if any(x in EXCLUDED_PARTS for x in rel.parts) or p.is_dir():continue
  require(not p.is_symlink(),'Symlink in deliverable source: '+name)
  if p.suffix.lower() in {'.pyc','.pyo','.o','.a','.tmp','.bak','.orig','.rej'}:continue
  if p.suffix.lower()=='.log' and rel.parts[0]!='validation':continue
  require(p.suffix.lower() not in FORBIDDEN_SUFFIXES and p.name.lower() not in FORBIDDEN_NAMES and not any(term in name.lower() for term in ('private-signing','signing-key','signing-details')),'Forbidden source payload: '+name)
  require(rel.parts[0] in allowed_top or (len(rel.parts)==1 and p.suffix in {'.md','.txt','.json'}),'Unexpected source path: '+name)
  # The established source tree has one licensed bundled map. No corpus or
  # generated regression map may silently be added to the source package.
  if p.suffix.lower() in {'.scm','.scx'}:
   require(name in original_files and sha(p.read_bytes())==sha(original_files[name]),'Unexpected/modified map in source: '+name)
  content=p.read_bytes()
  if p.suffix.lower() in {'.zip','.jar','.gz','.tgz','.7z'}:
   require(name in original_files and sha(content)==sha(original_files[name]),'Unexpected/modified bundled archive requires separate review: '+name)
  if p.suffix.lower() in {'.txt','.md','.json','.properties','.yml','.yaml','.sh','.py','.gradle'}:
   require(not re.search(br'-----BEGIN (?:RSA |EC |OPENSSH |DSA |ENCRYPTED )?PRIVATE KEY-----',content),'Private key content in source: '+name)
  result[name]=content
 return result

def validate_report(path,expected=None,allow_corpus=False):
 path=disk(path);raw=path.read_bytes()
 if expected:require(sha(raw)==expected,'Final report hash mismatch: '+str(path))
 d=json.loads(raw);require(isinstance(d,dict),'Expected report object: '+str(path))
 is_corpus=allow_corpus and 'corpus' in path.name and d.get('complete') is True and not d.get('diagnosticOnly')
 require(d.get('testedBuild',d.get('build',d.get('featureBuild')))==104,'Report is not test104: '+str(path))
 if 'testedBuild' not in d and 'build' not in d:
  require(any(step.get('passed') is True and step.get('summary',{}).get('engineVersion')==104 for step in d.get('steps',[])),'Feature-only report lacks actual engine104 run: '+str(path))
 require(d.get('passed') is True or is_corpus,'Report did not pass: '+str(path))
 for k,v in d.items():
  if 'unchanged' in k.lower() and isinstance(v,bool):require(v,'Unstable report '+path.name+': '+k)
 groups=[d.get('sourceSha256'),d.get('sources')]
 source_hashes={}
 for g in groups:
  if isinstance(g,dict):source_hashes.update({k:v for k,v in g.items() if isinstance(v,str) and re.fullmatch('[0-9a-f]{64}',v)})
 require(source_hashes,'Missing source receipt: '+str(path))
 for name,digest in source_hashes.items():check_hash(name,digest)
 for group in ('inputSha256','fixtureSha256','generatedInputSha256'):
  g=d.get(group)
  if isinstance(g,dict):
   for name,digest in g.items():check_hash(name,digest)
 binary=d.get('binarySha256')
 if isinstance(binary,str):
  commands=[]
  def collect_commands(value):
   if isinstance(value,dict):
    if isinstance(value.get('command'),list):commands.append(value['command'])
    if isinstance(value.get('commands'),list):commands.extend(value['commands'])
    for key,item in value.items():
     if key not in {'command','commands','sources','sourceSha256','inputSha256'}:collect_commands(item)
   elif isinstance(value,list):
    for item in value:collect_commands(item)
  collect_commands(d)
  candidates=[disk(cmd[0]) for cmd in commands if isinstance(cmd,list) and cmd and isinstance(cmd[0],str)]
  for key in ('binary','exe','executable'):
   if isinstance(d.get(key),str):candidates.append(disk(d[key]))
  require(any(p.is_file() and file_sha(p)==binary for p in candidates),'No matching native binary in receipt: '+path.name)
 if is_corpus:
  require(any('source' in k.lower() and 'unchanged' in k.lower() and v is True for k,v in d.items()),'Corpus lacks stable-source assertion')
  require(any('input' in k.lower() and 'unchanged' in k.lower() and v is True for k,v in d.items()),'Corpus lacks unchanged-input assertion')
 return raw,d

def verify_fixture(path,report):
 digest=file_sha(path);witness=[]
 for group in ('fixtureSha256','inputSha256','generatedInputSha256'):
  g=report.get(group)
  if isinstance(g,dict):witness += [v for n,v in g.items() if disk(n).resolve()==path.resolve()]
 require(witness and all(x==digest for x in witness),'Fixture lacks matching final native receipt: '+str(path))
 return digest

def write_zip(path,files):
 temporary=path.with_suffix(path.suffix+'.tmp')
 with zipfile.ZipFile(temporary,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for name,content in sorted(files.items()):
   safe_name(name);info=zipfile.ZipInfo(name,(2026,10,31,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=0o100644<<16
   z.writestr(info,content)
 # Verify the actual compressed deliverable before promoting it.
 actual=archive_files(temporary)
 require(set(actual)==set(files) and all(actual[n]==b for n,b in files.items()),'ZIP byte verification failed: '+str(path))
 temporary.replace(path)

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--source-baseline',type=Path,default=BASELINE_DIST/'StarDroid-1.1.1-UMS-test103-source.zip')
 p.add_argument('--maps-baseline',type=Path,default=BASELINE_DIST/'StarDroid-EUD-test-maps103.zip')
 p.add_argument('--release-report',type=Path,default=ROOT/'validation/ums-release104.json')
 p.add_argument('--native-receipt',type=Path,default=ROOT/'validation/android-build104.json')
 p.add_argument('--reconstruction-report',type=Path,default=ROOT/'validation/source-reproduction104.json')
 p.add_argument('--apk',type=Path,default=ROOT/'dist'/f'{LABEL}.apk')
 p.add_argument('--output',type=Path,default=ROOT/'dist')
 p.add_argument('--check-only',action='store_true');a=p.parse_args()
 for field in ('source_baseline','maps_baseline','release_report','native_receipt','reconstruction_report','apk','output'):setattr(a,field,getattr(a,field).resolve())
 require(file_sha(a.source_baseline)==BASELINE_SOURCE_SHA256,'Baseline source differs from delivered103')
 require(file_sha(a.maps_baseline)==BASELINE_MAPS_SHA256,'Baseline maps differ from delivered103')
 release_raw=a.release_report.read_bytes();release=json.loads(release_raw)
 require(release.get('build')==104 and release.get('complete') is True and release.get('integrationPassed') is True,'Incomplete release104 receipt')
 require(release.get('baselineApkSha256')==BASELINE_APK_SHA256,'Release baseline APK differs from delivered103')
 require(a.apk.is_file(),'Final signed APK is missing')
 apk_receipt=release.get('artifacts',{}).get('apk',{}).get('sha256')
 require(apk_receipt==file_sha(a.apk),'Release APK hash mismatch')
 android_raw=a.native_receipt.read_bytes();android=json.loads(android_raw)
 require(android.get('build')==104 and android.get('passed') is True and android.get('sourceUnchangedDuringBuild') is True,'Android build receipt did not pass/stabilize')
 require(android.get('matchingTest103Signer') is True and android.get('baselineApkSha256')==BASELINE_APK_SHA256,'Android signer/baseline mismatch')
 require(android.get('apkSha256')==file_sha(a.apk),'Android build APK hash mismatch')
 require(isinstance(android.get('sourceSha256'),dict) and android['sourceSha256'],'Missing Android source hashes')
 for n,h in android['sourceSha256'].items():check_hash(n,h)
 libraries={}
 with zipfile.ZipFile(a.apk) as apk:
  for name,digest in android.get('nativeLibrarySha256',{}).items():
   safe_name(name);require(name.startswith('lib/') and len(PurePosixPath(name).parts)==3,'Invalid native library receipt path')
   local='native-libs/'+name[4:];check_hash(local,digest);require(sha(apk.read(name))==digest,'APK native library differs: '+name);libraries[local]=digest
 require(set(libraries)=={f'native-libs/{abi}/{lib}' for abi in ('arm64-v8a','x86_64') for lib in ('libopenbw.so','libsmacker.so')},'Expected both rebuilt ABIs and smacker libraries')
 reproduction_raw=a.reconstruction_report.read_bytes();reproduction=json.loads(reproduction_raw)
 require(reproduction.get('passed') is True,'Native source reproduction failed')
 require(reproduction.get('prepareScriptSha256')==file_sha(ROOT/'scripts/prepare_native.py'),'Preparation script changed')
 require(reproduction.get('preparedEngineSources') and reproduction.get('patches'),'Reconstruction receipt is incomplete')
 prepared_hashes={}
 for name,digest in reproduction['preparedEngineSources'].items():
  safe_name(name);require(not name.startswith('native-engine/'),'Prepared receipt keys must be relative to native-engine')
  relative='native-engine/'+name;check_hash(relative,digest);prepared_hashes[relative]=digest
 for name,digest in reproduction['patches'].items():check_hash(name,digest)
 plan_receipt=release.get('releasePlan',{});require(plan_receipt.get('path') and plan_receipt.get('sha256'),'Missing release-plan receipt')
 check_hash(plan_receipt['path'],plan_receipt['sha256'])
 report_rows=release.get('reports');require(isinstance(report_rows,dict) and report_rows,'Missing final release report list')
 reports={};corpus={}
 special={a.native_receipt.resolve(),a.reconstruction_report.resolve(),a.release_report.resolve()}
 for name,row in report_rows.items():
  require(isinstance(row,dict) and row.get('sha256'),'Invalid release report row: '+name)
  path=disk(name)
  if path.resolve() in special:
   check_hash(path,row['sha256']);continue
  if row.get('passed') is not True and 'corpus' not in path.name:continue
  raw,d=validate_report(path,row['sha256'],allow_corpus=True)
  reports[path.relative_to(ROOT).as_posix()]=(raw,d)
  if 'corpus' in path.name:corpus[path.name]=(raw,d)
 require(corpus,'No completed final corpus report')
 new_maps=release.get('newRegressionMaps')
 require(isinstance(new_maps,list),'Release must explicitly list new regression maps (possibly empty)')
 required={'path','packPath','report','generator'}
 for entry in new_maps:
  require(isinstance(entry,dict) and required<=entry.keys(),'Invalid new regression entry')
  for key in required:safe_name(entry[key])
  require(entry['report'] in reports,'Required fresh regression receipt not indexed/passed: '+entry['report'])
  require(entry['packPath'].startswith('Regression tests/') and entry['packPath'].lower().endswith('.scx'),'Invalid regression destination')

 original_archive=archive_files(a.source_baseline)
 prefixes={PurePosixPath(n).parts[0] for n in original_archive};require(prefixes=={'StarDroid-1.1.1-UMS-test103'},'Baseline source label differs')
 prefix=next(iter(prefixes))+'/';original={n[len(prefix):]:b for n,b in original_archive.items()}
 require('SOURCE-SNAPSHOT.json' in original and 'NATIVE-BUILD.json' in original,'Baseline source metadata missing')
 base_snapshot=json.loads(original['SOURCE-SNAPSHOT.json'])
 for name,digest in base_snapshot['files'].items():require(name in original and sha(original[name])==digest,'Delivered103 snapshot mismatch: '+name)
 current=source_files(original)
 baseline_maps=archive_files(a.maps_baseline)
 old_map_names={n for n in baseline_maps if PurePosixPath(n).suffix.lower() in {'.scx','.scm'}}
 require(len(old_map_names)==61 and sum(n.startswith('Maps/') for n in old_map_names)==28 and sum(n.startswith('Regression tests/') for n in old_map_names)==33,'Baseline map counts differ')
 old_sources_doc=json.loads(baseline_maps['SOURCES.json']);old_regressions=json.loads(baseline_maps['REGRESSION-TESTS.json'])
 require(old_sources_doc.get('build')==103,'Baseline map manifest is not103')
 old_sources=old_sources_doc['originalSourceCredits']
 require(len(old_sources)==28 and len(old_regressions)==33,'Baseline source/regression manifest counts differ')
 for row in old_sources+old_regressions:
  name=row['packPath'];require(name in old_map_names and sha(baseline_maps[name])==row['sha256'],'Baseline map provenance mismatch: '+name)
 original_hashes={sha(baseline_maps[n]) for n in old_map_names if n.startswith('Maps/')}
 original_by_filename={row['filename']:row['sha256'] for row in old_sources}
 for name,(_,report) in corpus.items():
  rows=report.get('maps',[]);require(rows,'Corpus has no map rows: '+name)
  for row in rows:
   digest=row.get('sha256',row.get('mapSha256'));require(digest in original_hashes,'Corpus includes an unrecognized/changed original: '+name)
   if row.get('filename') in original_by_filename:require(digest==original_by_filename[row['filename']],'Corpus original name/hash differs')
 require(not any(sha(b) in original_hashes for b in current.values()),'Original community map entered source deliverable')
 maps={n:b for n,b in baseline_maps.items() if n in old_map_names}
 maps.update({'Historical test103/'+n:b for n,b in baseline_maps.items() if n not in old_map_names})
 regression_rows=[dict(row,validationStatus='Historical evidence; not automatically revalidated by test104') for row in old_regressions]
 for entry in new_maps:
  local,packed,report_name,generator=(entry[k] for k in ('path','packPath','report','generator'))
  path=ROOT/local;raw,report=reports[report_name];digest=verify_fixture(path,report)
  require(packed not in maps,'Duplicate new regression path');maps[packed]=path.read_bytes()
  require(report.get('sourceSha256',report.get('sources',{})).get(generator)==file_sha(ROOT/generator),'Fixture generator missing from final source receipt: '+generator)
  regression_rows.append(dict(filename=path.name,packPath=packed,sha256=digest,size=path.stat().st_size,license='CC0-1.0',original=True,bundledInGame=False,lastValidatedBuild=104,nativeReport=report_name,nativeReportSha256=sha(raw),generator=generator,generatorSha256=file_sha(ROOT/generator),validationStatus='Passed bounded native regression; not a community-map playthrough'))
 for name,(raw,d) in reports.items():maps['Evidence test104/'+Path(name).name]=raw
 maps['SOURCES.json']=json_bytes(dict(build=104,originalCount=28,sourceManifest='Historical test103/SOURCES.json',originalSourceCredits=old_sources,note='Original archives and provenance are retained unchanged. Earlier statuses inside originalSourceCredits are historical. Use Evidence test104 for current bounded results.'))
 maps['REGRESSION-TESTS.json']=json_bytes(regression_rows)
 total_maps=61+len(new_maps)
 maps['README.txt']=(f'StarDroid 1.1.1 UMS test104 — separate test maps\n\n28 unchanged community maps and {33+len(new_maps)} authored regression maps ({total_maps} SCX total).\nAll 61 maps from the delivered test103 pack are byte-identical. {len(new_maps)} new CC0 regression maps have current native test receipts.\n\nEvidence test104 contains passed subsystem reports and complete, source-stable bounded corpus reports. A complete corpus run can include FAILED map profiles; it is not a claim that all maps work or winning playthroughs were completed. Read each report for exact timing, duration, failures and limits.\n\nHistorical test103 preserves every earlier report, credit, source manifest and README byte. Earlier results are NOT automatically promoted to test104. The root REGRESSION-TESTS.json labels historical evidence explicitly.\n\nMaps are not bundled into the APK. Import individual maps or this ZIP through StarDroid. Use test104 on all multiplayer devices. No physical-device or two-phone radio result is implied by native desktop tests.\n').encode()
 scx=[n for n in maps if n.lower().endswith('.scx')];require(len(scx)==total_maps,'Final map count differs')
 for n in old_map_names:require(maps[n]==baseline_maps[n],'Retained map bytes changed')
 maps['SHA256SUMS.txt']=''.join(f'{sha(b)}  {n}\n' for n,b in sorted(maps.items())).encode()

 native=json.loads(original['NATIVE-BUILD.json'])
 native.update(projectName='StarDroid',version='1.1.1',versionCode=104,status='Partial EUD compatibility; exact current bounded results are listed separately from historical evidence.',nativeEngineRebuilt=True,nativeEngineVersion='1.1.1-UMS-test104',nativeSimulationVersion=104,multiplayerProtocolBuild=74,saveSchema=release['saveSchema'],buildDate='2026-10-31',nativeLibraries=libraries,validation='docs/UMS_TEST_BUILD104.md',preparedEngineSources=prepared_hashes,nativeReconstructionReceipt=a.reconstruction_report.relative_to(ROOT).as_posix(),nativeReconstructionReceiptSha256=sha(reproduction_raw),androidBuildReceipt=a.native_receipt.relative_to(ROOT).as_posix(),androidBuildReceiptSha256=sha(android_raw),releaseReceipt=a.release_report.relative_to(ROOT).as_posix(),releaseReceiptSha256=sha(release_raw),validationHashes={n:sha(raw) for n,(raw,_) in reports.items()},historicalValidation='All test103 and earlier reports remain historical unless an explicit current104 report revalidates that behavior.',limits=release.get('limits',[]))
 native['sources']={n:sha(b) for n,b in current.items() if n not in {'SOURCE-SNAPSHOT.json','NATIVE-BUILD.json'} and not n.startswith(('validation/','native-libs/'))}
 current['NATIVE-BUILD.json']=json_bytes(native)
 files={n:sha(b) for n,b in current.items() if n!='SOURCE-SNAPSHOT.json'}
 changes=sorted(n for n,h in files.items() if n not in original or sha(original[n])!=h)
 removals=sorted(set(original)-set(current))
 snapshot=dict(format=2,label=LABEL,baseLabel=base_snapshot.get('label',prefix[:-1]),baseSnapshotSha256=sha(original['SOURCE-SNAPSHOT.json']),baseArchiveSha256=file_sha(a.source_baseline),baseCommit=base_snapshot.get('baseCommit'),workingTreeChanges=changes,workingTreeRemovals=removals,files=files,excluded=['private signing material','caller-owned original game archives and executable','external original and regression corpus map bytes','toolchains and caches','temporary build outputs','native-engine (reconstructed by scripts/prepare_native.py)'])
 current['SOURCE-SNAPSHOT.json']=json_bytes(snapshot)
 summary=dict(build=104,validated=True,sourceFiles=len(current),changedFiles=len(changes),removedFiles=len(removals),originalMaps=28,retainedRegressionMaps=33,newRegressionMaps=len(new_maps),totalScx=total_maps,apkSha256=file_sha(a.apk),historicalEvidenceNotRevalidated=True)
 if a.check_only:print(json.dumps(dict(summary,checkOnly=True)));return
 require(file_sha(a.apk)==apk_receipt and a.release_report.read_bytes()==release_raw and a.native_receipt.read_bytes()==android_raw and a.reconstruction_report.read_bytes()==reproduction_raw,'Build/release inputs changed during packaging')
 late=source_files(original);require(set(late)==set(current),'Source file set changed while packaging')
 for name,content in current.items():
  if name not in {'NATIVE-BUILD.json','SOURCE-SNAPSHOT.json'}:require(late[name]==content,'Source changed while packaging: '+name)
 (ROOT/'NATIVE-BUILD.json').write_bytes(current['NATIVE-BUILD.json']);(ROOT/'SOURCE-SNAPSHOT.json').write_bytes(current['SOURCE-SNAPSHOT.json'])
 a.output.mkdir(parents=True,exist_ok=True)
 source_path=a.output/(LABEL+'-source.zip');map_path=a.output/'StarDroid-EUD-test-maps104.zip'
 write_zip(source_path,{LABEL+'/'+n:b for n,b in current.items()});write_zip(map_path,maps)
 receipt=dict(summary,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),artifacts={str(p.resolve()):dict(sha256=file_sha(p),size=p.stat().st_size) for p in (source_path,map_path)},releaseReportSha256=sha(release_raw),androidReceiptSha256=sha(android_raw),reconstructionReceiptSha256=sha(reproduction_raw),sourceSnapshotSha256=sha(current['SOURCE-SNAPSHOT.json']),sourceBaselineSha256=file_sha(a.source_baseline),mapsBaselineSha256=file_sha(a.maps_baseline))
 (a.output/'package104-receipt.json').write_bytes(json_bytes(receipt));print(json.dumps(receipt,indent=2))
if __name__=='__main__':main()
