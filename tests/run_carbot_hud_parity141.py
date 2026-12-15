#!/usr/bin/env python3
"""Compare actual Classic/normal-HD HUD captures with the untouched prior source release."""
from pathlib import Path
import argparse, hashlib, json, subprocess, sys, zipfile

ROOT = Path(__file__).resolve().parents[1]

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    p = argparse.ArgumentParser(description=__doc__)
    for key in ['baseline-archive', 'classic-data', 'generation', 'java-home', 'json-jar', 'output', 'extractor']:
        p.add_argument('--' + key, type=Path, required=True)
    p.add_argument('--reuse-assets', action='store_true')
    p.add_argument('--report', type=Path, default=ROOT/'validation/carbot-hud-parity141.json')
    a = p.parse_args()
    out = a.output.resolve(); out.mkdir(parents=True, exist_ok=True)
    assert not out.is_relative_to(ROOT), 'Keep retail assets outside project'
    baseline = out/'source140'
    with zipfile.ZipFile(a.baseline_archive) as archive:
        for name in archive.namelist():
            parts = Path(name).parts
            if len(parts) < 2 or '..' in parts or name.endswith('/'):
                continue
            relative = Path(*parts[1:])
            if str(relative).startswith(('app/src/main/java/', 'tests/')) or str(relative) == 'app/src/main/assets/native/ui-languages.tsv':
                target = baseline/relative; target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(archive.read(name))
    reports = {}
    runner = ROOT/'tests/run_carbot_hud141.py'
    for label, source in [('baseline', baseline), ('candidate', ROOT)]:
        report = out/(label+'.json')
        command = [sys.executable, str(runner), '--classic-data', str(a.classic_data), '--generation', str(a.generation),
                   '--java-home', str(a.java_home), '--json-jar', str(a.json_jar), '--output', str(out/label),
                   '--extractor', str(a.extractor), '--source-root', str(source), '--report', str(report)]
        if a.reuse_assets:
            command.append('--reuse-assets')
        subprocess.run(command, check=True)
        reports[label] = json.loads(report.read_text())
    captures = []
    for candidate in sorted((out/'candidate').glob('*.png')):
        original = out/'baseline'/candidate.name
        captures.append({'file': candidate.name, 'baselineSha256': digest(original), 'candidateSha256': digest(candidate)})
    passed = len(captures) == 72 and all(x['baselineSha256'] == x['candidateSha256'] for x in captures)
    result = {
        'passed': passed, 'testedBuild': 141, 'baselineRelease': '1.7.8 build 140',
        'baselineArchiveSha256': digest(a.baseline_archive),
        'comparedCaptures': len(captures), 'normalHdCaptures': 36, 'classicCaptures': 36,
        'captures': captures,
        'baselineSourceSha256': reports['baseline']['sourceSha256'],
        'candidateSourceSha256': reports['candidate']['sourceSha256'],
        'parityRunnerSha256': digest(Path(__file__)),
        'captureRunnerSha256': digest(runner),
        'captureHarnessSha256': digest(ROOT/'tests/CarbotHud141Harness.java.in'),
        'baselineReportSha256': digest(out/'baseline.json'), 'candidateReportSha256': digest(out/'candidate.json'),
        'physicalAndroidTested': False,
        'scope': 'Full production HUD drawing and hits against identical genuine imported retail assets, using the retained AWT Android adapter and FFmpeg-decoded portrait frames. All three races, compact/enlarged, 640/1040 logical widths, 1/8/12 selections. PNG bytes must match exactly. Runtime simulation state and damage colors are deterministic fixture inputs.'
    }
    a.report.write_text(json.dumps(result, indent=2)+'\n')
    assert passed, 'Classic or normal HD rendering changed'
    print('PASS: 72 byte-identical Classic and normal-HD captures')

if __name__ == '__main__':
    main()
