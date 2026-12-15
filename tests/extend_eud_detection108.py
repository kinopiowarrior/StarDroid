#!/usr/bin/env python3
"""Extend the current detection receipt with two release fixtures, without rebuilding."""
from pathlib import Path
import argparse, collections, datetime, hashlib, json, subprocess

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT/'validation/eud-detection108.json')
    parser.add_argument('--output', type=Path, default=ROOT/'build-native/detection108/new-positive')
    args = parser.parse_args()
    report_path = args.report.resolve()
    original = report_path.read_bytes()
    report = json.loads(original)
    assert report['passed'] and report['build'] == 108
    assert 'ENGINE=108;' in (ROOT/'native/replay.h').read_text()
    assert report['nativeParityCases'] == 148 and report['javaAssertions'] == 375
    assert not report.get('additionalPositiveMaps108'), 'Receipt already extended'
    source_hashes = dict(report['sourceSha256'])
    assert all(sha(ROOT/name) == digest for name, digest in source_hashes.items())
    source_hashes[Path(__file__).relative_to(ROOT).as_posix()] = sha(__file__)
    plan_path = ROOT/'tests/release_plan108.json'
    source_hashes[plan_path.relative_to(ROOT).as_posix()] = sha(plan_path)
    entries = json.loads(plan_path.read_text())['newRegressionMaps']
    assert len(entries) == 2
    assert {entry['generator'] for entry in entries} == {
        'tests/create_eud_status108.py', 'tests/create_eud_commands108.py'}
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    baseline = out/'before-extension.json'
    baseline.write_bytes(original)
    native = Path(report['binary'])
    assert sha(native) == report['binarySha256']
    detector_dir = native.parent
    classes = detector_dir/'classes'
    extractor = next(Path(name) for name in report['inputSha256']
                     if Path(name).name == 'extract-map-assets106')
    java = args.java_home.resolve()/'bin/java'
    inputs = dict(report['inputSha256'])
    inputs[str(baseline)] = sha(baseline)
    inputs[str(java)] = sha(java)
    class_files = sorted(classes.rglob('*.class'))
    assert {p.name for p in class_files} == {
        'EudDetection107Test.class', 'NativeMapInfo.class',
        'NativeMapInfo$Section.class', 'NativeMapInfo$Scan.class'}
    for path in class_files:
        inputs[str(path)] = sha(path)
    request = out/'request.tsv'
    request.write_text('0\t'+b'staredit\\scenario.chk'.hex()+'\n')
    steps = []

    def run(name, command):
        command = list(map(str, command))
        result = subprocess.run(command, cwd=ROOT, check=True, capture_output=True,
                                text=True, timeout=60)
        log = out/(name+'.log')
        log.write_text(result.stdout+result.stderr)
        steps.append(dict(name=name, command=command, exitCode=result.returncode,
                          passed=True, log=str(log), logSha256=sha(log)))
        return result.stdout

    maps = []
    for index, entry in enumerate(entries):
        path = (ROOT/entry['path']).resolve()
        digest = sha(path)
        evidence = json.loads((ROOT/entry['report']).read_text())
        assert evidence['passed']
        witnesses = [value for group in ('inputSha256', 'fixtureSha256', 'generatedInputSha256')
                     for name, value in evidence.get(group, {}).items()
                     if Path(name).resolve() == path]
        assert witnesses and all(value == digest for value in witnesses)
        inputs[str(path)] = digest
        folder = out/'chk'/str(index)
        folder.mkdir(parents=True, exist_ok=True)
        run('extract-'+str(index), [extractor, path, request, folder])
        chk = folder/'0.bin'
        assert chk.is_file()
        inputs[str(chk)] = sha(chk)
        maps.append(dict(name=entry['packPath'], mapPath=str(path), mapSha256=digest,
                         chkPath=str(chk), chkSha256=sha(chk)))
    assert all(sha(name) == digest for name, digest in inputs.items())
    output = run('java-two-new-maps', [java, '-Xmx512m', '-cp', classes,
                 'org.openbw.androidtest.EudDetection107Test', out/'fixtures',
                 *[row['chkPath'] for row in maps]])
    fixture_rows = {}
    corpus_rows = {}
    checks = None
    for line in output.splitlines():
        fields = line.split('\t')
        if fields[0] == 'PASS':
            checks = int(fields[1])
            continue
        assert len(fields) == 5 and fields[0] in ('FIXTURE', 'CORPUS'), line
        value = dict(usesEud=fields[2] == '1', classificationComplete=fields[3] == '1',
                     showOptions=fields[4] == '1')
        if fields[0] == 'FIXTURE':
            fixture_rows[Path(fields[1]).stem] = dict(value, chkSha256=sha(fields[1]))
        else:
            corpus_rows[fields[1]] = value
    # The retained Java executable always repeats its tiny39-fixture suite.
    # Keep its assertions separate; count only the two new map cases once.
    assert len(fixture_rows) == report['fixtureCount'] == 39
    for row in report['fixtures']:
        assert fixture_rows[row['name']] == {name:row[name] for name in
            ('usesEud', 'classificationComplete', 'showOptions', 'chkSha256')}
    assert checks == 161 and len(corpus_rows) == 2
    native_output = run('native-two-new-maps', [native, *[row['chkPath'] for row in maps]])
    native_rows = dict(line.rsplit('\t', 1) for line in native_output.splitlines())
    assert set(native_rows) == set(corpus_rows)
    for row in maps:
        values = corpus_rows[row['chkPath']]
        assert values == dict(usesEud=True, classificationComplete=True, showOptions=True)
        assert native_rows[row['chkPath']] == '1'
        row.update(values, classification='detected')
    assert all(sha(ROOT/name) == digest for name, digest in source_hashes.items())
    assert all(sha(name) == digest for name, digest in inputs.items())
    assert sha(native) == report['binarySha256'] and report_path.read_bytes() == original
    report['maps'].extend(maps)
    report.update(sourceSha256=source_hashes, inputSha256=inputs,
                  javaAssertions=379, nativeParityCases=150, corpusMaps=111,
                  newRegressionMaps=2, classifications=dict(collections.Counter(
                      row['classification'] for row in report['maps'])))
    report['additionalPositiveMaps108'] = dict(
        passed=True, createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        reusedCompiledDetectors=True, recompiled=False, originalCorpusRerun=False,
        priorReceiptSha256=hashlib.sha256(original).hexdigest(),
        priorReceiptPath=str(baseline), newMapCases=2, uniqueAdditionalJavaAssertions=4,
        javaHarnessAssertionsThisRun=checks, repeatedFixtureAssertions=157,
        assertionCountSemantics='379 distinct assertions; repeated157 fixture assertions are not counted twice.',
        sourceAndInputsUnchanged=True, steps=steps)
    report['limits'].append('Two positive test108 maps were added with the unchanged compiled Java/native detectors; their EUD-options classification is verified independently from gameplay.')
    report_path.write_text(json.dumps(report, indent=2, ensure_ascii=False)+'\n')
    print(json.dumps(dict(passed=True, javaAssertions=379, nativeParityCases=150,
                         newMaps=maps, reportSha256=sha(report_path))))


if __name__ == '__main__':
    main()
