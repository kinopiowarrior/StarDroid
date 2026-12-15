#!/usr/bin/env python3
"""Index final test109 receipts using an explicit, reviewable release plan.

Plan keys:
  reports: ["validation/eud-feature109.json", ...] (all must pass)
  corpora: [] (test105 full corpus remains historical for this targeted release)
  newRegressionMaps: [{"path": "build-native/.../fixture.scx",
    "packPath": "Regression tests/Feature109.scx", "report": "validation/...109.json",
    "generator": "tests/create_...109.py"}, ...]
  limits: ["Exact remaining limitations", ...]
No historical report is automatically promoted to current evidence.
"""
from pathlib import Path
import argparse, importlib.util, json, hashlib, datetime, re
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('package109',ROOT/'scripts/package_test109.py')
seal=importlib.util.module_from_spec(spec);spec.loader.exec_module(seal)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
need=seal.require

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--plan',type=Path,default=ROOT/'tests/release_plan109.json')
 a=p.parse_args();plan_path=a.plan.resolve();plan_raw=plan_path.read_bytes();plan=json.loads(plan_raw)
 plan_name=plan_path.relative_to(ROOT).as_posix()
 need(isinstance(plan,dict),'Release plan must be an object')
 names=plan.get('reports');corpus_names=plan.get('corpora');new_maps=plan.get('newRegressionMaps');extra_limits=plan.get('limits')
 original_maps=plan.get('newOriginalMaps');original_manifest=plan.get('originalMapManifest')
 need(isinstance(names,list) and names and all(isinstance(x,str) for x in names),'Explicit nonempty reports list required')
 scope=seal.validate_scope(plan)
 need(corpus_names==[],'Targeted test109 release requires an empty current-corpus list')
 need(len(set(names+corpus_names))==len(names+corpus_names),'Duplicate release report path')
 need(isinstance(new_maps,list),'Explicit newRegressionMaps list required (may be empty)')
 need(isinstance(extra_limits,list) and all(isinstance(x,str) for x in extra_limits),'Explicit limits list required')
 need(not any(x.startswith('Draft plan:') for x in extra_limits),'Replace the draft release limitations before sealing')
 reports={};corpora={};report_data={}
 for name in names:
  seal.safe_name(name);need(name.startswith('validation/'),'Reports must belong to validation/')
  path=ROOT/name;raw,data=seal.validate_report(path)
  reports[name]={'sha256':sha(path),'passed':True};report_data[name]=data
  if data.get('diagnosticOnly') is True:
   reports[name].update(diagnosticOnly=True,status='Passed diagnostic integrity; not a map compatibility pass.')
   compatibility=data.get('mapCompatibilityPassed',data.get('compatibilityPassed'))
   if compatibility is not None:reports[name]['mapCompatibilityPassed']=compatibility
  if data.get('assessmentOnly') is True:
   need(data.get('assessmentPassed') is True and data.get('complete') is True,'Original-map assessment is incomplete')
   reports[name].update(assessmentOnly=True,assessmentPassed=True,status='Completed pinned original-map assessment; individual strict/recovery results remain separate and this is not a full-playthrough pass.')
   for flag in ('allMapsCompatible','boundedCompatibilityPassed'):
    if flag in data:reports[name][flag]=data[flag]
   if name=='validation/eud-undertower109.json':reports[name]['status']='Passed bounded original-menu, tutorial-skip and numbered-group controls with omitted-input comparisons; no wave combat or full playthrough is claimed.'
  if data.get('staticEvidenceOnly') is True:
   reports[name].update(staticEvidenceOnly=True,status='Pinned static reference comparison; runtime behavior is validated by the separate native feature gate.')
 seal.validate_new_originals(plan,report_data)
 seal.validate_reproduction(ROOT/'validation/source-reproduction109.json')
 for name in ('android-build109','source-reproduction109'):
  path=ROOT/'validation'/f'{name}.json';data=json.loads(path.read_text())
  need(data.get('passed') is True,'Required final receipt failed: '+name)
  reports[str(path.relative_to(ROOT))]={'sha256':sha(path),'passed':True}
 android=json.loads((ROOT/'validation/android-build109.json').read_text())
 need(android.get('build')==109 and android.get('sourceUnchangedDuringBuild') is True and android.get('matchingTest108Signer') is True,'Android build/version/signer receipt failed')
 need({row.get('name') for row in android.get('nativeBuildSteps',[]) if row.get('exitCode')==0}=={'native-arm64-v8a','native-x86_64'},'Both native ABI build receipts are required')
 signed_gates=android.get('validationGatesAtSigning')
 need(isinstance(signed_gates,dict) and set(signed_gates)==set(names+corpus_names)|{plan_name,'validation/source-reproduction109.json'},'Final signing did not bind all release gates')
 for name,digest in signed_gates.items():seal.check_hash(name,digest)
 need(android.get('baselineApkSha256')==seal.BASELINE_APK_SHA256,'Android baseline differs from delivered108')
 for name,digest in android['sourceSha256'].items():seal.check_hash(name,digest)
 apk=ROOT/'dist/StarDroid-1.1.1-UMS-test109.apk'
 need(sha(apk)==android['apkSha256'],'APK differs from final build receipt')
 for entry in new_maps:
  need(isinstance(entry,dict) and {'path','packPath','report','generator'}<=entry.keys(),'Incomplete new regression map entry')
  for key in ('path','packPath','report','generator'):seal.safe_name(entry[key])
  need(entry['report'] in names,'New fixture must use a required passed current report')
  raw,report=seal.validate_report(entry['report'])
  need(report.get('diagnosticOnly') is not True and report.get('assessmentOnly') is not True and report.get('staticEvidenceOnly') is not True,'New regression map requires positive native feature evidence')
  seal.verify_fixture(ROOT/entry['path'],report)
  need(report.get('sourceSha256',report.get('sources',{})).get(entry['generator'])==sha(ROOT/entry['generator']),'New regression generator lacks final source receipt')
 schema=re.search(r'uint64_t\s+version\s*=\s*(\d+)\s*;', (ROOT/'native/save_state.h').read_text())
 need(schema is not None,'Cannot establish actual save schema')
 limits=[
  'EUD support is partial; failed original maps are not counted as compatible.',
  'Bounded gameplay, save continuation and exact replay checks are not winning/full map playthroughs.',
  'No physical Android device, two-phone radio test, or Android lint was run.',
  'Earlier reports remain historical unless a current109 receipt explicitly revalidates the behavior.',
  'The complete test105 corpus matrix remains historical; test109 uses the targeted checks listed in its bound release plan.',
  'Replays require matching engine109; all multiplayer devices need build109.',
  'Arbitrary Windows machine code, DLLs, native callbacks and complete newer-client layouts remain unsupported.',
  *extra_limits]
 need(plan_path.read_bytes()==plan_raw,'Release plan changed during validation')
 for name,row in reports.items():seal.check_hash(name,row['sha256'])
 report={'build':109,'version':'1.1.1','saveSchema':int(schema[1]),'complete':True,
  'integrationPassed':True,'allEudMapsSupported':False,'validationScope':scope,'fullCorpusRevalidated':False,
  'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),
  'baselineApkSha256':seal.BASELINE_APK_SHA256,'baselineSourceSha256':seal.BASELINE_SOURCE_SHA256,'baselineMapsSha256':seal.BASELINE_MAPS_SHA256,
  'releasePlan':{'path':plan_name,'sha256':hashlib.sha256(plan_raw).hexdigest()},
  'artifacts':{'apk':{'path':str(apk.relative_to(ROOT)),'sha256':sha(apk),'bytes':apk.stat().st_size}},
  'reports':reports,'corpora':corpora,'newOriginalMaps':original_maps,'originalMapManifest':original_manifest,'newRegressionMaps':new_maps,'limits':limits}
 path=ROOT/'validation/ums-release109.json';path.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
 print(json.dumps({'complete':True,'integrationPassed':True,'corpora':corpora,'newRegressionMaps':len(new_maps)},ensure_ascii=False))
if __name__=='__main__':main()
