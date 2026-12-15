#!/usr/bin/env python3
"""Seal test111 source and maps from final current-build receipts only.
The exact delivered110 source/APK/maps are the baseline. Historical tests and
validation remain unchanged; only named current reports gate this release.
"""
from pathlib import Path, PurePosixPath
import argparse, datetime, hashlib, json, re, stat, zipfile
ROOT=Path(__file__).resolve().parents[1]
LABEL='StarDroid-1.1.1-UMS-test111'
BASELINE_DIST=ROOT.parent/'inputs'
BASELINE_SOURCE_SHA256='bbfca1f16f9a65df7fd5a45ffba615679a40e75b64907d28a217dbb35a8521e6'
BASELINE_MAPS_SHA256='5f8aec9f882c8cea6a3eb958ce16c1e05ed7d3c2680cc1a0272b356077dc28d8'
BASELINE_APK_SHA256='8d9e49c4782c8acb9f383cdf0ed470f70a31187f548b14ef85477372d7b5164c'
BASELINE_MAP_COUNT=132
BASELINE_ORIGINAL_COUNT=36
BASELINE_REGRESSION_COUNT=96
NEW_ORIGINAL_COUNT=0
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
 require(d.get('testedBuild',d.get('build',d.get('featureBuild')))==111,'Report is not test111: '+str(path))
 if 'testedBuild' not in d and 'build' not in d:
  require(any(step.get('passed') is True and step.get('summary',{}).get('engineVersion')==111 for step in d.get('steps',[])),'Feature-only report lacks actual engine111 run: '+str(path))
 require(d.get('passed') is True or is_corpus,'Report did not pass: '+str(path))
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

def validate_reproduction(path):
 raw=disk(path).read_bytes();d=json.loads(raw)
 require(d.get('build')==111 and d.get('passed') is True and d.get('sourcesUnchangedDuringReproduction') is True,'Native source reproduction failed or changed')
 upstream=json.loads((ROOT/'UPSTREAM.json').read_text());archive=upstream['source_archive']['file'];safe_name(archive)
 required_inputs={'UPSTREAM.json','CAMPAIGN-BUILD.json','scripts/prepare_native.py','scripts/prepare_presentation.py','scripts/prepare_feedback.py','scripts/verify_reproduction111.py',archive}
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
 require(isinstance(scope,dict) and scope.get('kind')=='targeted','Explicit targeted test111 validation scope is required')
 require(scope.get('fullCorpusRevalidated') is False and scope.get('historicalCorpusBuild')==105,'Historical105 corpus evidence must remain explicitly historical')
 require(isinstance(scope.get('description'),str) and scope['description'].strip(),'Targeted validation scope description is missing')
 require(plan.get('corpora')==[],'Targeted test111 release cannot imply a fresh full corpus matrix')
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

def validate_community(path):
 """Only unchanged originals with reviewed evidence enter the player download."""
 require(file_sha(BASELINE_DIST/'StarDroid-EUD-test-maps110.zip')==BASELINE_MAPS_SHA256,'Baseline map archive changed')
 baseline=archive_files(BASELINE_DIST/'StarDroid-EUD-test-maps110.zip')
 originals={sha(b):b for n,b in baseline.items() if n.startswith('Maps/') and PurePosixPath(n).suffix.lower() in {'.scx','.scm'}}
 fixtures={sha(b) for n,b in baseline.items() if n.startswith('Regression tests/') and PurePosixPath(n).suffix.lower() in {'.scx','.scm'}}
 archive=archive_files(path)
 maps={n:b for n,b in archive.items() if PurePosixPath(n).suffix.lower() in {'.scx','.scm'}}
 require(maps and len({sha(b) for b in maps.values()})==len(maps),'Empty or duplicate community pack')
 receipt=json.loads((ROOT/'validation/community-maps111.json').read_text())
 require(receipt.get('build')==111 and receipt.get('passed') is True,'Community selection receipt failed')
 require(receipt.get('archiveSha256')==file_sha(path) and receipt.get('archiveBytes')==Path(path).stat().st_size,'Community ZIP differs from its checked selection receipt')
 rows=receipt.get('maps',[])
 require(receipt.get('includedOriginals')==len(maps) and receipt.get('regressionFixtures')==0 and len(rows)==len(maps) and {r['packPath'] for r in rows}==set(maps),'Community selection inventory differs')
 for row in rows:
  require(sha(maps[row['packPath']])==row['sha256'] and len(maps[row['packPath']])==row['bytes'],'Community selection payload differs')
  for evidence in row.get('evidence',[]):check_hash(evidence['path'],evidence['sha256'])
 for name,raw in maps.items():
  require(sha(raw) in originals and originals[sha(raw)]==raw,'Community map differs from original: '+name)
  require(sha(raw) not in fixtures,'Regression fixture entered community pack: '+name)
 require(any(PurePosixPath(n).name.lower().startswith('readme') for n in archive),'Community pack needs its compatibility limits')
 return maps

