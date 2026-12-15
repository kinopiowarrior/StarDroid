#!/usr/bin/env python3
"""Seal test109 source and maps from final current-build receipts only.
The exact delivered108 source/APK/maps are the baseline. New fixture entries
come from the final release plan and must have passing native evidence.
"""
from pathlib import Path, PurePosixPath
import argparse, datetime, hashlib, json, re, stat, zipfile
ROOT=Path(__file__).resolve().parents[1]
LABEL='StarDroid-1.1.1-UMS-test109'
BASELINE_DIST=ROOT.parent/'StarDroid-1.1.1-UMS-test108/dist'
BASELINE_SOURCE_SHA256='67e63108f888de50b191c19b63185f905fc66970eaa490ab32e1585119c55e04'
BASELINE_MAPS_SHA256='6f1ed0d375a4cb43ea26bfddee442aeea6554692effae9c7c30fff50e53c925d'
BASELINE_APK_SHA256='36eb54d0b953fdd3ff2026e8712fad8ad805e8a04d4bd66ba378c5fcc120956f'
BASELINE_MAP_COUNT=109
BASELINE_ORIGINAL_COUNT=28
BASELINE_REGRESSION_COUNT=81
NEW_ORIGINAL_COUNT=7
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
 require(d.get('testedBuild',d.get('build',d.get('featureBuild')))==109,'Report is not test109: '+str(path))
 if 'testedBuild' not in d and 'build' not in d:
  require(any(step.get('passed') is True and step.get('summary',{}).get('engineVersion')==109 for step in d.get('steps',[])),'Feature-only report lacks actual engine109 run: '+str(path))
 require(d.get('passed') is True or is_corpus,'Report did not pass: '+str(path))
 if path.name=='eud-undertower109.json':
  require(d.get('boundedCompatibilityPassed') is True and d.get('complete') is True and d.get('diagnosticOnly') is False,'UnderTower requires completed positive authored-control acceptance, not assessment-only success')
  runs=d.get('runs',[])
  require(len(runs)==6 and {(r.get('timingProfile'),r.get('inputScript')) for r in runs}=={(t,s) for t in (1,2) for s in ('qn','q','idle')},'UnderTower must include both timing profiles and omitted-input controls')
 for k,v in d.items():
  if 'unchanged' in k.lower() and isinstance(v,bool):require(v,'Unstable report '+path.name+': '+k)
 groups=[d.get('sourceSha256'),d.get('sources')]
 source_hashes={}
 for g in groups:
  if isinstance(g,dict):source_hashes.update({k:v for k,v in g.items() if isinstance(v,str) and re.fullmatch('[0-9a-f]{64}',v)})
 require(source_hashes,'Missing source receipt: '+str(path))
 for name,digest in source_hashes.items():check_hash(name,digest)
 for group,legacy in d.items():
  if re.fullmatch(r'legacy\d+SourceSha256',group) and isinstance(legacy,dict):
   for name,digest in legacy.items():check_hash(name,digest)
 diagnostic=d.get('diagnosticSourceSha256')
 if isinstance(diagnostic,dict):
  require(d.get('diagnosticOnly') is True,'Instrumented source receipt must remain diagnostic-only')
  roots=set()
  for step in d.get('steps',[]):
   command=step.get('command',[])
   if step.get('name')=='instrument' and '--engine' in command:
    engine=Path(command[command.index('--engine')+1])
    base=None
    if engine.is_absolute() and engine.name=='eud_runtime95.h' and engine.parent.name=='web' and engine.parent.parent.name=='native-engine':base=engine.parent.parent.parent
    elif engine.is_absolute() and engine.name=='bwgame.h' and engine.parent.name=='native-engine':base=engine.parent.parent
    if base is not None:
     script=Path(command[1])
     require(script.is_absolute() and script.parent==base/'tests' and script.name.startswith('instrument_'),'Diagnostic hook script is not inside its recorded snapshot')
     require(script.relative_to(base).as_posix() in diagnostic,'Diagnostic hook script is missing from its source receipt')
     roots.add(base)
  require(len(roots)==1,'Diagnostic snapshot root cannot be established from recorded instrumentation')
  base=next(iter(roots))
  for name,digest in diagnostic.items():safe_name(name);check_hash(base/name,digest)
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
 elif isinstance(binary,dict):
  require(binary,'Empty native binary receipt: '+path.name)
  for name,digest in binary.items():check_hash(name,digest)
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

