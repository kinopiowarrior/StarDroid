#!/usr/bin/env python3
"""Index final test105 receipts using an explicit, reviewable release plan.

Plan keys:
  reports: ["validation/eud-feature105.json", ...] (all must pass)
  corpora: ["validation/eud-corpus105.json", ...] (complete, no baseline regressions)
  newRegressionMaps: [{"path": "build-native/.../fixture.scx",
    "packPath": "Regression tests/Feature105.scx", "report": "validation/...105.json",
    "generator": "tests/create_...105.py"}, ...]
  limits: ["Exact remaining limitations", ...]
No historical report is automatically promoted to current evidence.
"""
from pathlib import Path
import argparse, importlib.util, json, hashlib, datetime, re
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('package105',ROOT/'scripts/package_test105.py')
seal=importlib.util.module_from_spec(spec);spec.loader.exec_module(seal)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
need=seal.require

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--plan',type=Path,default=ROOT/'tests/release_plan105.json')
 a=p.parse_args();plan_path=a.plan.resolve();plan_raw=plan_path.read_bytes();plan=json.loads(plan_raw)
 plan_name=plan_path.relative_to(ROOT).as_posix()
 need(isinstance(plan,dict),'Release plan must be an object')
 names=plan.get('reports');corpus_names=plan.get('corpora');new_maps=plan.get('newRegressionMaps');extra_limits=plan.get('limits')
 need(isinstance(names,list) and names and all(isinstance(x,str) for x in names),'Explicit nonempty reports list required')
 need(isinstance(corpus_names,list) and corpus_names and all(isinstance(x,str) for x in corpus_names),'Explicit nonempty corpora list required')
 need(len(set(names+corpus_names))==len(names+corpus_names),'Duplicate release report path')
 need(isinstance(new_maps,list),'Explicit newRegressionMaps list required (may be empty)')
 need(isinstance(extra_limits,list) and all(isinstance(x,str) for x in extra_limits),'Explicit limits list required')
 need(not any(x.startswith('Draft plan:') for x in extra_limits),'Replace the draft release limitations before sealing')
 reports={};corpora={}
 for name in names:
  seal.safe_name(name);need(name.startswith('validation/'),'Reports must belong to validation/')
  path=ROOT/name;raw,data=seal.validate_report(path)
  reports[name]={'sha256':sha(path),'passed':True}
  if data.get('diagnosticOnly') is True:
   reports[name].update(diagnosticOnly=True,status='Passed diagnostic integrity; not a map compatibility pass.')
   if 'mapCompatibilityPassed' in data:reports[name]['mapCompatibilityPassed']=data['mapCompatibilityPassed']
 for name in corpus_names:
  seal.safe_name(name);need(name.startswith('validation/') and 'corpus' in name,'Invalid corpus report path')
  path=ROOT/name;raw,data=seal.validate_report(path,allow_corpus=True)
  need(data.get('complete') is True and data.get('boundedAcceptancePassed') is True,'Corpus lacks complete bounded acceptance: '+name)
  need(data.get('baselineModeRegressions')==[] and data.get('baselineRegressionMaps')==[],'Corpus has baseline regressions or missing comparisons: '+name)
  need(data.get('sourcesUnchangedDuringRuns') is True and data.get('originalInputsUnchangedDuringRuns') is True,'Corpus inputs changed: '+name)
  authored_scope=seal.validate_authored_controls(data)
  profile=data.get('timingProfile');need(profile in {'classic','modern'} and profile not in corpora,'Missing/duplicate corpus timing profile')
  reports[name]={'sha256':sha(path),'passed':data['passed'],'status':'Complete bounded matrix; known failed maps retained as failures.'}
  corpora[profile]={'counts':data['counts'],'newlyPassingMaps':data['newlyPassingMaps'],'priorPassingModesRegressed':0,'supportedAuthoredControlsPassed':True,'supportedAuthoredControlScope':authored_scope,'allAuthoredControlsPassed':data['authoredControlsPassed']}
 need(set(corpora)=={'classic','modern'},'Both Classic and Modern corpus receipts are required')
 seal.validate_reproduction(ROOT/'validation/source-reproduction105.json')
 for name in ('android-build105','source-reproduction105'):
  path=ROOT/'validation'/f'{name}.json';data=json.loads(path.read_text())
  need(data.get('passed') is True,'Required final receipt failed: '+name)
  reports[str(path.relative_to(ROOT))]={'sha256':sha(path),'passed':True}
 android=json.loads((ROOT/'validation/android-build105.json').read_text())
 need(android.get('build')==105 and android.get('sourceUnchangedDuringBuild') is True and android.get('matchingTest104Signer') is True,'Android build/version/signer receipt failed')
 need({row.get('name') for row in android.get('nativeBuildSteps',[]) if row.get('exitCode')==0}=={'native-arm64-v8a','native-x86_64'},'Both native ABI build receipts are required')
 signed_gates=android.get('validationGatesAtSigning')
 need(isinstance(signed_gates,dict) and set(signed_gates)==set(names+corpus_names)|{plan_name,'validation/source-reproduction105.json'},'Final signing did not bind all release gates')
 for name,digest in signed_gates.items():seal.check_hash(name,digest)
 need(android.get('baselineApkSha256')==seal.BASELINE_APK_SHA256,'Android baseline differs from delivered104')
 for name,digest in android['sourceSha256'].items():seal.check_hash(name,digest)
 apk=ROOT/'dist/StarDroid-1.1.1-UMS-test105.apk'
 need(sha(apk)==android['apkSha256'],'APK differs from final build receipt')
 for entry in new_maps:
  need(isinstance(entry,dict) and {'path','packPath','report','generator'}<=entry.keys(),'Incomplete new regression map entry')
  for key in ('path','packPath','report','generator'):seal.safe_name(entry[key])
  need(entry['report'] in names,'New fixture must use a required passed current report')
  raw,report=seal.validate_report(entry['report'])
  need(report.get('diagnosticOnly') is not True,'New regression map requires feature evidence, not diagnostic-only evidence')
  seal.verify_fixture(ROOT/entry['path'],report)
  need(report.get('sourceSha256',report.get('sources',{})).get(entry['generator'])==sha(ROOT/entry['generator']),'New regression generator lacks final source receipt')
 schema=re.search(r'uint64_t\s+version\s*=\s*(\d+)\s*;', (ROOT/'native/save_state.h').read_text())
 need(schema is not None,'Cannot establish actual save schema')
 limits=[
  'EUD support is partial; failed original maps are not counted as compatible.',
  'Bounded gameplay, save continuation and exact replay checks are not winning/full map playthroughs.',
  'No physical Android device, two-phone radio test, or Android lint was run.',
  'Earlier reports remain historical unless a current105 receipt explicitly revalidates the behavior.',
  'Replays require matching engine105; all multiplayer devices need build105.',
  'Arbitrary Windows machine code, DLLs, native callbacks and complete newer-client layouts remain unsupported.',
  *extra_limits]
 need(plan_path.read_bytes()==plan_raw,'Release plan changed during validation')
 for name,row in reports.items():seal.check_hash(name,row['sha256'])
 report={'build':105,'version':'1.1.1','saveSchema':int(schema[1]),'complete':True,
  'integrationPassed':True,'allEudMapsSupported':False,
  'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),
  'baselineApkSha256':seal.BASELINE_APK_SHA256,'baselineSourceSha256':seal.BASELINE_SOURCE_SHA256,'baselineMapsSha256':seal.BASELINE_MAPS_SHA256,
  'releasePlan':{'path':plan_name,'sha256':hashlib.sha256(plan_raw).hexdigest()},
  'artifacts':{'apk':{'path':str(apk.relative_to(ROOT)),'sha256':sha(apk),'bytes':apk.stat().st_size}},
  'reports':reports,'corpora':corpora,'newRegressionMaps':new_maps,'limits':limits}
 path=ROOT/'validation/ums-release105.json';path.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
 print(json.dumps({'complete':True,'integrationPassed':True,'corpora':corpora,'newRegressionMaps':len(new_maps)},ensure_ascii=False))
if __name__=='__main__':main()
