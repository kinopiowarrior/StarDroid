#!/usr/bin/env python3
"""Execute exact production authored pointer dispatch with recorded JNI boundaries."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
from run_map_details92 import method, extract_method

ROOT = Path(__file__).resolve().parents[1]
SURFACE = ROOT / 'app/src/main/java/org/openbw/androidtest/NativeSurface.java'
TEMPLATE = ROOT / 'tests/PointerDispatch173Harness.java.in'

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def generated(source):
    names = ['activateCardCommand105', 'activateDesktopHud']
    methods = '\n\n'.join(method(source, name) for name in names)
    touch_start = list(re.finditer(r'else if \(h\.fields != null\) \{', source))
    if len(touch_start) != 1:
        raise RuntimeError('Expected one actual touch-command branch')
    touch = extract_method(source, touch_start[0])
    touch = touch[touch.index('{'):]
    return TEMPLATE.read_text().replace('/* PRODUCTION_METHODS */', methods).replace(
        '/* PRODUCTION_TOUCH_BLOCK */', touch)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--baseline-surface', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/pointer-dispatch173.json')
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    tracked = [SURFACE, TEMPLATE, Path(__file__).resolve(), ROOT / 'tests/run_map_details92.py']
    before = {str(path.relative_to(ROOT)): sha(path) for path in tracked}
    baseline_hash = sha(args.baseline_surface)
    source, baseline = SURFACE.read_text(), args.baseline_surface.read_text()
    unchanged_names = ['handleDesktopKey', 'desktopGridCommand', 'replayMapHotkey105', 'activateDesktopHud']
    untouched = {name: method(source, name) == method(baseline, name) for name in unchanged_names}
    if not all(untouched.values()):
        raise RuntimeError('Pointer-only fix unexpectedly changed keyboard/desktop caller methods')
    steps, summaries = [], {}
    for label, code in [('baseline', baseline), ('candidate', source)]:
        folder = out / label
        folder.mkdir(exist_ok=True)
        java = folder / 'PointerDispatch173Harness.java'
        java.write_text(generated(code))
        classes = folder / 'classes'
        classes.mkdir(exist_ok=True)
        compile_result = subprocess.run([str(args.java_home / 'bin/javac'), '--release', '8',
            '-encoding', 'UTF-8', '-d', str(classes), str(java)], capture_output=True, text=True, timeout=60)
        log = folder / 'compile.log'
        log.write_text(compile_result.stdout + compile_result.stderr)
        steps.append(dict(name=label + '-compile', exitCode=compile_result.returncode, logSha256=sha(log)))
        if compile_result.returncode:
            print(log.read_text(), end='')
            break
        result = subprocess.run([str(args.java_home / 'bin/java'), '-cp', str(classes),
            'org.openbw.androidtest.PointerDispatch173Harness'], capture_output=True, text=True, timeout=60)
        log = folder / 'test.log'
        log.write_text(result.stdout + result.stderr)
        steps.append(dict(name=label + '-run', exitCode=result.returncode, logSha256=sha(log),
                          generatedHarnessSha256=sha(java)))
        print(label + ': ' + log.read_text(), end='')
        if label == 'baseline':
            summaries[label] = {'reproducedWrongPageClick': result.returncode != 0 and
                'expected=[35:6:12031:0:0] actual=[2:109:0:0:0]' in log.read_text()}
        else:
            lines = [line[7:] for line in result.stdout.splitlines() if line.startswith('RESULT ')]
            summaries[label] = json.loads(lines[-1]) if lines else {'passed': False}
    stable = before == {name: sha(ROOT / name) for name in before}
    baseline_stable = sha(args.baseline_surface) == baseline_hash
    passed = (len(steps) == 4 and steps[0]['exitCode'] == steps[2]['exitCode'] == steps[3]['exitCode'] == 0
        and summaries.get('baseline', {}).get('reproducedWrongPageClick', False)
        and summaries.get('candidate', {}).get('passed', False) and stable and baseline_stable)
    report = dict(passed=passed, testedVersion='1.8.30', sourceSha256=before,
        sourcesUnchangedDuringRun=stable, baselineUnchanged=baseline_stable,
        baselineSurfaceSha256=baseline_hash, unchangedMethods=untouched, results=summaries, steps=steps,
        toolsSha256={name: sha(args.java_home / 'bin' / name) for name in ['java', 'javac']},
        physicalAndroidTested=False,
        scope='Verbatim production dispatch helper, desktop HUD method and touch command branch compiled with recording JNI/HUD boundaries. Baseline must reproduce wrong M dispatch; candidate uses exact row and token for authored clicks.',
        limitations=['Does not execute Android event delivery, visual rendering, or C++ command processing.',
            'Stale token forwarding is verified here; native token rejection and actual Poker D page/purchase execution require the separate native probe.'])
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    return 0 if passed else 1

if __name__ == '__main__':
    raise SystemExit(main())