def validate_new_originals(plan,reports):
 rows=plan.get('newOriginalMaps');manifest=plan.get('originalMapManifest')
 require(isinstance(rows,list) and len(rows)==NEW_ORIGINAL_COUNT,'Expected seven explicitly listed user-provided original maps')
 require(isinstance(manifest,str),'Missing original-map provenance manifest')
 safe_name(manifest);require(manifest.startswith('tests/') and manifest.endswith('.json'),'Original provenance manifest must be a source test JSON file')
 actual=json.loads(disk(manifest).read_text())
 require(actual==rows,'Release original-map metadata differs from provenance manifest')
 baseline_path=BASELINE_DIST/'StarDroid-EUD-test-maps108.zip'
 require(file_sha(baseline_path)==BASELINE_MAPS_SHA256,'Baseline maps changed during new-original admission')
 baseline=archive_files(baseline_path)
 payloads={sha(raw) for name,raw in baseline.items() if name.startswith('Maps/') and PurePosixPath(name).suffix.lower() in {'.scx','.scm'}}
 result=[];packed=set();identities=set()
 for row in rows:
  required={'localPath','filename','packPath','sha256','size','source','libraryFileId','report','suppliedByUser','bundledInGame','authorship','validationStatus'}
  require(isinstance(row,dict) and required<=row.keys(),'Incomplete original-map provenance row')
  for key in ('filename','packPath','report'):safe_name(row[key])
  require(PurePosixPath(row['filename']).name==row['filename'] and row['packPath']=='Maps/'+row['filename'],'Original map name or pack path differs')
  require(row['packPath'].lower().endswith(('.scx','.scm')) and row['packPath'] not in packed,'Duplicate/invalid original map destination')
  packed.add(row['packPath'])
  require(row['source']=='User-provided attachment' and row['suppliedByUser'] is True and row['bundledInGame'] is False,'Original map source/bundling policy differs')
  require(isinstance(row['authorship'],str) and row['authorship'].strip() and row.get('license')!='CC0-1.0','Original authorship must remain distinct from authored regression licensing')
  require(re.fullmatch(r'libfile_[0-9a-f]+',row['libraryFileId']) and row['libraryFileId'] not in identities,'Missing/duplicate attachment identity')
  identities.add(row['libraryFileId'])
  require(isinstance(row['validationStatus'],str) and row['validationStatus'].strip() and not row['validationStatus'].startswith('Pending'),'Original-map assessment is still pending')
  path=check_hash(row['localPath'],row['sha256']);raw=path.read_bytes()
  require(len(raw)==row['size'] and sha(raw)==row['sha256'],'Original-map size/content differs')
  require(row['sha256'] not in payloads,'Original map duplicates a supplied or retained original payload')
  payloads.add(row['sha256'])
  require(row['report'] in reports,'Original-map assessment is not a required current receipt')
  report=reports[row['report']]
  if isinstance(report,tuple):report=report[1]
  require(report.get('assessmentOnly') is True and report.get('assessmentPassed') is True and report.get('complete') is True and report.get('buildOnly') is False,'Original-map receipt is not a completed runtime assessment')
  require(report.get('mapCount')==NEW_ORIGINAL_COUNT and report.get('strictContexts')==NEW_ORIGINAL_COUNT*4,'Original-map assessment lacks all seven maps/four strict contexts')
  witnessed=[item for item in report.get('maps',[]) if item.get('filename')==row['filename'] and item.get('originalMapSha256')==row['sha256']]
  require(len(witnessed)==1,'Original map lacks a unique runtime assessment row')
  runs=witnessed[0].get('runs',[])
  require(len(runs)==4 and {(run.get('solo'),run.get('timingProfile')) for run in runs}=={(False,1),(False,2),(True,1),(True,2)},'Original map lacks the required strict setup/timing contexts')
  require(all(run.get('strict') is True and run.get('assessmentValid') is True and run.get('summary',{}).get('engineVersion')==109 and run.get('originalMapSha256')==row['sha256'] for run in runs),'Original map runtime evidence is invalid or from a different build/input')
  verify_fixture(path,report)
  require(report.get('sourceSha256',report.get('sources',{})).get(manifest)==file_sha(disk(manifest)),'Original provenance manifest lacks a matching assessment source pin')
  result.append((row,raw))
 return result

