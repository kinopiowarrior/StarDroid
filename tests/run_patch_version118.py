#!/usr/bin/env python3
"""Test production patch detection/UI lifetime and independently identified MPQ data.

Private game data are explicit inputs, never bundled in the source distribution.
The small MPQ extractor is freshly built from the selected engine headers.
"""
from pathlib import Path
import argparse, datetime, hashlib, json, re, shutil, subprocess
from run_cjk_ui116 import method

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'app/src/main/java/org/openbw/androidtest'
def sha(path):
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for data in iter(lambda: stream.read(1024 * 1024), b''): digest.update(data)
    return digest.hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--supplied', type=Path, required=True)
    parser.add_argument('--reference', type=Path, required=True)
    parser.add_argument('--reference-readme', type=Path, required=True)
    parser.add_argument('--native-engine', type=Path, default=ROOT / 'native-engine')
    parser.add_argument('--compiler', type=Path, default=Path(shutil.which('g++')))
    parser.add_argument('--compile-lock', type=Path)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/patch-version118.json')
    args = parser.parse_args()
    out = ROOT / 'build-native/patch-version118'
    out.mkdir(parents=True, exist_ok=True)
    fixture = out / 'fixtures'
    if fixture.exists(): shutil.rmtree(fixture)
    tracked = [SRC / 'GameDataPatch118.java', SRC / 'MainActivity.java', SRC / 'PortText.java',
               ROOT / 'app/src/main/assets/native/ui-languages.tsv',
               ROOT / 'tests/PatchVersion118Test.java.in', ROOT / 'tests/patch-version118-reference.json',
               ROOT / 'tests/native_mission_extract.cpp', ROOT / 'tests/run_cjk_ui116.py', Path(__file__)]
    before = {str(p.relative_to(ROOT)): sha(p) for p in tracked}
    java, javac = args.java_home / 'bin/java', args.java_home / 'bin/javac'
    inputs = [java, javac, args.compiler, args.supplied, args.reference, args.reference_readme]
    inputs += sorted(args.native_engine.rglob('*.h'))
    input_before = {str(p.resolve()): sha(p) for p in inputs}
    reference = json.loads(tracked[5].read_text())
    for label, file in [('supplied', args.supplied), ('reference', args.reference)]:
        assert file.stat().st_size == reference[label]['size'], label + ' size mismatch'
        assert sha(file) == reference[label]['sha256'], label + ' hash mismatch'
    assert sha(args.reference_readme) == reference['provenance']['readmeSha256']
    assert reference['provenance']['quote'] in args.reference_readme.read_text()
    activity = tracked[1].read_text()
    home = method(activity, 'showHome')
    assert home.index('BuildConfig.VERSION_NAME') < home.index('Return to main menu') < home.index('Check for updates') < home.index('showPatchVersion118(panel);')
    assert 'optionsVisible = true;' in method(activity, 'stopGame')
    assert 'optionsVisible = false;' in method(activity, 'startTitle')
    assert 'io.shutdown();' in method(activity.replace('protected void onDestroy()', 'private void onDestroy()'), 'onDestroy')
    generated = out / 'src/org/openbw/androidtest/PatchVersion118Test.java'
    generated.parent.mkdir(parents=True, exist_ok=True)
    generated.write_text(tracked[4].read_text().replace('@@ACTIVITY@@', method(activity, 'showPatchVersion118')))
    steps = []
    def run(command):
        command = list(map(str, command))
        process = subprocess.run(command, cwd=ROOT, text=True, capture_output=True, timeout=180)
        log = out / ('step-' + str(len(steps)) + '.log')
        log.write_text(process.stdout + process.stderr)
        steps.append(dict(command=command, exitCode=process.returncode, logSha256=sha(log)))
        if process.returncode: raise RuntimeError(log.read_text())
        return process.stdout
    run([javac, '--release', '8', '-encoding', 'UTF-8', '-d', out / 'classes', tracked[0], tracked[2], generated])
    result = run([java, '-cp', out / 'classes', 'org.openbw.androidtest.PatchVersion118Test',
                  args.supplied, args.reference, fixture, tracked[3]])
    print(result, end='')
    summary = json.loads(re.search(r'RESULT (\{.*\})', result)[1])
    extractor = out / 'mpq-extract118'
    command = [args.compiler, '-std=c++17', '-O0', '-g0', '-I' + str(args.native_engine), tracked[6], '-o', extractor]
    if args.compile_lock: command = ['flock', args.compile_lock] + command
    run(command)
    comparisons = []
    for member in reference['decodedMembers']:
        observed = {}
        for label, archive in [('supplied', args.supplied), ('reference', args.reference)]:
            decoded = out / (label + '-' + member['name'].replace('/', '_'))
            run([extractor, archive, member['name'], decoded])
            observed[label] = dict(size=decoded.stat().st_size, sha256=sha(decoded))
            assert observed[label] == dict(size=member['size'], sha256=member['sha256']), member['name']
        comparisons.append(dict(name=member['name'], **observed, same=True))
    after = {str(p.relative_to(ROOT)): sha(p) for p in tracked}
    inputs_stable = all(sha(Path(p)) == value for p, value in input_before.items())
    passed = before == after and inputs_stable and summary['passed'] and len(comparisons) == 8
    report = dict(build=118, createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(), passed=passed,
                  sourceUnchangedDuringRun=before == after, callerInputsUnchangedDuringRun=inputs_stable,
                  sourceSha256=before, sourcesAfter=after, inputSha256=input_before,
                  generatedAdapterSha256={str(generated.resolve()): sha(generated)},
                  executableSha256={str(p.resolve()): sha(p) for p in [extractor, *sorted((out / 'classes').rglob('*.class'))]},
                  summary=summary, decodedComparisons=comparisons, steps=steps,
                  scope='Production Java detector, real supplied/independent patch archives, actual App Options method with host view/executor doubles, stale-result suppression, reimport and same-size/same-mtime mutations, all nine languages. MPQ comparison uses freshly compiled existing native extractor. No physical Android rendering, exact Windows executable version, complete mixed-set validation, or all-member MPQ equivalence claim.')
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n')
    raise SystemExit(0 if passed else 1)

if __name__ == '__main__': main()
