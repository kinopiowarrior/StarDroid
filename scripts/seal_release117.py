#!/usr/bin/env python3
"""Bind current test117 receipts without promoting historical gameplay claims."""
from pathlib import Path
import datetime, hashlib, importlib.util, json, re

ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('package117',ROOT/'scripts/package_test117.py')
seal=importlib.util.module_from_spec(spec);spec.loader.exec_module(seal)
need=seal.require

def main():
 compatibility=seal.validate_compatibility_versions()
 plan_path=ROOT/'tests/release_plan117.json';raw=plan_path.read_bytes();plan=json.loads(raw)
 scope=seal.validate_scope(plan)
 names=plan.get('reports');need(isinstance(names,list) and names and len(names)==len(set(names)),'Explicit unique current reports required')
 limits=plan.get('limits');need(isinstance(limits,list) and limits and all(isinstance(x,str) and not x.startswith('Draft plan:') for x in limits),'Final limits required')
 reports={}
 for name in names:
  seal.safe_name(name);need(name.startswith('validation/'),'Reports must be under validation/')
  _,d=seal.validate_report(name)
  row=dict(sha256=seal.file_sha(ROOT/name),passed=d['passed'])
  for flag in ('diagnosticOnly','assessmentOnly','diagnosticChecksPassed','slotResolved','slotMachineOperational','staticEvidenceOnly','historicalGameplayEvidence','fullPlaythroughsVerified'):
   if flag in d:row[flag]=d[flag]
  reports[name]=row
 seal.validate_reproduction('validation/source-reproduction117.json')
 android_path=ROOT/'validation/android-build117.json';android=json.loads(android_path.read_text())
 need(android.get('build')==117 and android.get('passed') is True and android.get('matchingTest116Signer') is True and android.get('sourceUnchangedDuringBuild') is True,'Android receipt failed')
 need(android.get('baselineApkSha256')==seal.BASELINE_APK_SHA256,'Wrong Android baseline')
 need(android.get('compatibilityVersions')==compatibility,'Android compatibility policy differs')
 need({x['name'] for x in android.get('nativeBuildSteps',[]) if x.get('exitCode')==0}=={'native-arm64-v8a','native-x86_64'},'Both native ABI builds required')
 gates=android.get('validationGatesAtSigning',{})
 need(set(gates)==set(names)|{'tests/release_plan117.json','validation/source-reproduction117.json'},'Signing gate inventory differs')
 for name,h in gates.items():seal.check_hash(name,h)
 for name,h in android['sourceSha256'].items():seal.check_hash(name,h)
 for name in ('validation/source-reproduction117.json','validation/android-build117.json'):
  reports[name]=dict(sha256=seal.file_sha(ROOT/name),passed=True)
 apk=ROOT/'dist'/(seal.LABEL+'.apk');need(seal.file_sha(apk)==android['apkSha256'],'APK differs')
 community=ROOT/'dist/StarDroid-EUD-community-maps111.zip';maps=seal.validate_community(community)
 poker_artifact=seal.validate_poker_artifact()
 schema=re.search(r'uint64_t\s+version\s*=\s*(\d+)\s*;', (ROOT/'native/save_state.h').read_text())
 need(schema is not None,'Save schema unavailable')
 need(plan_path.read_bytes()==raw,'Plan changed while sealing')
 for name,row in reports.items():seal.check_hash(name,row['sha256'])
 report=dict(build=117,version='1.1.1',complete=True,integrationPassed=True,allEudMapsSupported=False,allUmsSemanticsVerified=False,retainedCommunityPackBuild=111,communityMapGameplayRevalidated=False,saveSchema=int(schema[1]),compatibilityVersions=compatibility,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),baselineSourceSha256=seal.BASELINE_SOURCE_SHA256,baselineApkSha256=seal.BASELINE_APK_SHA256,baselineMapsSha256=seal.BASELINE_MAPS_SHA256,validationScope=scope,fullCorpusRevalidated=False,releasePlan=dict(path='tests/release_plan117.json',sha256=hashlib.sha256(raw).hexdigest()),reports=reports,corpora=[],artifacts=dict(apk=dict(path=apk.relative_to(ROOT).as_posix(),sha256=seal.file_sha(apk),bytes=apk.stat().st_size),communityMaps=dict(path=community.relative_to(ROOT).as_posix(),sha256=seal.file_sha(community),bytes=community.stat().st_size,mapCount=len(maps))),limits=limits)
 report['artifacts']['safePokerMap']=poker_artifact
 (ROOT/'validation/ums-release117.json').write_bytes(seal.json_bytes(report))
 print(json.dumps(dict(build=117,complete=True,integrationPassed=True,reports=len(reports),communityMaps=len(maps))))

if __name__=='__main__':main()
