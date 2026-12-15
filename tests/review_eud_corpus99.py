#!/usr/bin/env python3
"""Independently verify raw logs for Classic19 and explicitly selected Modern4.

No map/gameplay mutation and no conversion of unsupported runs into passes.
"""
from pathlib import Path
import argparse,hashlib,importlib.util,json,re,zipfile,tempfile,subprocess

ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def need(value,why):
 if not value:raise AssertionError(why)
def main():
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument('--classic',type=Path,default=ROOT/'validation/eud-corpus99.json')
 parser.add_argument('--modern',type=Path,default=ROOT/'validation/eud-corpus-modern99.json')
 parser.add_argument('--map-pack',type=Path,required=True)
 parser.add_argument('--output',type=Path,required=True)
 args=parser.parse_args()
 driver_path=ROOT/'tests/run_eud_corpus99.py'
 spec=importlib.util.spec_from_file_location('reviewed_corpus99',driver_path)
 driver=importlib.util.module_from_spec(spec);spec.loader.exec_module(driver)
 manifest_path=ROOT/'tests/eud_maps99_sources.json';manifest=json.loads(manifest_path.read_text())
 need(len(manifest)==19,'Manifest must retain19 originals')
 by_name={item['filename']:item for item in manifest};indices={item['filename']:i for i,item in enumerate(manifest)}
 need(len(by_name)==19,'Duplicate original filename')
 modern_names={manifest[i]['filename'] for i in (0,3,10,15)}
 report_hashes={};input_hashes={};sources=driver.runner.sources();external={};binary_path=None;asset_path=None;summaries=[]
 baseline_path=ROOT/'validation/eud-corpus98.json';baseline_report=json.loads(baseline_path.read_text())
 need(baseline_report.get('build')==98 and baseline_report.get('complete') and baseline_report.get('boundedAcceptancePassed'),'Missing stable baseline corpus')
 baseline_modes={(row['filename'],run['mode']):run for row in baseline_report['maps'] for run in row['runs'] if run.get('passed') and run.get('requiredEvidenceSatisfied')}
 need(len(baseline_modes)==baseline_report['counts']['profileRunsPassed'],'Baseline mode evidence count differs')
 report_hashes[str(baseline_path.relative_to(ROOT))]=sha(baseline_path)
 baseline_mode_regressions=[]
 speed_path=ROOT/'validation/eud-speed-guards98.json';speed=json.loads(speed_path.read_text())
 need(speed.get('analysisVerified') and speed.get('mapCompatibilityPassed')is False,'Historical speed diagnosis scope changed')
 known_timing={case['filename']:case for case in speed['cases']}
 report_hashes[str(speed_path.relative_to(ROOT))]=sha(speed_path)
 for profile,profile_id,report_path,expected_names in [('classic',1,args.classic,set(by_name)),('modern',2,args.modern,modern_names)]:
  report=json.loads(report_path.read_text());report_hashes[str(report_path.relative_to(ROOT))]=sha(report_path)
  need(report['build']==99 and report['complete']is True,'Incomplete or wrong build report')
  need(all(report.get(k)is True for k in ('sourcesUnchangedDuringRuns','originalInputsUnchangedDuringRuns','diagnosticEvidenceUnchangedDuringRuns','boundedAcceptancePassed')),'Unstable sources/inputs or baseline regression')
  need(report.get('timingProfile')==profile and report.get('timingProfileId')==profile_id and report.get('providerTurnsPerSecond')==24,'Unrequested timing contract')
  need(report['manifestOriginalMapCount']==19 and set(report['selectedOriginalFilenames'])==expected_names and len(report['selectedOriginalFilenames'])==len(expected_names),'Requested map matrix differs')
  need(sha(manifest_path)==report['manifest']['sha256'] and sha(driver_path)==report['driverSha256'],'Changed manifest/driver')
  need(sources==report['sourceSha256'],'Current source inventory differs')
  for rel,digest in sources.items():need(sha(ROOT/rel)==digest,'Changed source: '+rel)
  for name,digest in report['inputSha256'].items():
   need(sha(name)==digest,'Changed original input: '+name)
   if name in input_hashes:need(input_hashes[name]==digest,'Shared input differs across profiles')
   input_hashes[name]=digest
  bundle=hashlib.sha256(json.dumps(report['inputSha256'],sort_keys=True,separators=(',',':')).encode()).hexdigest()
  need(bundle==report['inputBundleSha256'],'Input bundle differs')
  names=[item['filename'] for item in report['maps']]
  need(len(names)==len(set(names))==len(expected_names) and set(names)==expected_names,'Missing/duplicate map report')
  need([row['index']for row in report['maps']]==sorted(indices[name]for name in expected_names),'Map index/order differs')
  need(report['speedDiagnosisReceiptSha256']==sha(speed_path),'Historical speed evidence differs')
  passing=[];mode_passes=0;views=0;frames=0;attempts=0;process_passes=0;input_maps=set()
  for result in report['maps']:
   name=result['filename'];original=by_name[name];index=indices[name]
   need(result['index']==index and result['sha256']==original['sha256'] and result['size']==original['size'],'Map identity differs')
   need(result.get('timingProfile')==profile and result.get('timingProfileId')==profile_id and result.get('providerTurnsPerSecond')==24,'Map timing metadata differs')
   expected=driver.expected_profile(index,original)
   need(result['profile']==expected,'Profile does not match declared policy: '+name)
   expected_modes=expected['requiredModes'];actual_modes=[run['mode']for run in result['runs']]
   need(actual_modes and len(actual_modes)==len(set(actual_modes)) and actual_modes==expected_modes[:len(actual_modes)],'Unknown/reordered/skipped mode')
   okay=actual_modes==expected_modes
   for run in result['runs']:
    mode=run['mode'];requested=expected['requestedViewpointFrames']if mode=='viewpoints'else expected['requestedSimulationFrames']
    need(run['requestedFrames']==requested,'Frame target differs')
    command=run['command'];need(len(command)==8,'Unrecognized native command')
    executable=Path(command[0]).resolve();assets=Path(command[1]).resolve();map_path=Path(command[2]).resolve()
    need(command[3:]==[mode,str(requested),'-1',str(profile_id),'24'],'Actual command differs from explicit requested profile')
    if binary_path is None:binary_path=executable;asset_path=assets
    need(executable==binary_path and assets==asset_path,'Reports used different native binaries/assets')
    need(map_path.name==name and report['inputSha256'].get(str(map_path))==original['sha256'] and map_path.stat().st_size==original['size'],'Original map bytes/path differ')
    input_maps.add(str(map_path))
    need(run['driverSha256']==report['driverSha256'] and run['inputBundleSha256']==bundle,'Run provenance differs')
    need(run['binarySha256']==report['binarySha256'] and run['mapSha256']==original['sha256'],'Run binary/map differs')
    log=ROOT/run['log'];need(sha(log)==run['logSha256'],'Raw log changed');report_hashes[run['log']]=sha(log)
    text=log.read_text(errors='replace');native_summaries=[json.loads(line[7:])for line in text.splitlines()if line.startswith('RESULT ')]
    need(native_summaries==run['summaries'],'Reported summary differs from raw native output')
    process=run['exitCode']==0 and bool(native_summaries) and '\nPASS 'in text
    need(run['passed']==process,'Process pass differs from output')
    if process:need(not any(line.startswith('FAIL:')for line in text.splitlines()),'Failure hidden by process status')
    if 'stateDump'in run:
     state=ROOT/run['stateDump'];need(sha(state)==run['stateDumpSha256'],'Failure dump changed');report_hashes[run['stateDump']]=sha(state)
     match=re.match(r'frame ([0-9a-f]+) ',state.read_text(errors='replace'));need(match and run['failureFrame']==int(match[1],16),'Failure frame differs from native dump')
    summary=native_summaries[-1]if native_summaries else{}
    timing=summary.get('timingProfile')==profile_id and summary.get('providerTurnsPerSecond')==24
    if mode=='viewpoints':evidence=bool(timing and summary.get('viewpointIndependent')and summary.get('humanViewpoints',0)>1 and summary.get('viewpointFrames',0)>=requested)
    else:
     activity=summary.get('ordinaryGameplayMoveVerified')or(name=='Potatos Defense EUD.scx'and summary.get('authoredDifficultyMoveIssued')and summary.get('createdEnemyUnitsAfterStartup',0)>0)
     reached=summary.get('frames',0)>=requested or(summary.get('outcome',0)!=0 and summary.get('frames',0)>=720)
     evidence=bool(timing and activity and reached and summary.get('saveContinuationVerified')and summary.get('replayVerified')and summary.get('replayFrames')==summary.get('frames'))
    need(run['requiredEvidenceSatisfied']==evidence,'Required activity/save/replay/timing evidence differs')
    okay=okay and process and evidence
    process_passes+=int(process);attempts+=1
    if process and evidence:
     mode_passes+=1;views+=sum(s.get('humanViewpoints',0)for s in native_summaries);frames+=sum(s.get('replayFrames',0)for s in native_summaries)
   need(actual_modes==(expected_modes if result['runs'][0]['passed']else['smoke']),'Runner stopped outside failure policy')
   need(result['profilePassed']==okay,'Reported map pass differs from required evidence')
   expected_status='bounded gameplay profile passed'if okay else('blocked during startup'if not result['runs'][0]['passed']and result['runs'][0].get('failureFrame',999999)<=2 else('runtime blocked'if not result['runs'][0]['passed']else'gameplay profile failed'))
   need(result['status']==expected_status,'Status differs from native evidence')
   if okay:passing.append(name)
   else:need(result.get('blocker'),'Failed map lacks blocker')
   if profile=='classic'and name in known_timing:
    case=known_timing[name];first=result['runs'][0]
    need(not okay and not first['passed']and first.get('failureFrame')==2,'Classic original timing guard unexpectedly changed')
    need(case['mapSha256']==original['sha256'],'Historical map identity changed')
    text=(ROOT/first['log']).read_text(errors='replace')
    need('unsupported memory read at 0x00000000'in text and case['literalNull']['trigger']in text,'Classic no longer reaches the diagnosed original guard')
  assets={str((asset_path/name).resolve())for name in('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
  need(len(input_maps)==len(expected_names) and set(report['inputSha256'])==input_maps|assets,'Input set differs from selected originals/assets')
  baseline={item['filename']for item in manifest if item['baselineProfilePassed']} & expected_names
  callers={item['filename']for item in manifest if item.get('archive')} & expected_names
  need(baseline.issubset(passing) and callers.issubset(passing) and report['baselineRegressionMaps']==[],'Caller or prior passing map regressed')
  if profile=='classic':
   current_modes={(row['filename'],run['mode']):run for row in report['maps'] for run in row['runs']}
   for key in baseline_modes:
    run=current_modes.get(key,{})
    if not(run.get('passed') and run.get('requiredEvidenceSatisfied')):baseline_mode_regressions.append(dict(filename=key[0],mode=key[1]))
   need(not baseline_mode_regressions,'A previously passing mode regressed, including modes of partially passing maps: '+str(baseline_mode_regressions))
  counts=report['counts'];need(counts['totalOriginalMapFiles']==len(expected_names) and counts['existingCallerMaps']==len(callers)and counts['internetMapFiles']==len(expected_names)-len(callers),'Selected-map totals differ')
  need(counts['boundedGameplayProfilePasses']==len(passing)and counts['existingCallerProfilePasses']==len(callers&set(passing))and counts['internetProfilePasses']==len(set(passing)-callers),'Map pass counts differ')
  need(counts['processRunsAttempted']==attempts and counts['processRunsPassed']==process_passes and counts['profileRunsPassed']==mode_passes and counts['humanViewpointsChecked']==views and counts['exactReplayFramesChecked']==frames,'Run/viewpoint/replay totals differ')
  for key,status in [('startupBlockedMaps','blocked during startup'),('runtimeBlockedMaps','runtime blocked'),('additionalProfileFailureMaps','gameplay profile failed')]:need(counts[key]==sum(row['status']==status for row in report['maps']),'Status count differs')
  need(report['passed']==report['allMapsPassed']==(len(passing)==len(expected_names)),'All-map claim differs')
  summaries.append(dict(timingProfile=profile,timingProfileId=profile_id,providerTurnsPerSecond=24,mapCount=len(expected_names),passingMaps=passing,failedMaps=sorted(expected_names-set(passing)),modeReportsChecked=attempts,passingModeReports=mode_passes,humanViewpoints=views,exactReplayFrames=frames,corpusReport=str(report_path.relative_to(ROOT)),corpusReportSha256=sha(report_path)))
 need(binary_path is not None and sha(binary_path)==report['binarySha256'],'Current frozen native binary differs')
 receipt_path=binary_path.with_suffix('.sources.json');receipt=json.loads(receipt_path.read_text())
 need(receipt['sourceSha256']==sources and receipt['binarySha256']==sha(binary_path),'Frozen binary source receipt differs')
 external[str(receipt_path)]=sha(receipt_path)
 pack_path=ROOT/'validation/eud-map-pack99.json';pack=json.loads(pack_path.read_text());report_hashes[str(pack_path.relative_to(ROOT))]=sha(pack_path)
 need(pack.get('passed') and pack.get('complete') and pack.get('testedGameplayBuild')==99 and pack.get('finalTest99ResultsIncluded'),'Map download is not final99 evidence')
 need(pack['mapCount']==26 and pack['communityMapCount']==19 and pack['regressionMapCount']==7 and pack['verifiedMapImports']==52 and pack['manifestSha256']==sha(manifest_path),'Map download inventory/import differs')
 need(pack['corpusReportSha256']==sha(args.classic) and pack['additionalCorpusReportSha256']==sha(args.modern),'Pack has different profile reports')
 zombie_path=ROOT/'validation/eud-zombie-solo99.json';zombie=json.loads(zombie_path.read_text())
 need(zombie.get('analysisVerified') is True and zombie.get('blanketSoloBanProven') is False and zombie.get('alternateSoloRolesTested') is False and zombie.get('mapCompatibilityPassed') is False,'Zombie diagnosis exceeds the tested solo role')
 need(sha(zombie_path)==pack['zombieSoloDiagnosisSha256'] and zombie['inspectorSha256']==sha(ROOT/'tests/inspect_zombie_solo99.py'),'Zombie analysis receipt/source differs')
 need(len(zombie['inputSha256'])==6,'Zombie diagnosis omits original/live inputs')
 for path,digest in zombie['inputSha256'].items():
  need(sha(path)==digest,'Zombie diagnosis input changed: '+path)
  if path in input_hashes:need(input_hashes[path]==digest,'Zombie original identity differs')
  input_hashes[path]=digest
 classic_report=json.loads(args.classic.read_text());zombie_map=next(row for row in classic_report['maps']if row['index']==13)
 zombie_solo=next(run for run in zombie_map['runs']if run['mode']=='solo')
 need(not zombie_solo['passed'] and zombie_solo['logSha256']==zombie['logSha256'] and zombie_solo['stateDumpSha256']==zombie['stateSha256'] and zombie_solo['failureFrame']==zombie['observedFailureFrame'],'Zombie diagnosis does not describe the final Classic solo run')
 need(zombie['observedOriginalDefeatTrigger']==23 and zombie['observedFailureFrame']==123 and zombie['sourceSha256']==zombie_map['sha256'],'Zombie objective-loss diagnosis differs')
 report_hashes[str(zombie_path.relative_to(ROOT))]=sha(zombie_path)
 need(pack['zipSha256']==sha(args.map_pack) and pack['zipBytes']==args.map_pack.stat().st_size,'Final map ZIP changed')
 for rel,digest in pack['sourceSha256'].items():need(sha(ROOT/rel)==digest,'Importer/packager source changed')
 catalog_path=ROOT/'tests/eud_regression_maps99.json';catalog=json.loads(catalog_path.read_text())
 need(len(catalog)==len(pack['regressionMaps'])==7 and pack['regressionCatalogSha256']==sha(catalog_path),'Regression catalog changed')
 catalog_by_name={row['filename']:row for row in catalog}
 need({row['filename']for row in pack['regressionMaps']}==set(catalog_by_name),'Regression scene inventory differs')
 with zipfile.ZipFile(args.map_pack)as archive, tempfile.TemporaryDirectory(prefix='review-scenes99-')as temporary:
  need(archive.testzip()is None,'ZIP CRC failed')
  names={n for n in archive.namelist()if Path(n).suffix.lower()in('.scx','.scm')}
  need(names=={item['packPath']for item in manifest}|{row['packPath']for row in pack['regressionMaps']},'Pack omitted/added maps')
  generated={}
  for scene in pack['regressionMaps']:
   recipe=catalog_by_name[scene['filename']]
   need(all(scene[k]==v for k,v in recipe.items()),'Regression scene recipe/notes differ')
   blob=archive.read(scene['packPath'])
   need(len(blob)==scene['size'] and hashlib.sha256(blob).hexdigest()==scene['sha256'],'Regression scene changed')
   need(scene['license']=='CC0-1.0' and scene['generatorSha256']==sha(ROOT/scene['generator']),'Regression source differs')
   report_path=ROOT/scene['nativeReport'];native_report=json.loads(report_path.read_text())
   need(native_report.get('passed') and native_report.get('sourcesUnchangedDuringRun'),'Regression native report failed')
   need(sha(report_path)==scene['nativeReportSha256'] and archive.read(scene['archiveReportPath'])==report_path.read_bytes(),'Regression native evidence differs')
   report_hashes[str(report_path.relative_to(ROOT))]=sha(report_path)
   for group in ('sourceSha256','inputSha256'):
    for rel,digest in native_report[group].items():need(sha(ROOT/Path(rel))==digest,'Regression source/input drift')
   if recipe['recipe']=='directory':
    step=next(x for x in native_report['steps']if x['name']=='fixtures');cmd=step['command'];fixture=Path(cmd[cmd.index('--output-dir')+1])/scene['filename']
    native_step=next(x for x in native_report['steps']if x['name']==scene['nativeStep']);native=Path(native_step['command'][0]);expected_binary=native_report['binarySha256']
    native_log=native.parent/native_step['log']
    producer_log=native.parent/'fixtures.log';need(sha(producer_log)==step['logSha256'],'Regression producer log drift')
    witnesses=[json.loads(line)for line in producer_log.read_text().splitlines()if line.startswith('{')]
    need(next(x['sha256']for x in witnesses if x.get('file')==scene['filename'])==scene['sha256'],'Regression native fixture hash differs')
   else:
    cmd=next(x for x in native_report['commands']if len(x)>1 and Path(x[1]).resolve()==(ROOT/scene['generator']).resolve());fixture=Path(cmd[-1]);native=fixture.parent/'current';expected_binary=native_report['artifactSha256']['current']
    native_step=next(x for x in native_report['results']if x['name']==scene['nativeStep']);native_log=Path(native_step['log'])
    need(native_report['artifactSha256'][scene['filename']]==scene['sha256'],'Color native fixture hash differs')
   need(native_step.get('passed') and native_step.get('exitCode')==0 and sha(native_log)==native_step['logSha256'],'Regression native run/log drift');external[str(native_log)]=native_step['logSha256']
   need(sha(native)==expected_binary and fixture.read_bytes()==blob,'Regression native binary/fixture drift');external[str(native)]=expected_binary;input_hashes[str(fixture)]=scene['sha256']
   key=scene['generator']
   if key not in generated:
    dest=Path(temporary)/Path(key).stem;dest.mkdir()
    command=['python3',str(ROOT/key),'--output-dir',str(dest)]if recipe['recipe']=='directory'else['python3',str(ROOT/key),str(dest/scene['filename'])]
    subprocess.run(command,check=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE);generated[key]=dest
   need((generated[key]/scene['filename']).read_bytes()==blob,'Regression scene does not regenerate')
  need(json.loads(archive.read('REGRESSION-TESTS.json'))==pack['regressionMaps'],'Embedded regression catalog differs')
  need({row['path']for row in pack['regressionReports']}=={row['nativeReport']for row in pack['regressionMaps']} and len(pack['regressionReports'])==5,'Regression receipt inventory differs')
  for row in pack['regressionReports']:need(row['sha256']==sha(ROOT/row['path']) and archive.read(row['archivePath'])==(ROOT/row['path']).read_bytes(),'Embedded regression report differs')
  for item in manifest:
   blob=archive.read(item['packPath']);need(len(blob)==item['size']and hashlib.sha256(blob).hexdigest()==item['sha256'],'Pack rewrote an original')
  need(archive.read('TEST-RESULTS.json')==args.classic.read_bytes() and archive.read('TEST-RESULTS-MODERN.json')==args.modern.read_bytes(),'Embedded test report differs')
  need(archive.read('ZOMBIE-SOLO-DIAGNOSIS.json')==zombie_path.read_bytes(),'Embedded Zombie diagnosis differs')
 classic,modern=summaries
 modern_report=json.loads(args.modern.read_text())
 classic_passed_modes={(row['filename'],run['mode'])for row in classic_report['maps']for run in row['runs']if run.get('passed')and run.get('requiredEvidenceSatisfied')}
 additional_modern_modes=[dict(filename=row['filename'],mode=run['mode'],summary=run['summaries'][-1])for row in modern_report['maps']for run in row['runs']if run.get('passed')and run.get('requiredEvidenceSatisfied')and(row['filename'],run['mode'])not in classic_passed_modes]
 sources=dict(sources);sources[str(driver_path.relative_to(ROOT))]=sha(driver_path);sources[str(Path(__file__).relative_to(ROOT))]=sha(__file__)
 sources.update(pack['sourceSha256'])
 sources['tests/inspect_zombie_solo99.py']=sha(ROOT/'tests/inspect_zombie_solo99.py')
 accepted=dict(build=99,reviewed=True,originalInputCount=19,downloadCommunityMapCount=19,downloadRegressionMapCount=7,allFiveSuppliedMapsPassed=True,baselineRegressionMaps=[],
  baselineModeChecks=len(baseline_modes),baselineModeRegression=baseline_mode_regressions,
  passingMapCount=len(classic['passingMaps']),blockedMapCount=19-len(classic['passingMaps']),
  additionallyPassingModernMaps=sorted(set(modern['passingMaps'])-set(classic['passingMaps'])),
  additionalModernPassingModes=additional_modern_modes,
  profiles=summaries,modeReportsChecked=sum(x['modeReportsChecked']for x in summaries),passingProfiles=sum(x['passingModeReports']for x in summaries),
  humanViewpoints=sum(x['humanViewpoints']for x in summaries),exactReplayFrames=sum(x['exactReplayFrames']for x in summaries),
  corpusReportSha256=sha(args.classic),additionalCorpusReportSha256=sha(args.modern),reportSha256=report_hashes,
  sourceSha256=sources,inputSha256=input_hashes,binaryPath=str(binary_path),binarySha256=sha(binary_path),externalReportSha256=external,
  mapZipSha256=sha(args.map_pack),mapZipBytes=args.map_pack.stat().st_size,fullPlaythroughsClaimed=False,physicalAndroidTested=False)
 args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(accepted,indent=2)+'\n')
 print(json.dumps({k:accepted[k]for k in('reviewed','originalInputCount','passingMapCount','additionallyPassingModernMaps','passingProfiles','humanViewpoints','exactReplayFrames')},indent=2))
if __name__=='__main__':main()