def validate_reproduction(path):
 raw=disk(path).read_bytes();d=json.loads(raw)
 require(d.get('build')==109 and d.get('passed') is True and d.get('sourcesUnchangedDuringReproduction') is True,'Native source reproduction failed or changed')
 upstream=json.loads((ROOT/'UPSTREAM.json').read_text());archive=upstream['source_archive']['file'];safe_name(archive)
 required_inputs={'UPSTREAM.json','CAMPAIGN-BUILD.json','scripts/prepare_native.py','scripts/prepare_presentation.py','scripts/prepare_feedback.py','scripts/verify_reproduction109.py',archive}
 patches={p.relative_to(ROOT).as_posix() for p in (ROOT/'patches').glob('*.patch')}
 inputs=d.get('preparationInputSha256');require(isinstance(inputs,dict) and set(inputs)==required_inputs|patches,'Reconstruction preparation input inventory differs')
 for name,digest in inputs.items():safe_name(name);check_hash(name,digest)
 require(d.get('prepareScriptSha256')==inputs['scripts/prepare_native.py'],'Preparation script receipt differs')
 require(d.get('patches')=={name:inputs[name] for name in patches},'Reconstruction patch inventory differs')
 engine=d.get('preparedEngineSources');actual_engine={p.relative_to(ROOT/'native-engine').as_posix() for p in (ROOT/'native-engine').rglob('*') if p.is_file()}
 require(isinstance(engine,dict) and engine and set(engine)==actual_engine,'Prepared engine inventory differs')
 prepared={}
 for name,digest in engine.items():
  safe_name(name);relative='native-engine/'+name;check_hash(relative,digest);prepared[relative]=digest
 generated=d.get('generatedSources');actual_generated={p.relative_to(ROOT).as_posix() for p in (ROOT/'native/generated').glob('*.cpp')}
 require(isinstance(generated,dict) and generated and set(generated)==actual_generated,'Generated wrapper inventory differs')
 for name,digest in generated.items():safe_name(name);check_hash(name,digest)
 return raw,d,prepared

def validate_scope(plan):
 scope=plan.get('validationScope')
 require(isinstance(scope,dict) and scope.get('kind')=='targeted','Explicit targeted test109 validation scope is required')
 require(scope.get('fullCorpusRevalidated') is False and scope.get('historicalCorpusBuild')==105,'Historical105 corpus evidence must remain explicitly historical')
 require(isinstance(scope.get('description'),str) and scope['description'].strip(),'Targeted validation scope description is missing')
 require(plan.get('corpora')==[],'Targeted test109 release cannot imply a fresh full corpus matrix')
 return scope

