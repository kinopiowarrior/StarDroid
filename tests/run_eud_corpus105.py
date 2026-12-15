#!/usr/bin/env python3
"""Run all 28 original maps against one frozen native binary and retain failures."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse, datetime, hashlib, importlib.util, json, os, re, shutil, subprocess, time

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('maps105', ROOT/'tests/run_eud_maps105.py')
runner = importlib.util.module_from_spec(spec); spec.loader.exec_module(runner)

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

PLACEMENT_NONPROGRESS105 = 'Unsupported unit placement: non-advancing collision search'

def supplied(item):
    return bool(item.get('suppliedByUser') or item.get('archive'))

def retained_runs(row):
    return row['runs'] + [row[name] for name in ('authoredTerminalValidation','authoredControlValidation','authoredSoloControlValidation','authoredLanControlValidation') if row.get(name)]

def expected_profile(index, item):
    """Declared coverage, independent of whether any executed run passed."""
    controller_role = index in (7,8)
    authored_solo_rejection = index == 11
    return dict(requiredModes=['smoke','viewpoints'] if controller_role or authored_solo_rejection else ['smoke','solo','viewpoints'],
                requestedSimulationFrames=item.get('requestedSimulationFrames',6000 if supplied(item) else 1200),
                requestedViewpointFrames=1200,inputPlayerSlot=1 if controller_role else 0,
                soloScope='excluded: preserve authored human controller slot' if controller_role else
                ('excluded: original trigger448 expressly prohibits single play' if authored_solo_rejection else 'other human slots closed'),
                fullPlaythrough=False)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data',type=Path,required=True)
    parser.add_argument('--maps',type=Path,required=True)
    parser.add_argument('--exe',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--jobs',type=int,choices=(1,2,3,4),default=4)
    parser.add_argument('--timeout',type=int,default=1500)
    parser.add_argument('--timing-profile',choices=runner.TIMING_PROFILES,default='classic')
    parser.add_argument('--provider-rate',type=int,choices=(8,10,12,14,16,20,24),default=24)
    parser.add_argument('--only',action='append',default=[],help='Explicit original filenames; omitted means all28')
    parser.add_argument('--run-index',type=int,action='append',default=[],help='Execute only these original indices while retaining the complete selected input bundle; writes a partial batch receipt')
    parser.add_argument('--run-mode',choices=('smoke','solo','viewpoints','authored-controls','authored-controls-solo','authored-controls-lan'),action='append',default=[],help='Execute only these modes as a partial batch; non-smoke batches require an already verified smoke result')
    parser.add_argument('--reuse-only',action='store_true',help='Aggregate only already verified complete native results; never launch a native process')
    parser.add_argument('--docs',type=Path,default=ROOT/'docs/EUD_CORPUS_RESULTS105.md')
    parser.add_argument('--report',type=Path,default=ROOT/'validation/eud-corpus105.json')
    args = parser.parse_args()
    out = args.output.resolve(); out.mkdir(parents=True,exist_ok=True)
    args.exe = args.exe.resolve(); args.data = args.data.resolve(); args.maps = args.maps.resolve()
    manifest = json.loads(runner.MANIFEST.read_text())
    speed_receipt_path = ROOT/'validation/eud-speed-guards98.json'
    speed_receipt_bytes = speed_receipt_path.read_bytes() if speed_receipt_path.exists() else None
    speed_receipt = json.loads(speed_receipt_bytes) if speed_receipt_bytes else {}
    speed_receipt_sha = hashlib.sha256(speed_receipt_bytes).hexdigest() if speed_receipt_bytes else None
    speed_cases = {case['mapSha256']:case for case in speed_receipt.get('cases',[])}
    if len(manifest) != 28: raise ValueError('Manifest must cover all 28 originals')
    missing=set(args.only)-{item['filename'] for item in manifest}
    if missing: raise ValueError('Unknown original filenames: '+str(sorted(missing)))
    selected=[(i,item) for i,item in enumerate(manifest) if not args.only or item['filename'] in args.only]
    if not selected: raise ValueError('No original maps selected')
    selected_indices={i for i,_ in selected}
    if set(args.run_index)-selected_indices:raise ValueError('Batch index outside selected matrix')
    if (args.run_index or args.run_mode) and args.reuse_only:raise ValueError('Choose a partial execution batch or complete reuse-only aggregation')
    before = runner.sources(); binary = sha(args.exe)
    receipt = json.loads(args.exe.with_suffix('.sources.json').read_text())
    if receipt['sourceSha256'] != before or receipt['binarySha256'] != binary:
        raise ValueError('Native binary does not match the complete current source receipt')
    driver_hash = sha(__file__)
    inputs = {str((args.maps/item['filename']).resolve()):item['sha256'] for _,item in selected}
    inputs.update({str((args.data/name).resolve()):sha(args.data/name) for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')})
    if not all(sha(path)==value for path,value in inputs.items()): raise ValueError('Original input hash differs')
    input_bundle_sha = hashlib.sha256(json.dumps(inputs,sort_keys=True,separators=(',',':')).encode()).hexdigest()
    start = dict(build=105,testedBuild=105,timingProfile=args.timing_profile,timingProfileId=runner.TIMING_PROFILES[args.timing_profile],providerTurnsPerSecond=args.provider_rate,
                 selectedOriginalFilenames=[item['filename'] for _,item in selected],manifestOriginalMapCount=len(manifest),startedUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                 binarySha256=binary,sourceSha256=before,inputSha256=inputs,driverSha256=driver_hash,
                 inputBundleSha256=input_bundle_sha,speedDiagnosisReceiptSha256=speed_receipt_sha,
                 parallelMapProcesses=args.jobs)
    start['runIndices']=args.run_index
    start['runModes']=args.run_mode
    start['reuseOnly']=args.reuse_only
    invocation=datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%S%fZ')
    start['invocationId']=invocation
    encoded=json.dumps(start,indent=2)+'\n'
    (out/'start.json').write_text(encoded)
    (out/('invocation-'+invocation+'.json')).write_text(encoded)

    def evidence(item, mode, summaries, frames):
        summary = summaries[-1] if summaries else {}
        if summary.get('testedBuild')!=105 or summary.get('wireframeRasterFallbacks',0)!=0: return False
        if summary.get('timingProfile')!=runner.TIMING_PROFILES[args.timing_profile] or summary.get('providerTurnsPerSecond')!=args.provider_rate: return False
        if mode in ('authored-controls','authored-controls-solo','authored-controls-lan'):
            solo=mode=='authored-controls-solo';lan=mode=='authored-controls-lan'
            common=bool(summary.get('authoredControlValidation') and summary.get('authoredControlsPassed')
                and summary.get('frames')==1600 and summary.get('outcome')==0
                and summary.get('saveFrame')==1000 and summary.get('saveContinuationFrame')==1480
                and summary.get('saveContinuationVerified') and summary.get('replayVerified') and summary.get('replayFrames')==1600
                and summary.get('solo')==solo and summary.get('oneHumanLan')==lan and summary.get('sameInputRepeatVerified') and summary.get('viewpointFrames')==1200
                and (summary.get('humanViewpoints')==1 if solo or lan else summary.get('viewpointIndependent') and summary.get('humanViewpoints',0)>1))
            if item.get('id')=='yzq5jHGx':
                phases=summary.get('bouncePhases',[])
                return common and [p.get('key') for p in phases]==['D','A','W'] and all(all(p.get(k) for k in ('held','released','authoredInputDecoded','moved','causalDirectionalDifference')) for p in phases)
            return common and all(summary.get(k) for k in ('randomPointerHeld','randomPointerReleased','randomAuthoredQueueObserved','randomNativeSelectionObserved','randomNativeMoveTargetObserved','randomAuthoredInputDecodedObserved','randomAuthoredInputReleasedObserved','randomAuthoredCausalDifference'))
        if mode == 'futbol-terminal':
            return bool(summary.get('terminalValidation') and summary.get('authoredEarlyVictory')
                        and summary.get('opposingTeamUnits')==0 and summary.get('ownTeamUnits',0)>0
                        and summary.get('gateTriggerIndex')==387 and summary.get('victoryTriggerIndex')==452
                        and summary.get('gateFrame')==49 and summary.get('victorySwitchFrame')==51
                        and summary.get('frames')==51 and summary.get('outcome')==1
                        and summary.get('victoryState')==3 and summary.get('replayVictoryState')==3
                        and summary.get('saveFrame')==20 and summary.get('saveContinuationFrame')==51
                        and summary.get('saveContinuationVerified') and summary.get('replayVerified')
                        and summary.get('replayFrames')==51)
        if mode == 'god-terminal':
            expected_node=0x19bde2b4 if item['filename']=='God Tower Defense.scx' else 0x19b2488c
            return bool(summary.get('terminalValidation') and summary.get('authoredSinglePlayerDefeat')
                        and summary.get('pylons')==1 and summary.get('roundGas')==0
                        and summary.get('terminalNode')==expected_node and summary.get('defeatCounter202')==200
                        and summary.get('frames')==2 and summary.get('outcome')==2
                        and summary.get('victoryState')==2 and summary.get('replayVictoryState')==2
                        and summary.get('saveFrame')==1 and summary.get('saveContinuationFrame')==2
                        and summary.get('saveContinuationVerified') and summary.get('replayVerified')
                        and summary.get('replayFrames')==2)
        if mode == 'viewpoints':
            return bool(summary.get('viewpointIndependent') and summary.get('humanViewpoints',0)>1
                        and summary.get('viewpointFrames',0)>=1200)
        if item.get('id')=='Hsrtb36z' and not all(summary.get(k) for k in ('futbolModeVerified','futbolStarted','futbolBurrowObserved','futbolBurrowCounterReset','futbolBurrowReleased')):return False
        if item['filename'] in ('God Tower Defense.scx','갓타워디펜스5V0.10.scx') and not all(summary.get(k) for k in ('godTowerBonusVerified','godTowerProbeCreated','godTowerQueueConsumed')):return False
        activity = summary.get('ordinaryGameplayMoveVerified') or (item.get('id')=='rB64dT6R' and summary.get('authoredKeyMovementVerified') and summary.get('authoredKeyCommands')==8 and summary.get('authoredKeyDirections')==4) or (item['filename']=='Potatos Defense EUD.scx'
                   and summary.get('authoredDifficultyMoveIssued') and summary.get('createdEnemyUnitsAfterStartup',0)>0)
        reached = summary.get('frames',0)>=frames or (summary.get('outcome',0)!=0 and summary.get('frames',0)>=720)
        return bool(activity and reached and summary.get('saveContinuationVerified') and summary.get('replayVerified')
                    and summary.get('replayFrames')==summary.get('frames'))

    def run(index, item, mode, frames):
        # A parent build coordinator can stop scheduling after active processes
        # finish by creating OUTPUT/STOP. Completed logs remain diagnostic data;
        # an interrupted matrix never emits a complete corpus report.
        if (out/'STOP').exists():
            raise RuntimeError('Corpus scheduling stopped by OUTPUT/STOP; no complete report produced')
        name = 'map%d-%s' % (index,mode); log = out/(name+'.log'); resultfile = out/(name+'.json')
        command = [str(args.exe),str(args.data),str(args.maps/item['filename']),mode,str(frames),'-1',str(runner.TIMING_PROFILES[args.timing_profile]),str(args.provider_rate)]
        if resultfile.exists() and log.exists():
            old = json.loads(resultfile.read_text())
            if (old.get('command')==command and old.get('binarySha256')==binary and old.get('mapSha256')==item['sha256']
                    and old.get('logSha256')==sha(log) and old.get('driverSha256')==driver_hash
                    and old.get('inputBundleSha256')==input_bundle_sha and old.get('originalMapUnchangedDuringRun') and old.get('binaryUnchangedDuringRun')):
                print(name,'reusing completed verified result',flush=True); return old
        if args.reuse_only:raise ValueError('Missing or changed verified native result: '+name)
        if args.run_mode and mode not in args.run_mode and not (mode.endswith('-terminal') and 'solo' in args.run_mode):raise ValueError('A verified smoke result is required before this mode batch: '+name)
        cwd = out/(name+'-cwd'); cwd.mkdir(exist_ok=True)
        state_dump = out/(name+'-state.txt')
        if state_dump.exists(): state_dump.unlink()
        env = dict(os.environ,STARDROID_EUD_DUMP96=str(out/name),STARDROID_EUD_DUMP_SUCCESS96='1')
        started = time.monotonic()
        print(name,'START',item['displayName'],flush=True)
        with log.open('w') as output:
            try: code = subprocess.run(command,cwd=cwd,env=env,stdout=output,stderr=subprocess.STDOUT,timeout=args.timeout).returncode
            except subprocess.TimeoutExpired: code=-1; output.write('\nTIMEOUT\n')
        text = log.read_text(errors='replace')
        summaries = [json.loads(line[7:]) for line in text.splitlines() if line.startswith('RESULT ')]
        process_passed = code==0 and bool(summaries) and '\nPASS ' in text
        row = dict(mode=mode,requestedFrames=frames,command=command,exitCode=code,passed=process_passed,
                   requiredEvidenceSatisfied=evidence(item,mode,summaries,frames),includedInGameplayProfile=mode in ('smoke','solo','viewpoints'),
                   seconds=round(time.monotonic()-started,3),log=str(log),logSha256=sha(log),summaries=summaries,
                   binarySha256=binary,mapSha256=item['sha256'],driverSha256=driver_hash)
        row['inputBundleSha256']=input_bundle_sha
        row['originalMapUnchangedDuringRun']=sha(args.maps/item['filename'])==item['sha256']
        row['binaryUnchangedDuringRun']=sha(args.exe)==binary
        if not process_passed:
            row['failure']=text[-7000:]
            if state_dump.exists():
                match = re.match(r'frame ([0-9a-f]+) ',state_dump.read_text(errors='replace'))
                if match: row['failureFrame']=int(match[1],16)
                row['stateDump']=str(state_dump);row['stateDumpSha256']=sha(state_dump)
        resultfile.write_text(json.dumps(row,indent=2)+'\n')
        print(name,'PASS' if process_passed and row['requiredEvidenceSatisfied'] else 'FAIL',row['seconds'],flush=True)
        return row

    def test_map(index_item):
        index,item=index_item; profile=expected_profile(index,item)
        frames=profile['requestedSimulationFrames'];modes=profile['requiredModes']
        runs = [run(index,item,'smoke',frames)]
        # Keys' retained D-then-W sequence can collide with an idle human
        # peer. Solo is an independent authored mode, not evidence that the
        # obstructed multiplayer sequence passed; keep every required gate.
        if runs[0]['passed'] or item.get('id')=='rB64dT6R':
            for mode in modes[1:]:
                if not args.run_mode or mode in args.run_mode:runs.append(run(index,item,mode,1200 if mode=='viewpoints' else frames))
        profile_passed = len(runs)==len(modes) and all(row['passed'] and row['requiredEvidenceSatisfied'] for row in runs)
        first_failed = next((row for row in runs if not row['passed'] or not row['requiredEvidenceSatisfied']),None)
        status = 'bounded gameplay profile passed' if profile_passed else (
            'blocked during startup' if not runs[0]['passed'] and runs[0].get('failureFrame',100100100)<=2
            else ('runtime blocked' if not runs[0]['passed'] else 'gameplay profile failed'))
        row = dict(index=index,filename=item['filename'],displayName=item['displayName'],sha256=item['sha256'],size=item['size'],
                   origin='existing caller upload' if supplied(item) else 'internet community original',
                   sourceUrl=item.get('sourceUrl'),bundled=False,separateDownload=True,profilePassed=profile_passed,status=status,
                   profile=profile,runs=runs,timingProfile=args.timing_profile,timingProfileId=runner.TIMING_PROFILES[args.timing_profile],providerTurnsPerSecond=args.provider_rate)
        if first_failed:
            errors = [line for line in first_failed.get('failure','').splitlines() if line.startswith('FAIL:')]
            row['blocker']=dict(kind='runtime incompatibility' if not first_failed['passed'] else 'insufficient gameplay evidence',
                                detail=errors[-1] if errors else first_failed.get('failure','Required gameplay evidence was not satisfied.')[-1200:])
            if ('Normal movement command did not move an authored co-op unit' in row['blocker']['detail']
                    or 'Original D/W/A/S triggers did not move civilian toward authored targets in all four directions' in row['blocker']['detail']):
                row['blocker']['kind']='authored controls not demonstrated in this input sequence'
            speed_case = speed_cases.get(item['sha256'])
            if (speed_receipt.get('analysisVerified') and speed_case and first_failed.get('failureFrame')==2
                    and 'unsupported memory read at 0x00000000' in row['blocker']['detail']
                    and speed_case['literalNull']['trigger'] in row['blocker']['detail']):
                row['blocker'].update(kind='timing representation rejected by authored startup check',
                                      diagnosis=speed_case['classification'],
                                      evidence='docs/EUD_SPEED_GUARDS98.md',
                                      receipt=str(speed_receipt_path.relative_to(ROOT)),
                                      receiptSha256=speed_receipt_sha,
                                      diagnosticScope='A separately instrumented trace identifies the branch; this final run independently reaches the same original guard.')
        for key in ('archive','archiveSha256','sourceRepository','repositoryTreeSha','repositoryPath','gitBlobSha','acquiredUtc'):
            if key in item: row[key]=item[key]
        if index==20 and args.timing_profile=='classic' and (not args.run_mode or 'solo' in args.run_mode):
            terminal=run(index,item,'futbol-terminal',200)
            row['authoredTerminalValidation']=terminal
            if (terminal['passed'] and terminal['requiredEvidenceSatisfied'] and first_failed
                    and first_failed['mode']=='solo' and all(r['passed'] and r['requiredEvidenceSatisfied'] for r in runs if r['mode']!='solo')):
                row['status']='authored early victory with no opposing team'
                row['blocker']=dict(kind='historical duration gate differs from authored terminal behavior',
                    detail='Closed-slot solo reaches original no-opponent Victory at frame51; the retained 1,600-frame gameplay gate remains failed. Separate terminal save/replay validation passed.')
        if index in (0,3) and args.timing_profile=='modern' and (not args.run_mode or 'solo' in args.run_mode):
            terminal=run(index,item,'god-terminal',10)
            row['authoredTerminalValidation']=terminal
            if (terminal['passed'] and terminal['requiredEvidenceSatisfied'] and first_failed
                    and first_failed['mode']=='solo' and all(r['passed'] and r['requiredEvidenceSatisfied'] for r in runs if r['mode']!='solo')):
                row['status']='authored single-player defeat with one Pylon'
                row['blocker']=dict(kind='historical duration gate differs from authored terminal behavior',
                    detail='Closed-slot solo satisfies the original exactly-one-Pylon/early-round Defeat at frame2; the retained gameplay gate remains failed. Executed node, counter202, saved continuation and exact replay are separately verified.')
        if (index==23 or (index==27 and args.timing_profile=='modern')) and (not args.run_mode or 'authored-controls' in args.run_mode):
            control=run(index,item,'authored-controls',1600)
            row['authoredControlValidation']=control
            row['authoredControlsPassed']=bool(control['passed'] and control['requiredEvidenceSatisfied'])
            row['authoredControlStatus']='original controls and continuity verified' if row['authoredControlsPassed'] else 'original controls remain unverified; strict companion failed'
        if index==23 and (not args.run_mode or 'authored-controls-solo' in args.run_mode):
            control=run(index,item,'authored-controls-solo',1600)
            row['authoredSoloControlValidation']=control
            row['authoredSoloControlsPassed']=bool(control['passed'] and control['requiredEvidenceSatisfied'])
            summary=control['summaries'][-1] if control['summaries'] else {}
            row['authoredSoloRestrictionVerified']=bool(summary.get('authoredSoloRoundBanVerified') and summary.get('authoredSoloBanFrame')==425 and summary.get('authoredSoloBanExecutionFrame')==424 and summary.get('authoredSoloBanSessionWord')==0x01010100 and summary.get('authoredSoloBanVotes')==1)
            if row['authoredSoloRestrictionVerified']:row['authoredSoloControlStatus']='original round-ban rule removes the sole-player gameplay marker; no ball-control pass'
        if index==23 and (not args.run_mode or 'authored-controls-lan' in args.run_mode):
            control=run(index,item,'authored-controls-lan',1600)
            row['authoredLanControlValidation']=control
            row['authoredLanControlsPassed']=bool(control['passed'] and control['requiredEvidenceSatisfied'])
        if index==23:
            placement_runs=[r for r in retained_runs(row) if PLACEMENT_NONPROGRESS105 in r.get('failure','')]
            if placement_runs:
                row['placementNonprogressDiagnostic']=dict(message=PLACEMENT_NONPROGRESS105,
                    observedModes=[dict(mode=r['mode'],frame=r.get('failureFrame')) for r in placement_runs],
                    geometryChanged=False,authoredControlsVerified=False)
                if first_failed and PLACEMENT_NONPROGRESS105 in first_failed.get('failure',''):
                    row['status']='classic placement nonprogress diagnosed'
                    row['blocker']['kind']='classic preplaced-unit dimension limitation'
                for field,status_field in [('authoredControlValidation','authoredControlStatus'),('authoredSoloControlValidation','authoredSoloControlStatus'),('authoredLanControlValidation','authoredLanControlStatus')]:
                    if row.get(field) and PLACEMENT_NONPROGRESS105 in row[field].get('failure',''):
                        row[status_field]='classic placement nonprogress diagnosed before authored controls; strict companion failed'
            row['authoredControlSupportScope']='excluded: classic preplaced-unit dimension nonprogress'
            row['authoredControlExclusion']=dict(kind='classic placement limitation',
                detail='Original raw DAT dimensions shrink after preplaced-unit spatial insertion. Retail placement and the native implementation can reach a zero-progress collision skip; a precise diagnostic replaces the hang without changing geometry.',
                reference='https://staredit.net/sc1db/file/4041/',
                includedInSupportedAuthoredControls=False)
        elif index==27 and args.timing_profile=='modern':row['authoredControlSupportScope']='supported: original synchronized right-button event'
        return row

    # Prioritize the changed startup paths, then the caller maps, then remaining originals.
    order = [23,27,19,21,0,3,25,26,24]+[i for i in range(len(manifest)) if i not in (23,27,19,21,0,3,25,26,24)]
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        chosen=set(args.run_index) if args.run_index else {i for i,_ in selected}
        rows = sorted(pool.map(test_map,[(i,manifest[i]) for i in order if i in chosen]),key=lambda row:row['index'])
    stable = before==runner.sources() and binary==sha(args.exe) and driver_hash==sha(__file__)
    unchanged = all(sha(path)==value for path,value in inputs.items()) and all(run.get('originalMapUnchangedDuringRun') and run.get('binaryUnchangedDuringRun') for row in rows for run in retained_runs(row))
    diagnosis_stable = (sha(speed_receipt_path) if speed_receipt_path.exists() else None)==speed_receipt_sha
    if args.run_index or args.run_mode:
        partial=dict(start,complete=False,batchComplete=True,processingSucceeded=stable and unchanged and diagnosis_stable,completedUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourcesUnchangedDuringRuns=stable,originalInputsUnchangedDuringRuns=unchanged,diagnosticEvidenceUnchangedDuringRuns=diagnosis_stable,maps=rows)
        path=out/('batch-'+invocation+'.json');path.write_text(json.dumps(partial,indent=2,ensure_ascii=False)+'\n')
        print(json.dumps(dict(batchReceipt=str(path),batchComplete=True,processingSucceeded=partial['processingSucceeded'],mapIndices=[r['index']for r in rows]),ensure_ascii=False),flush=True)
        return 0 if partial['processingSucceeded'] else 1
    portable = ROOT/'validation'/args.report.stem; portable.mkdir(exist_ok=True)
    for row in rows:
        for run in retained_runs(row):
            original = Path(run['log']); target = portable/original.name
            if sha(original)!=run['logSha256']: raise ValueError('Run log changed: '+str(original))
            shutil.copy2(original,target); run['log']=str(target.relative_to(ROOT))
            if run.get('stateDump'):
                original = Path(run['stateDump']);target = portable/original.name
                if sha(original)!=run['stateDumpSha256']: raise ValueError('Failure dump changed')
                shutil.copy2(original,target);run['stateDump']=str(target.relative_to(ROOT))
    passing = [row for row in rows if row['profilePassed']]
    runs = [run for row in rows for run in row['runs']]
    valid = [run for run in runs if run['passed'] and run['requiredEvidenceSatisfied']]
    terminals=[row['authoredTerminalValidation'] for row in rows if row.get('authoredTerminalValidation')]
    terminal_accepted=all(r['passed'] and r['requiredEvidenceSatisfied'] for r in terminals)
    controls=[row[name] for row in rows for name in ('authoredControlValidation','authoredSoloControlValidation','authoredLanControlValidation') if row.get(name)]
    controls_passed=all(r['passed'] and r['requiredEvidenceSatisfied'] for r in controls)
    # Bounce's original raw DAT shrink produces the classic cached-footprint
    # nonprogress case. Keep all three strict attempts visible, but do not
    # invent collision behavior or count them as supported authored controls.
    supported_requirements=[dict(index=27,mode='authored-controls',filename=manifest[27]['filename'])] if args.timing_profile=='modern' and any(i==27 for i,_ in selected) else []
    supported_controls=[row['authoredControlValidation'] for row in rows if row['index']==27 and args.timing_profile=='modern' and row.get('authoredControlValidation')]
    supported_scope=dict(status='required' if supported_requirements else 'not-applicable',requirements=supported_requirements,
        requiredCount=len(supported_requirements),attemptedCount=len(supported_controls),
        passedCount=sum(r['passed'] and r['requiredEvidenceSatisfied'] for r in supported_controls))
    supported_passed=supported_scope['attemptedCount']==supported_scope['requiredCount']==supported_scope['passedCount']
    counts = dict(totalOriginalMapFiles=len(selected),existingCallerMaps=sum(supplied(item) for _,item in selected),internetMapFiles=sum(not supplied(item) for _,item in selected),
                  boundedGameplayProfilePasses=len(passing),existingCallerProfilePasses=sum(supplied(manifest[row['index']]) for row in passing),
                  internetProfilePasses=sum(not supplied(manifest[row['index']]) for row in passing),
                  startupBlockedMaps=sum(row['status']=='blocked during startup' for row in rows),
                  runtimeBlockedMaps=sum(row['status']=='runtime blocked' for row in rows),
                  classicPlacementNonprogressMaps=sum(row['status']=='classic placement nonprogress diagnosed' for row in rows),
                  additionalProfileFailureMaps=sum(row['status']=='gameplay profile failed' for row in rows),
                  authoredEarlyTerminalMaps=sum(row['status'] in ('authored early victory with no opposing team','authored single-player defeat with one Pylon') for row in rows),
                  terminalRunsAttempted=len(terminals),terminalRunsPassed=sum(r['passed'] and r['requiredEvidenceSatisfied'] for r in terminals),
                  terminalReplayFrames=sum(s.get('replayFrames',0) for r in terminals if r['passed'] and r['requiredEvidenceSatisfied'] for s in r['summaries']),
                  authoredControlRunsAttempted=len(controls),authoredControlRunsPassed=sum(r['passed'] and r['requiredEvidenceSatisfied'] for r in controls),
                  processRunsAttempted=len(runs),processRunsPassed=sum(run['passed'] for run in runs),
                  profileRunsPassed=len(valid),humanViewpointsChecked=sum(s.get('humanViewpoints',0) for run in valid for s in run['summaries']),
                  exactReplayFramesChecked=sum(s.get('replayFrames',0) for run in valid for s in run['summaries']))
    baseline = {item['filename'] for _,item in selected if item['baselineProfiles'].get(args.timing_profile,False)}
    passed_names = {row['filename'] for row in passing}
    current_runs = {(row['filename'],run['mode']):run for row in rows for run in row['runs']}
    baseline_mode_regressions = []
    for _,item in selected:
        for mode in item['baselinePassingModes'].get(args.timing_profile,[]):
            run=current_runs.get((item['filename'],mode),{})
            if not (run.get('passed') and run.get('requiredEvidenceSatisfied')):
                baseline_mode_regressions.append(dict(filename=item['filename'],mode=mode))
    limits = ['Original map bytes and compiled payloads are unchanged; maps are provided separately from APK/source.',
              'Passing profiles require actual normal movement, original D/W/A/S-key movement or Potato authored EASY selection/waves, native save continuation and exact every-frame replay parity.',
              'Other human peers are idle. Larva and Maze preserve authored controller slots; Survive prohibits single play. These three have no solo gameplay claim.',
              'Bounce remains excluded from supported authored controls: its original raw DAT shrink can leave preplaced spatial footprints inconsistent and cause classic placement nonprogress. All strict control attempts remain visible failures; no replacement geometry behavior is invented.',
              'Supported authored-control scope is explicit: Random Hero Modern occupied multiplayer only. Classic has no applicable supported authored-control companion.',
              'Bounded initial gameplay, not completed wins, all map phases, every custom card, physical Android play or two-phone transport.']
    report = dict(start,completedUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),complete=True,
                  passed=stable and unchanged and diagnosis_stable and len(passing)==len(selected),
                  allMapsPassed=stable and unchanged and diagnosis_stable and len(passing)==len(selected),
                  boundedAcceptancePassed=stable and unchanged and diagnosis_stable and terminal_accepted and baseline.issubset(passed_names) and not baseline_mode_regressions,
                  authoredControlsPassed=controls_passed,
                  authoredSoloRestrictionsVerified=all(row.get('authoredSoloRestrictionVerified',False) for row in rows if row.get('authoredSoloControlValidation')),
                  supportedAuthoredControlsPassed=supported_passed,supportedAuthoredControlScope=supported_scope,
                  sourcesUnchangedDuringRuns=stable,originalInputsUnchangedDuringRuns=unchanged,
                  diagnosticEvidenceUnchangedDuringRuns=diagnosis_stable,
                  counts=counts,baselineModeRegressions=baseline_mode_regressions,baselineRegressionMaps=sorted(baseline-passed_names),
                  newlyPassingMaps=sorted(passed_names-baseline),
                  manifest=dict(path=str(runner.MANIFEST.relative_to(ROOT)),sha256=sha(runner.MANIFEST)),maps=rows,limits=limits)
    args.report.parent.mkdir(parents=True,exist_ok=True); args.report.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    lines = [f'# Original EUD map results — test105 ({args.timing_profile})','',f'{len(passing)} of {len(selected)} unchanged original maps passed bounded gameplay profiles.',
             f'Explicit timing profile: {args.timing_profile}; nominal provider rate: {args.provider_rate}.',
             'These are initial gameplay, save and replay checks, not completed winning playthroughs.','',
             '| Original map | Result | Detail |','|---|---|---|']
    for row in rows:
        if row['profilePassed']:
            summary={run['mode']:run['summaries'][-1] for run in row['runs']}
            detail='MP '+str(summary['smoke']['frames'])+' frames'
            detail+=(', solo '+str(summary['solo']['frames'])+' frames') if 'solo' in summary else '; multiplayer only'
            detail+=', '+str(summary['viewpoints']['humanViewpoints'])+' viewpoints × '+str(summary['viewpoints']['viewpointFrames'])+' frames'
        else:
            detail=(row['blocker']['kind'] if row['blocker'].get('diagnosis') else row['blocker']['detail']).replace('|','/').replace('\n',' ')
            valid_modes=[run['mode'] for run in row['runs'] if run['passed'] and run['requiredEvidenceSatisfied']]
            if valid_modes: detail+='; independently passing modes: '+', '.join(valid_modes)
        if row.get('authoredControlValidation'):detail+='; authored controls: '+row['authoredControlStatus']
        if row.get('authoredSoloControlValidation'):detail+='; solo authored controls: '+('verified' if row['authoredSoloControlsPassed'] else row.get('authoredSoloControlStatus','strict companion failed'))
        if row.get('authoredLanControlValidation'):detail+='; one-human LAN authored controls: '+('verified' if row['authoredLanControlsPassed'] else row.get('authoredLanControlStatus','strict companion failed'))
        lines.append('| '+row['displayName']+' | '+row['status']+' | '+detail+' |')
    lines+=['',*limits,'',f'Full evidence: [complete corpus](../validation/{args.report.name}).',
            'Earlier tower/wall timing guards are recorded in [test98 timing diagnosis](EUD_SPEED_GUARDS98.md).',
            'The separate map ZIP includes every original, readable filenames, source links, author credits and exact file hashes.']
    args.docs.write_text('\n'.join(lines)+'\n')
    print(json.dumps(dict(counts,baselineRegressionMaps=report['baselineRegressionMaps'],newlyPassingMaps=report['newlyPassingMaps'],
                          boundedAcceptancePassed=report['boundedAcceptancePassed']),ensure_ascii=False),flush=True)
    return 0 if report['boundedAcceptancePassed'] else 1

if __name__ == '__main__':
    raise SystemExit(main())
