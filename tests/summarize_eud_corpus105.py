#!/usr/bin/env python3
"""Verify the completed source-bound test105 corpus and summarize its scope."""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import json

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('maps105', ROOT / 'tests/run_eud_maps105.py')
runner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runner)


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def passing(run):
    return bool(run.get('passed') and run.get('requiredEvidenceSatisfied'))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/eud-corpus-summary105.json')
    args = parser.parse_args()
    manifest = json.loads(runner.MANIFEST.read_text())
    expected_indices = {'classic': set(range(28)), 'modern': {0, 3, 10, 15, 19, 21, 22, 23, 24, 25, 26, 27}}
    sources = runner.sources()
    reports, report_refs, all_modes, baseline_modes = {}, [], set(), set()
    source_match = inputs_match = logs_match = driver_match = binary_match = True
    failures, keys, binggeul, futbol, god_tower, controls, supported_scopes = [], {}, {}, {}, {}, {}, {}
    for profile, name in [('classic', 'eud-corpus105.json'), ('modern', 'eud-corpus-modern105.json')]:
        path = ROOT / 'validation' / name
        report = json.loads(path.read_text())
        if not (report.get('complete') and report.get('testedBuild') == 105):
            raise ValueError('Incomplete or incorrectly identified corpus: ' + name)
        if {row['index'] for row in report['maps']} != expected_indices[profile]:
            raise ValueError('Unexpected original-map scope: ' + name)
        if report['timingProfile'] != profile:
            raise ValueError('Timing profile mismatch: ' + name)
        source_match &= report['sourceSha256'] == sources
        inputs_match &= all(sha(p) == digest for p, digest in report['inputSha256'].items())
        driver_match &= report['driverSha256'] == sha(ROOT / 'tests/run_eud_corpus105.py')
        binary_path = Path(report['maps'][0]['runs'][0]['command'][0])
        binary_match &= sha(binary_path) == report['binarySha256']
        receipt = json.loads(binary_path.with_suffix('.sources.json').read_text())
        binary_match &= receipt['binarySha256'] == report['binarySha256'] and receipt['sourceSha256'] == sources
        scope=report.get('supportedAuthoredControlScope',{})
        requirements=[dict(index=27,mode='authored-controls',filename=manifest[27]['filename'])] if profile=='modern' else []
        supported=[row['authoredControlValidation'] for row in report['maps'] if profile=='modern' and row['index']==27 and row.get('authoredControlValidation')]
        expected_scope=dict(status='required' if requirements else 'not-applicable',requirements=requirements,
            requiredCount=len(requirements),attemptedCount=len(supported),passedCount=sum(passing(r) for r in supported))
        if scope!=expected_scope:raise ValueError('Supported authored-control scope/counts differ: '+profile)
        supported_passed=scope['requiredCount']==scope['attemptedCount']==scope['passedCount']
        if report.get('supportedAuthoredControlsPassed')!=supported_passed:raise ValueError('Supported authored-control boolean disagrees with scoped evidence')
        supported_scopes[profile]=scope
        reports[profile] = report
        report_refs.append(dict(path=str(path.relative_to(ROOT)), sha256=sha(path), timingProfile=profile,
                                counts=report['counts'], newlyPassingMaps=report['newlyPassingMaps']))
        for item in manifest:
            if profile not in item['baselineEvidence']:
                continue
            baseline = item['baselineEvidence'][profile]
            if sha(ROOT / baseline['path']) != baseline['sha256']:
                raise ValueError('Historical baseline evidence changed')
            for mode in item['baselinePassingModes'].get(profile, []):
                baseline_modes.add((profile, item['filename'], mode))
        baseline_path = ROOT / ('validation/eud-corpus104.json' if profile == 'classic'
                                else 'validation/eud-corpus-modern104.json')
        baseline_report = json.loads(baseline_path.read_text())
        actual_baseline = {(profile, row['filename'], run['mode']) for row in baseline_report['maps']
                           for run in row['runs'] if passing(run)}
        if actual_baseline != {mode for mode in baseline_modes if mode[0] == profile}:
            raise ValueError('Manifest baseline differs from passing historical modes')
        for row in report['maps']:
            if row['sha256'] != manifest[row['index']]['sha256']:
                raise ValueError('Map identity differs from manifest')
            for run in row['runs']:
                logs_match &= sha(ROOT / run['log']) == run['logSha256']
                if run.get('stateDump'):
                    logs_match &= sha(ROOT / run['stateDump']) == run['stateDumpSha256']
                if passing(run):
                    all_modes.add((profile, row['filename'], run['mode']))
                    if any(s.get('testedBuild') != 105 or s.get('wireframeRasterFallbacks', 0) != 0
                           for s in run['summaries']):
                        raise ValueError('Passing result has wrong build or raster fallback')
            if not row['profilePassed']:
                failures.append(dict(timingProfile=profile, index=row['index'], displayName=row['displayName'],
                                     status=row['status'], blocker=row['blocker'],
                                     independentlyPassingModes=[r['mode'] for r in row['runs'] if passing(r)]))
            terminal=row.get('authoredTerminalValidation')
            terminal_summary=None
            if terminal:
                logs_match &= sha(ROOT / terminal['log']) == terminal['logSha256']
                binary_match &= terminal['binarySha256']==report['binarySha256']
                driver_match &= terminal['driverSha256']==report['driverSha256']
                inputs_match &= terminal['mapSha256']==row['sha256'] and terminal['inputBundleSha256']==report['inputBundleSha256']
                if terminal.get('stateDump'):
                    logs_match &= sha(ROOT / terminal['stateDump']) == terminal['stateDumpSha256']
                terminal_summary=dict(passed=passing(terminal),summaries=terminal['summaries'],
                    log=terminal['log'],logSha256=terminal['logSha256'],includedInGameplayProfile=False)
            for field in ('authoredControlValidation','authoredSoloControlValidation','authoredLanControlValidation'):
                control=row.get(field)
                if not control:continue
                logs_match &= sha(ROOT / control['log']) == control['logSha256']
                binary_match &= control['binarySha256']==report['binarySha256']
                driver_match &= control['driverSha256']==report['driverSha256']
                inputs_match &= control['mapSha256']==row['sha256'] and control['inputBundleSha256']==report['inputBundleSha256']
                if control.get('stateDump'):logs_match &= sha(ROOT / control['stateDump'])==control['stateDumpSha256']
                solo=field=='authoredSoloControlValidation';lan=field=='authoredLanControlValidation'
                controls.setdefault(profile,{})[str(row['index'])+(':solo' if solo else ':lan' if lan else ':multiplayer')]=dict(index=row['index'],solo=solo,oneHumanLan=lan,displayName=row['displayName'],passed=passing(control),
                    authoredRestrictionVerified=row.get('authoredSoloRestrictionVerified',False) if solo else None,
                    summaries=control['summaries'],log=control['log'],logSha256=control['logSha256'],
                    failure=control.get('failure'),failureFrame=control.get('failureFrame'),
                    placementNonprogressDiagnosticObserved='Unsupported unit placement: non-advancing collision search' in control.get('failure',''),
                    includedInHistoricalGameplayModes=False)
            if row['index'] == 19:
                keys[profile] = dict(profilePassed=row['profilePassed'],
                    modes={r['mode']: dict(passed=passing(r), requestedFrames=r['requestedFrames'],
                           summaries=r['summaries'], failureFrame=r.get('failureFrame'), log=r['log'],
                           logSha256=r['logSha256'], phaseEvidence=[line for line in (ROOT / r['log']).read_text().splitlines()
                                                                  if line.startswith('KEYPHASE ')]) for r in row['runs']})
            if row['index'] == 20:
                futbol[profile] = dict(profilePassed=row['profilePassed'],
                    modes={r['mode']: dict(passed=passing(r), requestedFrames=r['requestedFrames'],
                           summaries=r['summaries']) for r in row['runs']})
                if terminal_summary:futbol[profile]['authoredTerminalValidation']=terminal_summary
            if row['index'] in (0,3):
                god_tower.setdefault(profile,{})[row['index']]=dict(profilePassed=row['profilePassed'],status=row['status'],
                    modes={r['mode']:dict(passed=passing(r),requestedFrames=r['requestedFrames'],summaries=r['summaries']) for r in row['runs']},
                    authoredTerminalValidation=terminal_summary)
            if row['index'] == 25:
                binggeul[profile] = dict(profilePassed=row['profilePassed'],
                    modes={r['mode']: dict(passed=passing(r), requestedFrames=r['requestedFrames'],
                           summaries=r['summaries']) for r in row['runs']})
    binaries = {r['binarySha256'] for r in reports.values()}
    if len(binaries) != 1:
        raise ValueError('Timing profiles did not test the same native binary')
    missing = sorted(baseline_modes - all_modes)
    if len(baseline_modes) != 70:
        raise ValueError('Expected all 70 passing test104 modes in the baseline')
    if {p:set(rows) for p,rows in controls.items()}!={'classic':{'23:solo','23:lan','23:multiplayer'},'modern':{'23:solo','23:lan','23:multiplayer','27:multiplayer'}}:
        raise ValueError('Expected strict Bounce Classic/Modern solo/one-human-LAN/multiplayer and Random Hero Modern control companions')
    complete = all(r['complete'] for r in reports.values())
    stable = all(r['sourcesUnchangedDuringRuns'] and r['originalInputsUnchangedDuringRuns']
                 and r['diagnosticEvidenceUnchangedDuringRuns'] for r in reports.values())
    accepted = all(r['boundedAcceptancePassed'] and not r['baselineModeRegressions']
                   and not r['baselineRegressionMaps'] for r in reports.values())
    result = dict(testedBuild=105, passed=bool(complete and stable and accepted and source_match
                  and inputs_match and logs_match and driver_match and binary_match and not missing
                  and all(r['supportedAuthoredControlsPassed'] for r in reports.values())), complete=complete,
                  sourceInputsStillMatch=source_match, originalMapBytesStillMatch=inputs_match,
                  retainedLogsStillMatch=logs_match, corpusDriverStillMatches=driver_match,
                  compiledBinaryStillMatches=binary_match,
                  binarySha256=next(iter(binaries)), reports=report_refs,
                  distinctOriginalMapsChecked=len({row['sha256'] for r in reports.values() for row in r['maps']}),
                  distinctOriginalMapsWithAtLeastOnePassingBoundedProfile=len({row['sha256'] for r in reports.values()
                                                                            for row in r['maps'] if row['profilePassed']}),
                  preservedBaselinePassingModes=len(baseline_modes & all_modes), passingModes=len(all_modes),
                  humanViewpoints=sum(r['counts']['humanViewpointsChecked'] for r in reports.values()),
                  exactReplayFrames=sum(r['counts']['exactReplayFramesChecked'] for r in reports.values()),
                  allBaselineModesPreserved=not missing, missingBaselineModes=missing,
                  newlyPassingModes=[dict(timingProfile=p, filename=f, mode=m) for p, f, m in sorted(all_modes-baseline_modes)],
                  authoredControlsPassed=all(c['passed'] for rows in controls.values() for c in rows.values()),
                  supportedAuthoredControlsPassed=all(r['supportedAuthoredControlsPassed'] for r in reports.values()),
                  supportedAuthoredControlScope=supported_scopes,
                  authoredSoloRestrictionsVerified=all(c['authoredRestrictionVerified'] for rows in controls.values() for c in rows.values() if c['solo']),
                  authoredControlCompanions=controls,
                  bounceLanPlacementDiagnosticObserved=all(controls[p]['23:lan']['placementNonprogressDiagnosticObserved'] and isinstance(controls[p]['23:lan']['failureFrame'],int) for p in ('classic','modern')),
                  keys=keys, binggeul=binggeul, futbol=futbol, godTower=god_tower, retainedFailures=failures,
                  limits=[
                      'Timing-profile map sets overlap; pass counts do not represent independent map totals.',
                      'Keys solo all four directions passes independently; the original six-human D-then-W sequence remains a required failed gate.',
                      'Binggeul reaches authored defeat with idle peers; this is not a winning playthrough or proof of all phases.',
                      'God Tower 4/5 Modern now exercise the original Create Probe queue control and native movement; an earlier authored outcome can still prevent the complete duration/save profile.',
                      'Futbol input coverage selects first-to-seven through its civilian chooser and verifies movement, native burrow and the original trigger response. Its original no-opponent solo victory has separate terminal save/replay evidence; the historical duration gate remains visible.',
                      'Bounce D/A/W and Random Hero right-button controls have separate strict companions. A passing ordinary movement/save/replay mode does not establish those authored controls; failed companion results remain visible and are not counted as passing gameplay modes.',
                      'Bounce authored controls remain failed and excluded: the unchanged program reaches classic cached-footprint placement nonprogress after shrinking preplaced unit dimensions. A diagnostic replaces the hang; no new collision behavior is invented. Random Hero Modern is the sole supported authored-control companion; Classic explicitly has none.',
                      'No physical Android or two-phone test is implied.'])
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(result, indent=2, ensure_ascii=False) + '\n')
    print(json.dumps({k: result[k] for k in ['testedBuild', 'passed', 'complete', 'preservedBaselinePassingModes',
          'passingModes', 'humanViewpoints', 'exactReplayFrames', 'missingBaselineModes']}, ensure_ascii=False))
    return 0 if result['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