def validate_release():
 release_path=ROOT/'validation/ums-release111.json'
 release=json.loads(release_path.read_text())
 require(release.get('build')==111 and release.get('complete') is True and release.get('integrationPassed') is True,'Release111 is incomplete')
 require(release.get('baselineSourceSha256')==BASELINE_SOURCE_SHA256 and release.get('baselineApkSha256')==BASELINE_APK_SHA256,'Release baseline differs')
 plan_row=release['releasePlan'];check_hash(plan_row['path'],plan_row['sha256'])
 plan=json.loads(disk(plan_row['path']).read_text());validate_scope(plan)
 require(isinstance(plan.get('limits'),list) and not any(x.startswith('Draft plan:') for x in plan['limits']),'Release limits are still draft')
 names=plan['reports'];require(names and len(names)==len(set(names)),'Invalid report inventory')
 required=set(names)|{'validation/source-reproduction111.json','validation/android-build111.json'}
 require(set(release['reports'])==required,'Release report inventory differs')
 for name,row in release['reports'].items():
  check_hash(name,row['sha256'])
  if name in names:validate_report(name,row['sha256'])
 android=json.loads((ROOT/'validation/android-build111.json').read_text())
 require(android.get('passed') is True and android.get('build')==111 and android.get('matchingTest110Signer') is True and android.get('sourceUnchangedDuringBuild') is True,'Android build or signing receipt failed')
 require(android.get('baselineApkSha256')==BASELINE_APK_SHA256,'Android baseline differs')
 require({x['name'] for x in android.get('nativeBuildSteps',[]) if x.get('exitCode')==0}=={'native-arm64-v8a','native-x86_64'},'Both native ABIs must be rebuilt')
 gates=android.get('validationGatesAtSigning',{})
 require(set(gates)==set(names)|{plan_row['path'],'validation/source-reproduction111.json'},'Signing does not bind all required gates')
 for name,h in gates.items():check_hash(name,h)
 for name,h in android['sourceSha256'].items():check_hash(name,h)
 _,reproduction,prepared=validate_reproduction('validation/source-reproduction111.json')
 apk=ROOT/'dist'/(LABEL+'.apk');require(file_sha(apk)==android['apkSha256']==release['artifacts']['apk']['sha256'],'Signed APK differs')
 apk_files=archive_files(apk);libraries={}
 for name,h in android['nativeLibrarySha256'].items():
  require(name.startswith('lib/') and sha(apk_files[name])==h,'APK library mismatch')
  local='native-libs/'+name[4:];check_hash(local,h);libraries[local]=h
 require(set(libraries)=={f'native-libs/{a}/{n}' for a in ('arm64-v8a','x86_64') for n in ('libopenbw.so','libsmacker.so')},'Incomplete APK ABIs')
 community=ROOT/'dist/StarDroid-EUD-community-maps111.zip'
 require(file_sha(community)==release['artifacts']['communityMaps']['sha256'],'Community ZIP changed after sealing')
 maps=validate_community(community)
 return release,plan,android,reproduction,prepared,libraries,maps

