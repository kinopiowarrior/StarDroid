#!/usr/bin/env python3
"""Independently verify raw logs for Classic 28 and explicitly selected Modern 11.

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
 parser.add_argument('--classic',type=Path,default=ROOT/'validation/eud-corpus102.json')
 parser.add_argument('--modern',type=Path,default=ROOT/'validation/eud-corpus-modern102.json')
 parser.add_argument('--map-pack',type=Path,required=True)
 parser.add_argument('--output',type=Path,required=True)
 args=parser.parse_args()
 driver_path=ROOT/'tests/run_eud_corpus102.py'
 spec=importlib.util.spec_from_file_location('reviewed_corpus102',driver_path)
 driver=importlib.util.module_from_spec(spec);spec.loader.exec_module(driver)
 manifest_path=ROOT/'tests/eud_maps102_sources.json';manifest=json.loads(manifest_path.read_text())
 need(len(manifest)==28,'Manifest must retain 28 originals')
 by_name={item['filename']:item for item in manifest};indices={item['filename']:i for i,item in enumerate(manifest)}
 need(len(by_name)==28,'Duplicate original filename')
 modern_names={manifest[i]['filename'] for i in (0,3,10,15,21,22,23,24,25,26,27)}
 catalog_path=ROOT/'tests/eud_regression_maps102.json';catalog=json.loads(catalog_path.read_text())
 retained_scenes={row['filename']for row in json.loads((ROOT/'tests/eud_regression_maps101.json').read_text())}
 retained_pack_path=ROOT/'validation/eud-map-pack101.json'
 retained_hashes={row['filename']:row['sha256']for row in json.loads(retained_pack_path.read_text())['regressionMaps']}
 need(retained_scenes.issubset({row['filename']for row in catalog}),'Missing retained scenes')
 report_hashes={str(retained_pack_path.relative_to(ROOT)):sha(retained_pack_path)};input_hashes={};sources=driver.runner.sources();external={};binary_path=None;asset_path=None;summaries=[]
 baseline_path=ROOT/'validation/eud-corpus101.json';baseline_report=json.loads(baseline_path.read_text())
 need(baseline_report.get('build')==101 and baseline_report.get('complete') and baseline_report.get('boundedAcceptancePassed'),'Missing stable baseline corpus')
 need(len(baseline_report['maps'])==28,'Prior original inventory differs')
 for original in baseline_report['maps']:
  need(original['filename']in by_name and by_name[original['filename']]['sha256']==original['sha256'] and by_name[original['filename']]['size']==original['size'],'Retained original map bytes changed')
 baseline_modes={(row['filename'],run['mode']):run for row in baseline_report['maps'] for run in row['runs'] if run.get('passed') and run.get('requiredEvidenceSatisfied')}
 need(len(baseline_modes)==baseline_report['counts']['profileRunsPassed'],'Baseline mode evidence count differs')
 report_hashes[str(baseline_path.relative_to(ROOT))]=sha(baseline_path)
 baseline_mode_regressions=[]
 modern_baseline_path=ROOT/'validation/eud-corpus-modern101.json';modern_baseline_report=json.loads(modern_baseline_path.read_text())
 need(modern_baseline_report.get('build')==101 and modern_baseline_report.get('complete') and modern_baseline_report.get('boundedAcceptancePassed'),'Missing stable Modern baseline corpus')
 modern_baseline_modes={(row['filename'],run['mode']):run for row in modern_baseline_report['maps'] for run in row['runs'] if run.get('passed') and run.get('requiredEvidenceSatisfied')}
 need(len(modern_baseline_modes)==9 and len(modern_baseline_modes)==modern_baseline_report['counts']['profileRunsPassed'],'Modern baseline mode evidence count differs')
 for original in modern_baseline_report['maps']:
  need(original['filename']in by_name and by_name[original['filename']]['sha256']==original['sha256'] and by_name[original['filename']]['size']==original['size'],'Retained Modern original map bytes changed')
 report_hashes[str(modern_baseline_path.relative_to(ROOT))]=sha(modern_baseline_path)
 modern_baseline_mode_regressions=[]
 speed_path=ROOT/'validation/eud-speed-guards98.json';speed=json.loads(speed_path.read_text())
 need(speed.get('analysisVerified') and speed.get('mapCompatibilityPassed')is False,'Historical speed diagnosis scope changed')
 known_timing={case['filename']:case for case in speed['cases']}
 report_hashes[str(speed_path.relative_to(ROOT))]=sha(speed_path)
 for profile,profile_id,report_path,expected_names in [('classic',1,args.classic,set(by_name)),('modern',2,args.modern,modern_names)]:
  report=json.loads(report_path.read_text());report_hashes[str(report_path.relative_to(ROOT))]=sha(report_path)
  need(report['build']==102 and report['complete']is True and report.get('reuseOnly')is True and report.get('runIndices')==[] and report.get('runModes')==[],'Incomplete, non-aggregated or wrong build report')
  need(all(report.get(k)is True for k in ('sourcesUnchangedDuringRuns','originalInputsUnchangedDuringRuns','diagnosticEvidenceUnchangedDuringRuns','boundedAcceptancePassed')),'Unstable sources/inputs or baseline regression')
  need(report.get('timingProfile')==profile and report.get('timingProfileId')==profile_id and report.get('providerTurnsPerSecond')==24,'Unrequested timing contract')
  need(report['manifestOriginalMapCount']==28 and set(report['selectedOriginalFilenames'])==expected_names and len(report['selectedOriginalFilenames'])==len(expected_names),'Requested map matrix differs')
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
    need(run.get('originalMapUnchangedDuringRun')is True and run.get('binaryUnchangedDuringRun')is True,'Per-run original or binary changed')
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
     activity=summary.get('ordinaryGameplayMoveVerified')or(original.get('id')=='rB64dT6R'and summary.get('authoredKeyMovementVerified')and summary.get('authoredKeyCommands')==4)or(name=='Potatos Defense EUD.scx'and summary.get('authoredDifficultyMoveIssued')and summary.get('createdEnemyUnitsAfterStartup',0)>0)
     reached=summary.get('frames',0)>=requested or(summary.get('outcome',0)!=0 and summary.get('frames',0)>=720)
     evidence=bool(timing and activity and reached and summary.get('saveContinuationVerified')and summary.get('replayVerified')and summary.get('replayFrames')==summary.get('frames'))
    need(run['requiredEvidenceSatisfied']==evidence,'Required activity/save/replay/timing evidence differs')
    okay=okay and process and evidence
    process_passes+=int(process);attempts+=1
    if process and evidence:
     mode_passes+=1;views+=sum(s.get('humanViewpoints',0)for s in native_summaries);frames+=sum(s.get('replayFrames',0)for s in native_summaries)
   need(actual_modes==(expected_modes if result['runs'][0]['passed']else['smoke']),'Runner stopped outside failure policy')
   need(result['profilePassed']==okay,'Reported map pass differs from required evidence')
   expected_status='bounded gameplay profile passed'if okay else('blocked during startup'if not result['runs'][0]['passed']and result['runs'][0].get('failureFrame',100100100)<=2 else('runtime blocked'if not result['runs'][0]['passed']else'gameplay profile failed'))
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
  baseline={item['filename']for item in manifest if item['baselineProfiles'].get(profile,False)} & expected_names
  callers={item['filename']for item in manifest if driver.supplied(item)} & expected_names
  need(baseline.issubset(passing) and (callers&baseline).issubset(passing) and report['baselineRegressionMaps']==[] and report['baselineModeRegressions']==[],'Caller or prior passing map regressed')
  current_modes={(row['filename'],run['mode']):run for row in report['maps']for run in row['runs']}
  for item in manifest:
   if item['filename']not in expected_names:continue
   for mode in item['baselinePassingModes'].get(profile,[]):
    old_run=current_modes.get((item['filename'],mode),{})
    need(old_run.get('passed')and old_run.get('requiredEvidenceSatisfied'),'Previously passing '+profile+' mode regressed: '+item['filename']+' '+mode)
  if profile=='classic':
   current_modes={(row['filename'],run['mode']):run for row in report['maps'] for run in row['runs']}
   for key in baseline_modes:
    run=current_modes.get(key,{})
    if not(run.get('passed') and run.get('requiredEvidenceSatisfied')):baseline_mode_regressions.append(dict(filename=key[0],mode=key[1]))
   need(not baseline_mode_regressions,'A previously passing mode regressed, including modes of partially passing maps: '+str(baseline_mode_regressions))
  else:
   for key in modern_baseline_modes:
    run=current_modes.get(key,{})
    if not(run.get('passed') and run.get('requiredEvidenceSatisfied')):modern_baseline_mode_regressions.append(dict(filename=key[0],mode=key[1]))
   need(not modern_baseline_mode_regressions,'A previously passing Modern mode regressed: '+str(modern_baseline_mode_regressions))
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
 pack_path=ROOT/'validation/eud-map-pack102.json';pack=json.loads(pack_path.read_text());report_hashes[str(pack_path.relative_to(ROOT))]=sha(pack_path)
 need(pack.get('passed') and pack.get('complete') and pack.get('testedGameplayBuild')==102 and pack.get('finalTest102ResultsIncluded'),'Map download is not final102 evidence')
 need(pack['mapCount']==len(manifest)+len(catalog) and pack['communityMapCount']==28 and pack['regressionMapCount']==len(catalog) and pack['verifiedMapImports']==2*(len(manifest)+len(catalog)) and pack['manifestSha256']==sha(manifest_path),'Map download inventory/import differs')
 need(pack['corpusReportSha256']==sha(args.classic) and pack['additionalCorpusReportSha256']==sha(args.modern),'Pack has different profile reports')
 zombie_path=ROOT/'validation/eud-zombie-solo102.json';zombie=json.loads(zombie_path.read_text())
 need(zombie.get('analysisVerified') is True and zombie.get('blanketSoloBanProven') is False and zombie.get('alternateSoloRolesTested') is False and zombie.get('mapCompatibilityPassed') is False,'Zombie diagnosis exceeds the tested solo role')
 need(sha(zombie_path)==pack['zombieSoloDiagnosisSha256'] and zombie['inspectorSha256']==sha(ROOT/'tests/inspect_zombie_solo102.py'),'Zombie analysis receipt/source differs')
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
 catalog_path=ROOT/'tests/eud_regression_maps102.json';catalog=json.loads(catalog_path.read_text())
 need(len(catalog)==len(pack['regressionMaps']) and pack['regressionCatalogSha256']==sha(catalog_path),'Regression catalog changed')
 catalog_by_name={row['filename']:row for row in catalog}
 need({row['filename']for row in pack['regressionMaps']}==set(catalog_by_name),'Regression scene inventory differs')
 with zipfile.ZipFile(args.map_pack)as archive, tempfile.TemporaryDirectory(prefix='review-scenes102-')as temporary:
  need(archive.testzip()is None,'ZIP CRC failed')
  names={n for n in archive.namelist()if Path(n).suffix.lower()in('.scx','.scm')}
  need(names=={item['packPath']for item in manifest}|{row['packPath']for row in pack['regressionMaps']},'Pack omitted/added maps')
  generated={}
  for scene in pack['regressionMaps']:
   recipe=catalog_by_name[scene['filename']]
   need(all(scene[k]==v for k,v in recipe.items()),'Regression scene recipe/notes differ')
   blob=archive.read(scene['packPath'])
   need(len(blob)==scene['size'] and hashlib.sha256(blob).hexdigest()==scene['sha256'],'Regression scene changed')
   if scene['filename']in retained_hashes:need(scene['sha256']==retained_hashes[scene['filename']],'Retained test101 regression scene bytes changed')
   need(scene['license']=='CC0-1.0' and scene['generatorSha256']==sha(ROOT/scene['generator']),'Regression source differs')
   report_path=ROOT/scene['nativeReport'];native_report=json.loads(report_path.read_text())
   need(native_report.get('build')==102 and native_report.get('passed') and native_report.get('sourcesUnchangedDuringRun'),'Regression native report is not a passing current102 receipt')
   need(sha(report_path)==scene['nativeReportSha256'] and archive.read(scene['archiveReportPath'])==report_path.read_bytes(),'Regression native evidence differs')
   report_hashes[str(report_path.relative_to(ROOT))]=sha(report_path)
   for group in ('sourceSha256','inputSha256','generatedInputSha256'):
    for rel,digest in native_report.get(group,{}).items():need(sha(ROOT/Path(rel))==digest,'Regression source/input drift')
   if recipe['recipe']in('directory','directory-positional'):
    steps=native_report.get('steps',[])+native_report.get('results',[])
    step=next(x for x in steps if len(x['command'])>1 and Path(x['command'][1]).resolve()==(ROOT/scene['generator']).resolve());cmd=step['command'];fixture=Path(cmd[cmd.index('--output-dir')+1]if recipe['recipe']=='directory'else cmd[-1])/scene['filename']
    native_step=next(x for x in steps if x['name']==scene['nativeStep']);native=Path(native_step['command'][0]);expected_binary=native_report['binarySha256']
    need(str(fixture.parent)in native_step['command']or str(fixture)in native_step['command'],'Native regression used a different fixture directory')
    native_log=native.parent/native_step['log']
    producer_log=Path(step['log']);producer_log=producer_log if producer_log.is_absolute()else native.parent/producer_log;need(sha(producer_log)==step['logSha256'],'Regression producer log drift')
    witnesses=[]
    for line in producer_log.read_text().splitlines():
     if line.startswith(('{','[')):
      value=json.loads(line);witnesses.extend(value if isinstance(value,list)else[value])
    hashes=[row['sha256']for row in witnesses+native_report.get('fixtures',[])if row.get('file')==scene['filename']and'sha256'in row]
    for group in('fixtureSha256','inputSha256','generatedInputSha256'):
     values=native_report.get(group,{})
     if isinstance(values,dict):hashes.extend(digest for path,digest in values.items()if Path(path).resolve()==fixture.resolve())
    if native_report.get('fixture')and Path(native_report['fixture']).resolve()==fixture.resolve()and isinstance(native_report.get('fixtureSha256'),str):hashes.append(native_report['fixtureSha256'])
    need(bool(hashes)and all(digest==scene['sha256']for digest in hashes),'Regression native fixture hash differs')
   elif recipe['recipe']=='file':
    cmd=next(x for x in native_report['commands']if len(x)>1 and Path(x[1]).resolve()==(ROOT/scene['generator']).resolve());fixture=Path(cmd[-1]);native=fixture.parent/'current';expected_binary=native_report['artifactSha256']['current']
    native_step=next(x for x in native_report['results']if x['name']==scene['nativeStep']);native_log=Path(native_step['log'])
    need(native_report['artifactSha256'][scene['filename']]==scene['sha256'],'Color native fixture hash differs')
    need(any(cmd and Path(cmd[0])==native and str(fixture)in cmd for cmd in native_report['commands']),'Native color test used a different fixture')
   elif recipe['recipe']in('single','codec'):
    steps=native_report.get('steps',[])+native_report.get('results',[])
    generator_step=next(x for x in steps if len(x['command'])>1 and Path(x['command'][1]).resolve()==(ROOT/scene['generator']).resolve())
    fixture=Path(generator_step['command'][-1]);native_step=next(x for x in steps if x['name']==scene['nativeStep'])
    native=Path(native_step['command'][0]);expected_binary=native_report['binarySha256'];native_log=Path(native_step['log'])
    if not native_log.is_absolute():native_log=native.parent/native_log
    need(str(fixture)in native_step['command'],'Exact fixture was not consumed by native test')
    if recipe['recipe']=='single':need(native_report['fixtureSha256']==scene['sha256']and Path(native_report['fixture'])==fixture,'Standalone fixture evidence differs')
    else:need(native_report['regressionMap']['sha256']==scene['sha256']and Path(native_report['regressionMap']['path'])==fixture,'Codec fixture evidence differs')
   else:raise ValueError('Unknown regression recipe')
   need(native_step.get('passed',native_step.get('exitCode')==0) and native_step.get('exitCode',0)==0 and sha(native_log)==native_step['logSha256'],'Regression native run/log drift');external[str(native_log)]=native_step['logSha256']
   need(sha(native)==expected_binary and fixture.read_bytes()==blob,'Regression native binary/fixture drift');external[str(native)]=expected_binary;input_hashes[str(fixture)]=scene['sha256']
   key=scene['generator']
   if key not in generated:
    dest=Path(temporary)/Path(key).stem;dest.mkdir()
    command=['python3',str(ROOT/key),'--output-dir',str(dest)]if recipe['recipe']=='directory'else(['python3',str(ROOT/key),str(dest)]if recipe['recipe']=='directory-positional'else['python3',str(ROOT/key),str(dest/scene['filename'])])
    subprocess.run(command,check=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE);generated[key]=dest
   need((generated[key]/scene['filename']).read_bytes()==blob,'Regression scene does not regenerate')
  need(json.loads(archive.read('REGRESSION-TESTS.json'))==pack['regressionMaps'],'Embedded regression catalog differs')
  need({row['path']for row in pack['regressionReports']}=={row['nativeReport']for row in pack['regressionMaps']} and len(pack['regressionReports'])==len({row['nativeReport']for row in catalog}),'Regression receipt inventory differs')
  for row in pack['regressionReports']:need(row['sha256']==sha(ROOT/row['path']) and archive.read(row['archivePath'])==(ROOT/row['path']).read_bytes(),'Embedded regression report differs')
  for item in manifest:
   blob=archive.read(item['packPath']);need(len(blob)==item['size']and hashlib.sha256(blob).hexdigest()==item['sha256'],'Pack rewrote an original')
  need(archive.read('TEST-RESULTS.json')==args.classic.read_bytes() and archive.read('TEST-RESULTS-MODERN.json')==args.modern.read_bytes(),'Embedded test report differs')
  need(archive.read('ZOMBIE-SOLO-DIAGNOSIS.json')==zombie_path.read_bytes(),'Embedded Zombie diagnosis differs')
 classic,modern=summaries
 need(pack['distinctBoundedProfilePasses']==len(set(classic['passingMaps'])|set(modern['passingMaps'])),'Distinct passing map total differs')
 modern_report=json.loads(args.modern.read_text())
 classic_passed_modes={(row['filename'],run['mode'])for row in classic_report['maps']for run in row['runs']if run.get('passed')and run.get('requiredEvidenceSatisfied')}
 additional_modern_modes=[dict(filename=row['filename'],mode=run['mode'],summary=run['summaries'][-1])for row in modern_report['maps']for run in row['runs']if run.get('passed')and run.get('requiredEvidenceSatisfied')and(row['filename'],run['mode'])not in classic_passed_modes]
 sources=dict(sources);sources[str(driver_path.relative_to(ROOT))]=sha(driver_path);sources[str(Path(__file__).relative_to(ROOT))]=sha(__file__)
 sources.update(pack['sourceSha256'])
 sources['tests/inspect_zombie_solo102.py']=sha(ROOT/'tests/inspect_zombie_solo102.py')
 unverified_controls=[row['filename']for row in classic_report['maps']if not row['profilePassed']and 'Normal movement command did not move an authored co-op unit'in row.get('blocker',{}).get('detail','')]
 accepted=dict(build=102,reviewed=True,originalInputCount=28,downloadCommunityMapCount=28,downloadRegressionMapCount=len(catalog),allPreviouslyPassingSuppliedMapsPassed=True,baselineRegressionMaps=[],
  baselineModeChecks=len(baseline_modes),baselineModeRegression=baseline_mode_regressions,
  modernBaselineModeChecks=len(modern_baseline_modes),modernBaselineModeRegression=modern_baseline_mode_regressions,
  suppliedMapCount=sum(driver.supplied(item)for item in manifest),
  suppliedMapPasses=sum(driver.supplied(item)and item['filename']in classic['passingMaps']for item in manifest),
  passingMapCount=len(classic['passingMaps']),nonPassingMapCount=28-len(classic['passingMaps']),
  unverifiedAuthoredControlMaps=unverified_controls,
  controlCoverageInterpretation='A generic movement assertion does not prove an engine incompatibility when authored controls have not been demonstrated. These maps remain failed profiles without a broken-map claim.',
  additionallyPassingModernMaps=sorted(set(modern['passingMaps'])-set(classic['passingMaps'])),
  distinctPassingMapCount=len(set(classic['passingMaps'])|set(modern['passingMaps'])),
  additionalModernPassingModes=additional_modern_modes,
  profiles=summaries,modeReportsChecked=sum(x['modeReportsChecked']for x in summaries),passingProfiles=sum(x['passingModeReports']for x in summaries),
  humanViewpoints=sum(x['humanViewpoints']for x in summaries),exactReplayFrames=sum(x['exactReplayFrames']for x in summaries),
  corpusReportSha256=sha(args.classic),additionalCorpusReportSha256=sha(args.modern),reportSha256=report_hashes,
  sourceSha256=sources,inputSha256=input_hashes,binaryPath=str(binary_path),binarySha256=sha(binary_path),externalReportSha256=external,
  mapZipSha256=sha(args.map_pack),mapZipBytes=args.map_pack.stat().st_size,fullPlaythroughsClaimed=False,physicalAndroidTested=False)
 args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(accepted,indent=2)+'\n')
 print(json.dumps({k:accepted[k]for k in('reviewed','originalInputCount','passingMapCount','additionallyPassingModernMaps','passingProfiles','humanViewpoints','exactReplayFrames')},indent=2))
if __name__=='__main__':main()