def write_zip(path,files):
 temporary=path.with_suffix(path.suffix+'.tmp')
 with zipfile.ZipFile(temporary,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for name,content in sorted(files.items()):
   safe_name(name);info=zipfile.ZipInfo(name,(2026,11,1,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=0o100644<<16
   z.writestr(info,content)
 # Verify the actual compressed deliverable before promoting it.
 actual=archive_files(temporary)
 require(set(actual)==set(files) and all(actual[n]==b for n,b in files.items()),'ZIP byte verification failed: '+str(path))
 temporary.replace(path)

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--source-baseline',type=Path,default=BASELINE_DIST/'StarDroid-1.1.1-UMS-test108-source.zip')
 p.add_argument('--maps-baseline',type=Path,default=BASELINE_DIST/'StarDroid-EUD-test-maps108.zip')
 p.add_argument('--release-report',type=Path,default=ROOT/'validation/ums-release109.json')
 p.add_argument('--native-receipt',type=Path,default=ROOT/'validation/android-build109.json')
 p.add_argument('--reconstruction-report',type=Path,default=ROOT/'validation/source-reproduction109.json')
 p.add_argument('--apk',type=Path,default=ROOT/'dist'/f'{LABEL}.apk')
 p.add_argument('--output',type=Path,default=ROOT/'dist')
 p.add_argument('--check-only',action='store_true');a=p.parse_args()
 for field in ('source_baseline','maps_baseline','release_report','native_receipt','reconstruction_report','apk','output'):setattr(a,field,getattr(a,field).resolve())
 require(file_sha(a.source_baseline)==BASELINE_SOURCE_SHA256,'Baseline source differs from delivered108')
 require(file_sha(a.maps_baseline)==BASELINE_MAPS_SHA256,'Baseline maps differ from delivered108')
 release_raw=a.release_report.read_bytes();release=json.loads(release_raw)
 require(release.get('build')==109 and release.get('complete') is True and release.get('integrationPassed') is True,'Incomplete release109 receipt')
 require(release.get('baselineApkSha256')==BASELINE_APK_SHA256,'Release baseline APK differs from delivered108')
 require(a.apk.is_file(),'Final signed APK is missing')
 apk_receipt=release.get('artifacts',{}).get('apk',{}).get('sha256')
 require(apk_receipt==file_sha(a.apk),'Release APK hash mismatch')
 android_raw=a.native_receipt.read_bytes();android=json.loads(android_raw)
 require(android.get('build')==109 and android.get('passed') is True and android.get('sourceUnchangedDuringBuild') is True,'Android build receipt did not pass/stabilize')
 require(android.get('matchingTest108Signer') is True and android.get('baselineApkSha256')==BASELINE_APK_SHA256,'Android signer/baseline mismatch')
 require({row.get('name') for row in android.get('nativeBuildSteps',[]) if row.get('exitCode')==0}=={'native-arm64-v8a','native-x86_64'},'Missing successful native builds for both ABIs')
 require(android.get('apkSha256')==file_sha(a.apk),'Android build APK hash mismatch')
 require(isinstance(android.get('sourceSha256'),dict) and android['sourceSha256'],'Missing Android source hashes')
 for n,h in android['sourceSha256'].items():check_hash(n,h)
 libraries={}
 with zipfile.ZipFile(a.apk) as apk:
  for name,digest in android.get('nativeLibrarySha256',{}).items():
   safe_name(name);require(name.startswith('lib/') and len(PurePosixPath(name).parts)==3,'Invalid native library receipt path')
   local='native-libs/'+name[4:];check_hash(local,digest);require(sha(apk.read(name))==digest,'APK native library differs: '+name);libraries[local]=digest
 require(set(libraries)=={f'native-libs/{abi}/{lib}' for abi in ('arm64-v8a','x86_64') for lib in ('libopenbw.so','libsmacker.so')},'Expected both rebuilt ABIs and smacker libraries')
 reproduction_raw,reproduction,prepared_hashes=validate_reproduction(a.reconstruction_report)
 plan_receipt=release.get('releasePlan',{});require(plan_receipt.get('path') and plan_receipt.get('sha256'),'Missing release-plan receipt')
 safe_name(plan_receipt['path'])
 check_hash(plan_receipt['path'],plan_receipt['sha256'])
 plan=json.loads(disk(plan_receipt['path']).read_text());scope=validate_scope(plan)
 require(isinstance(plan.get('limits'),list) and all(isinstance(x,str) and not x.startswith('Draft plan:') for x in plan['limits']),'Release limitations are missing or still a draft')
 required_reports=plan.get('reports');required_corpora=plan.get('corpora')
 require(isinstance(required_reports,list) and required_reports and required_corpora==[],'Release plan lacks targeted required reports or includes an unapproved corpus matrix')
 require(all(isinstance(name,str) for name in required_reports+required_corpora) and len(set(required_reports+required_corpora))==len(required_reports+required_corpora),'Invalid or duplicate release plan report')
 for name in required_reports+required_corpora:safe_name(name)
 report_rows=release.get('reports');require(isinstance(report_rows,dict) and report_rows,'Missing final release report list')
 special_names={a.native_receipt.relative_to(ROOT).as_posix(),a.reconstruction_report.relative_to(ROOT).as_posix()}
 require(set(report_rows)==set(required_reports+required_corpora)|special_names,'Release report inventory differs from bound plan')
 require(release.get('newRegressionMaps')==plan.get('newRegressionMaps'),'Release regression-map inventory differs from bound plan')
 require(release.get('newOriginalMaps')==plan.get('newOriginalMaps') and release.get('originalMapManifest')==plan.get('originalMapManifest'),'Release original-map inventory differs from bound plan')
 require(release.get('validationScope')==scope and release.get('fullCorpusRevalidated') is False,'Release validation scope differs from bound targeted plan')
 signed_gates=android.get('validationGatesAtSigning')
 require(isinstance(signed_gates,dict) and set(signed_gates)==set(required_reports+required_corpora)|{plan_receipt['path'],a.reconstruction_report.relative_to(ROOT).as_posix()},'Final signing did not bind all release gates')
 for name,digest in signed_gates.items():check_hash(name,digest)
 reports={}
 special={a.native_receipt.resolve(),a.reconstruction_report.resolve(),a.release_report.resolve()}
 for name,row in report_rows.items():
  require(isinstance(row,dict) and row.get('sha256'),'Invalid release report row: '+name)
  path=disk(name)
  if path.resolve() in special:
   require(row.get('passed') is True,'Final build/reconstruction receipt was not indexed as passed')
   check_hash(path,row['sha256']);continue
  is_corpus=name in required_corpora
  require(row.get('passed') is True or is_corpus,'Required release report did not pass: '+name)
  raw,d=validate_report(path,row['sha256'],allow_corpus=is_corpus)
  require(row.get('passed') is d.get('passed'),'Release report status differs from current evidence: '+name)
  if d.get('diagnosticOnly') is True:
   require(row.get('diagnosticOnly') is True,'Diagnostic evidence lost its release label: '+name)
   compatibility=d.get('mapCompatibilityPassed',d.get('compatibilityPassed'))
   if compatibility is not None:require(row.get('mapCompatibilityPassed') is compatibility,'Diagnostic compatibility label differs: '+name)
  if d.get('assessmentOnly') is True:
   require(row.get('assessmentOnly') is True and row.get('assessmentPassed') is True and d.get('assessmentPassed') is True and d.get('complete') is True,'Original-map assessment lost its release label/completion')
   for flag in ('allMapsCompatible','boundedCompatibilityPassed'):
    if flag in d:require(row.get(flag) is d[flag],'Original-map compatibility label differs: '+flag)
  if d.get('staticEvidenceOnly') is True:
   require(row.get('staticEvidenceOnly') is True,'Static reference evidence lost its release label')
  reports[path.relative_to(ROOT).as_posix()]=(raw,d)
 original_additions=validate_new_originals(plan,reports)
 new_maps=release.get('newRegressionMaps')
 require(isinstance(new_maps,list),'Release must explicitly list new regression maps (possibly empty)')
 required={'path','packPath','report','generator'}
 for entry in new_maps:
  require(isinstance(entry,dict) and required<=entry.keys(),'Invalid new regression entry')
  for key in required:safe_name(entry[key])
  require(entry['report'] in reports,'Required fresh regression receipt not indexed/passed: '+entry['report'])
  require(entry['packPath'].startswith('Regression tests/') and entry['packPath'].lower().endswith('.scx'),'Invalid regression destination')

 original_archive=archive_files(a.source_baseline)
 prefixes={PurePosixPath(n).parts[0] for n in original_archive};require(prefixes=={'StarDroid-1.1.1-UMS-test108'},'Baseline source label differs')
 prefix=next(iter(prefixes))+'/';original={n[len(prefix):]:b for n,b in original_archive.items()}
 require('SOURCE-SNAPSHOT.json' in original and 'NATIVE-BUILD.json' in original,'Baseline source metadata missing')
 base_snapshot=json.loads(original['SOURCE-SNAPSHOT.json'])
 for name,digest in base_snapshot['files'].items():require(name in original and sha(original[name])==digest,'Delivered108 snapshot mismatch: '+name)
 current=source_files(original)
 for name,content in original.items():
  if name.startswith(('validation/','tests/')):require(current.get(name)==content,'Historical validation evidence or test runner changed: '+name)
 baseline_maps=archive_files(a.maps_baseline)
 old_map_names={n for n in baseline_maps if PurePosixPath(n).suffix.lower() in {'.scx','.scm'}}
 require(len(old_map_names)==BASELINE_MAP_COUNT and sum(n.startswith('Maps/') for n in old_map_names)==BASELINE_ORIGINAL_COUNT and sum(n.startswith('Regression tests/') for n in old_map_names)==BASELINE_REGRESSION_COUNT,'Baseline map counts differ')
 old_sources_doc=json.loads(baseline_maps['SOURCES.json']);old_regressions=json.loads(baseline_maps['REGRESSION-TESTS.json'])
 require(old_sources_doc.get('build')==108,'Baseline map manifest is not108')
 old_sources=old_sources_doc['originalSourceCredits']
 require(len(old_sources)==BASELINE_ORIGINAL_COUNT and len(old_regressions)==BASELINE_REGRESSION_COUNT,'Baseline source/regression manifest counts differ')
 for row in old_sources+old_regressions:
  name=row['packPath'];require(name in old_map_names and sha(baseline_maps[name])==row['sha256'],'Baseline map provenance mismatch: '+name)
 original_hashes={sha(baseline_maps[n]) for n in old_map_names if n.startswith('Maps/')}
 original_hashes.update(row['sha256'] for row,_ in original_additions)
 require(not any(sha(b) in original_hashes for b in current.values()),'Original community map entered source deliverable')
 maps={n:b for n,b in baseline_maps.items() if n in old_map_names}
 maps.update({'Historical test108/'+n:b for n,b in baseline_maps.items() if n not in old_map_names})
 original_rows=list(old_sources)
 for row,raw in original_additions:
  require(row['packPath'] not in maps,'New original map collides with retained path')
  maps[row['packPath']]=raw;original_rows.append(dict(row))
 regression_rows=[dict(row,validationStatus='Historical evidence; not automatically revalidated by test109') for row in old_regressions]
 for entry in new_maps:
  local,packed,report_name,generator=(entry[k] for k in ('path','packPath','report','generator'))
  path=ROOT/local;raw,report=reports[report_name];digest=verify_fixture(path,report)
  require(report.get('diagnosticOnly') is not True and report.get('assessmentOnly') is not True and report.get('staticEvidenceOnly') is not True,'New regression map requires positive native feature evidence')
  require(packed not in maps,'Duplicate new regression path');maps[packed]=path.read_bytes()
  require(report.get('sourceSha256',report.get('sources',{})).get(generator)==file_sha(ROOT/generator),'Fixture generator missing from final source receipt: '+generator)
  row=dict(filename=path.name,packPath=packed,sha256=digest,size=path.stat().st_size,license='CC0-1.0',original=True,bundledInGame=False,lastValidatedBuild=109,nativeReport=report_name,nativeReportSha256=sha(raw),generator=generator,generatorSha256=file_sha(ROOT/generator),validationStatus='Passed bounded native regression; not a community-map playthrough')
  if 'requiresEudOptions' in entry:
   require(type(entry['requiresEudOptions']) is int and 0<=entry['requiresEudOptions']<=3,'Invalid regression EUD options requirement')
   row['requiresEudOptions']=entry['requiresEudOptions']
  if 'note' in entry:
   require(isinstance(entry['note'],str) and entry['note'].strip(),'Invalid regression fixture note')
   row['note']=entry['note']
  regression_rows.append(row)
 for name,(raw,d) in reports.items():maps['Evidence test109/'+Path(name).name]=raw
 maps['SOURCES.json']=json_bytes(dict(build=109,originalCount=len(original_rows),retainedOriginalCount=BASELINE_ORIGINAL_COUNT,newOriginalCount=len(original_additions),sourceManifest='Historical test108/SOURCES.json',originalSourceCredits=original_rows,note='All retained originals and provenance remain unchanged. Seven user-provided originals are added without edits or license reassignment. Inclusion is not a compatibility pass; inspect each current assessment and its strict/recovery status. Earlier results remain historical.'))
 maps['REGRESSION-TESTS.json']=json_bytes(regression_rows)
 total_maps=BASELINE_MAP_COUNT+len(original_additions)+len(new_maps)
 maps['README.txt']=(f'StarDroid 1.1.1 UMS test109 — separate test maps\n\n{len(original_rows)} original community/user maps and {BASELINE_REGRESSION_COUNT+len(new_maps)} authored regression maps ({total_maps} SCX total).\nAll {BASELINE_MAP_COUNT} maps from delivered test108 remain byte-identical. Seven user-uploaded originals are added unchanged; their inclusion does not assert successful compatibility. {len(new_maps)} new CC0 regression maps have current native test receipts.\n\nEvidence test109 contains current targeted map assessments, subsystem/UI tests and explicitly labeled diagnostics. Strict compatibility, error-recovery continuation and unsupported behavior remain distinct. A diagnostic pass or surviving error-recovery run is not a normal gameplay pass or full map win. The complete test105 corpus matrix remains historical. Keys Movement and Bounce Ball were not pursued in this cycle, as requested.\n\nHistorical test108 preserves every previous report, credit, source manifest and README byte. Earlier results are NOT automatically promoted to test109. The root REGRESSION-TESTS.json labels historical evidence explicitly.\n\nMaps are not bundled into the APK. Import individual maps or this ZIP through StarDroid. Use test109 on all multiplayer devices. Physical Android/radio tests and complete winning playthroughs remain separate.\n').encode()
 scx=[n for n in maps if n.lower().endswith('.scx')];require(len(scx)==total_maps,'Final map count differs')
 for n in old_map_names:require(maps[n]==baseline_maps[n],'Retained map bytes changed')
 maps['SHA256SUMS.txt']=''.join(f'{sha(b)}  {n}\n' for n,b in sorted(maps.items())).encode()

 native=json.loads(original['NATIVE-BUILD.json'])
 native.update(projectName='StarDroid',version='1.1.1',versionCode=109,status='Partial EUD compatibility; exact current bounded results are listed separately from historical evidence.',nativeEngineRebuilt=True,nativeEngineVersion='1.1.1-UMS-test109',nativeSimulationVersion=109,multiplayerProtocolBuild=int(re.search(r"BUILD\s*=\s*(\d+)",(ROOT/"app/src/main/java/org/openbw/androidtest/RoomProtocol.java").read_text())[1]),saveSchema=release['saveSchema'],buildDate=release['createdUtc'][:10],validationScope=scope,fullCorpusRevalidated=False,lastFullCorpusBuild=105,nativeLibraries=libraries,validation='docs/UMS_TEST_BUILD109.md',preparedEngineSources=prepared_hashes,nativeReconstructionReceipt=a.reconstruction_report.relative_to(ROOT).as_posix(),nativeReconstructionReceiptSha256=sha(reproduction_raw),androidBuildReceipt=a.native_receipt.relative_to(ROOT).as_posix(),androidBuildReceiptSha256=sha(android_raw),releaseReceipt=a.release_report.relative_to(ROOT).as_posix(),releaseReceiptSha256=sha(release_raw),validationHashes={n:sha(raw) for n,(raw,_) in reports.items()},historicalValidation='All test108 and earlier reports remain historical unless an explicit current109 report revalidates that behavior.',limits=release.get('limits',[]))
 native['sources']={n:sha(b) for n,b in current.items() if n not in {'SOURCE-SNAPSHOT.json','NATIVE-BUILD.json'} and not n.startswith(('validation/','native-libs/'))}
 current['NATIVE-BUILD.json']=json_bytes(native)
 files={n:sha(b) for n,b in current.items() if n!='SOURCE-SNAPSHOT.json'}
 changes=sorted(n for n,h in files.items() if n not in original or sha(original[n])!=h)
 removals=sorted(set(original)-set(current))
 snapshot=dict(format=2,label=LABEL,baseLabel=base_snapshot.get('label',prefix[:-1]),baseSnapshotSha256=sha(original['SOURCE-SNAPSHOT.json']),baseArchiveSha256=file_sha(a.source_baseline),baseCommit=base_snapshot.get('baseCommit'),workingTreeChanges=changes,workingTreeRemovals=removals,files=files,excluded=['private signing material','caller-owned original game archives and executable','external original and regression corpus map bytes','toolchains and caches','temporary build outputs','native-engine (reconstructed by scripts/prepare_native.py)'])
 current['SOURCE-SNAPSHOT.json']=json_bytes(snapshot)
 summary=dict(build=109,validated=True,sourceFiles=len(current),changedFiles=len(changes),removedFiles=len(removals),originalMaps=len(original_rows),retainedOriginalMaps=BASELINE_ORIGINAL_COUNT,newOriginalMaps=len(original_additions),retainedRegressionMaps=BASELINE_REGRESSION_COUNT,newRegressionMaps=len(new_maps),totalScx=total_maps,apkSha256=file_sha(a.apk),historicalEvidenceNotRevalidated=True)
 if a.check_only:print(json.dumps(dict(summary,checkOnly=True)));return
 require(file_sha(a.apk)==apk_receipt and a.release_report.read_bytes()==release_raw and a.native_receipt.read_bytes()==android_raw and a.reconstruction_report.read_bytes()==reproduction_raw,'Build/release inputs changed during packaging')
 for row,_ in original_additions:check_hash(row['localPath'],row['sha256'])
 late=source_files(original);require(set(late)==set(current),'Source file set changed while packaging')
 for name,content in current.items():
  if name not in {'NATIVE-BUILD.json','SOURCE-SNAPSHOT.json'}:require(late[name]==content,'Source changed while packaging: '+name)
 (ROOT/'NATIVE-BUILD.json').write_bytes(current['NATIVE-BUILD.json']);(ROOT/'SOURCE-SNAPSHOT.json').write_bytes(current['SOURCE-SNAPSHOT.json'])
 a.output.mkdir(parents=True,exist_ok=True)
 source_path=a.output/(LABEL+'-source.zip');map_path=a.output/'StarDroid-EUD-test-maps109.zip'
 write_zip(source_path,{LABEL+'/'+n:b for n,b in current.items()});write_zip(map_path,maps)
 receipt=dict(summary,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),artifacts={str(p.resolve()):dict(sha256=file_sha(p),size=p.stat().st_size) for p in (source_path,map_path)},releaseReportSha256=sha(release_raw),androidReceiptSha256=sha(android_raw),reconstructionReceiptSha256=sha(reproduction_raw),sourceSnapshotSha256=sha(current['SOURCE-SNAPSHOT.json']),sourceBaselineSha256=file_sha(a.source_baseline),mapsBaselineSha256=file_sha(a.maps_baseline))
 (a.output/'package109-receipt.json').write_bytes(json_bytes(receipt));print(json.dumps(receipt,indent=2))
if __name__=='__main__':main()