def main():
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--check-only',action='store_true');args=parser.parse_args()
 require(file_sha(BASELINE_DIST/'StarDroid-1.1.1-UMS-test110-source.zip')==BASELINE_SOURCE_SHA256,'Source baseline differs')
 release,plan,android,reproduction,prepared,libraries,maps=validate_release()
 archive=archive_files(BASELINE_DIST/'StarDroid-1.1.1-UMS-test110-source.zip')
 prefix='StarDroid-1.1.1-UMS-test110/'
 require(all(n.startswith(prefix) for n in archive),'Baseline root differs')
 original={n[len(prefix):]:b for n,b in archive.items()}
 baseline_snapshot=json.loads(original['SOURCE-SNAPSHOT.json'])
 for name,h in baseline_snapshot['files'].items():require(sha(original[name])==h,'Baseline snapshot mismatch: '+name)
 current=source_files(original)
 require(not set(original)-set(current),'Baseline source files were removed')
 for name,raw in original.items():
  if name.startswith(('validation/','tests/')):require(current[name]==raw,'Historical evidence changed: '+name)
 original_maps={sha(b) for n,b in archive_files(BASELINE_DIST/'StarDroid-EUD-test-maps110.zip').items() if n.startswith('Maps/') and PurePosixPath(n).suffix.lower() in {'.scx','.scm'}}
 require(not any(sha(b) in original_maps for b in current.values()),'Community map entered source delivery')
 native=json.loads(original['NATIVE-BUILD.json'])
 native.update(projectName='StarDroid',version='1.1.1',versionCode=111,status='Targeted UMS and EUD compatibility; exact coverage and limits are in the current release report.',nativeEngineRebuilt=True,nativeEngineVersion=LABEL,nativeSimulationVersion=111,multiplayerProtocolBuild=80,saveSchema=release['saveSchema'],buildDate=release['createdUtc'][:10],validationScope=plan['validationScope'],fullCorpusRevalidated=False,lastFullCorpusBuild=105,nativeLibraries=libraries,validation='docs/UMS_TEST_BUILD111.md',preparedEngineSources=prepared,nativeReconstructionReceipt='validation/source-reproduction111.json',nativeReconstructionReceiptSha256=file_sha(ROOT/'validation/source-reproduction111.json'),androidBuildReceipt='validation/android-build111.json',androidBuildReceiptSha256=file_sha(ROOT/'validation/android-build111.json'),releaseReceipt='validation/ums-release111.json',releaseReceiptSha256=file_sha(ROOT/'validation/ums-release111.json'),validationHashes={n:r['sha256'] for n,r in release['reports'].items()},historicalValidation='All test110 and earlier reports remain historical unless a named current111 report reruns that behavior.',limits=release['limits'])
 native['sources']={n:sha(b) for n,b in current.items() if n not in {'SOURCE-SNAPSHOT.json','NATIVE-BUILD.json'} and not n.startswith(('validation/','native-libs/'))}
 current['NATIVE-BUILD.json']=json_bytes(native)
 files={n:sha(b) for n,b in current.items() if n!='SOURCE-SNAPSHOT.json'}
 changes=sorted(n for n,h in files.items() if n not in original or sha(original[n])!=h)
 snapshot=dict(format=2,label=LABEL,baseLabel=baseline_snapshot['label'],baseSnapshotSha256=sha(original['SOURCE-SNAPSHOT.json']),baseArchiveSha256=BASELINE_SOURCE_SHA256,baseCommit=baseline_snapshot.get('baseCommit'),workingTreeChanges=changes,workingTreeRemovals=[],files=files,excluded=['private signing material','caller-owned game data and executables','community and generated regression map bytes','toolchains and caches','temporary build outputs','native-engine reconstructed by scripts/prepare_native.py'])
 current['SOURCE-SNAPSHOT.json']=json_bytes(snapshot)
 summary=dict(build=111,validated=True,sourceFiles=len(current),changedFiles=len(changes),removedFiles=0,communityMaps=len(maps),apkSha256=android['apkSha256'],fullCorpusRevalidated=False)
 if args.check_only:print(json.dumps(dict(summary,checkOnly=True)));return
 late=source_files(original);require(set(late)==set(current),'Source inventory changed during packaging')
 for name,raw in current.items():
  if name not in {'NATIVE-BUILD.json','SOURCE-SNAPSHOT.json'}:require(late[name]==raw,'Source changed during packaging: '+name)
 validate_release()
 for name in ('NATIVE-BUILD.json','SOURCE-SNAPSHOT.json'):(ROOT/name).write_bytes(current[name])
 dest=ROOT/'dist'/(LABEL+'-source.zip');write_zip(dest,{LABEL+'/'+n:b for n,b in current.items()})
 artifacts=[dest,ROOT/'dist'/(LABEL+'.apk'),ROOT/'dist/StarDroid-EUD-community-maps111.zip']
 summary.update(createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),artifacts={str(p.resolve()):dict(sha256=file_sha(p),size=p.stat().st_size) for p in artifacts},sourceBaselineSha256=BASELINE_SOURCE_SHA256,mapsBaselineSha256=BASELINE_MAPS_SHA256,sourceSnapshotSha256=sha(current['SOURCE-SNAPSHOT.json']))
 (ROOT/'dist/package111-receipt.json').write_bytes(json_bytes(summary))
 (ROOT/'dist/SHA256SUMS111.txt').write_text(''.join(f'{file_sha(p)}  {p.name}\n' for p in artifacts))
 print(json.dumps(summary,indent=2))

if __name__=='__main__':main()

