#!/usr/bin/env python3
"""Inspect actual delivered test113 ZIP bytes and reconstruct the native tree."""
from pathlib import Path
import datetime, importlib.util, json, subprocess, tempfile
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('package113',ROOT/'scripts/package_test113.py')
seal=importlib.util.module_from_spec(spec);spec.loader.exec_module(seal)
need=seal.require

def main():
 dist=ROOT/'dist';receipt=json.loads((dist/'package113-receipt.json').read_text())
 need(receipt.get('build')==113 and receipt.get('validated') is True,'Package receipt failed')
 for name,row in receipt['artifacts'].items():
  p=Path(name);need(p.stat().st_size==row['size'] and seal.file_sha(p)==row['sha256'],'Artifact changed: '+p.name)
 archive=seal.archive_files(dist/(seal.LABEL+'-source.zip'));prefix=seal.LABEL+'/'
 need(all(n.startswith(prefix) for n in archive),'Unexpected ZIP root')
 source={n[len(prefix):]:b for n,b in archive.items()};snapshot=json.loads(source['SOURCE-SNAPSHOT.json'])
 need(set(source)==set(snapshot['files'])|{'SOURCE-SNAPSHOT.json'},'Source inventory differs')
 for n,h in snapshot['files'].items():need(seal.sha(source[n])==h,'Snapshot mismatch: '+n)
 old=seal.archive_files(seal.BASELINE_DIST/'StarDroid-1.1.1-UMS-test112-source.zip');old_prefix='StarDroid-1.1.1-UMS-test112/'
 old={n[len(old_prefix):]:b for n,b in old.items()}
 need(not set(old)-set(source),'Baseline source files were removed')
 history={n:b for n,b in old.items() if n.startswith(('tests/','validation/','patches/')) or __import__('re').fullmatch(r'BUILD\d+\.txt',n)}
 need(all(source[n]==b for n,b in history.items()),'Historical tests/evidence changed')
 native=json.loads(source['NATIVE-BUILD.json']);android=json.loads(source['validation/android-build113.json'])
 need(native['versionCode']==113 and android['build']==113 and android['passed'] and android['matchingTest112Signer'],'Build metadata mismatch')
 apk=seal.archive_files(dist/(seal.LABEL+'.apk'))
 for n,h in android['nativeLibrarySha256'].items():
  need(seal.sha(apk[n])==h==seal.sha(source['native-libs/'+n[4:]]),'APK/source library mismatch')
 with tempfile.TemporaryDirectory(prefix='stardroid-delivered113-') as temporary:
  stage=Path(temporary)
  for n,b in source.items():
   seal.safe_name(n);p=stage/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
  r=subprocess.run(['python3',str(stage/'scripts/prepare_native.py')],cwd=stage,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
  need(r.returncode==0,'Delivered source reconstruction failed')
  rebuilt={p.relative_to(stage).as_posix():seal.file_sha(p) for p in (stage/'native-engine').rglob('*') if p.is_file()}
  need(rebuilt==native['preparedEngineSources'],'Delivered engine differs from signed build')
  reproduction=json.loads(source['validation/source-reproduction113.json'])
  wrappers={p.relative_to(stage).as_posix():seal.file_sha(p) for p in (stage/'native/generated').glob('*.cpp')}
  need(wrappers==reproduction['generatedSources'],'Delivered wrapper differs')
  for n,h in android['sourceSha256'].items():need(seal.file_sha(stage/n)==h,'Signed source input differs: '+n)
 maps=seal.validate_community(dist/'StarDroid-EUD-community-maps111.zip')
 need(len(maps)==receipt['communityMaps'],'Community map count differs')
 report=dict(build=113,passed=True,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourceEntries=len(source),historicalFilesUnchanged=len(history),removedSourceFiles=0,actualDeliveredZipReconstructed=True,reconstructedEngineFiles=len(rebuilt),generatedWrappers=len(wrappers),communityMaps=len(maps),communityOriginalBytesUnchanged=True,retainedCommunityPackBuild=111,communityMapGameplayRevalidated=False,testFixturesIncluded=False,fullCorpusRevalidated=False,artifacts=receipt['artifacts'],sourceSha256={'scripts/verify_artifacts113.py':seal.file_sha(Path(__file__))})
 (dist/'artifact-validation113.json').write_bytes(seal.json_bytes(report));print(json.dumps(report,indent=2))

if __name__=='__main__':main()
