#!/usr/bin/env python3
"""Reproduce protected Poker map rejection, then verify unchanged original lobby bytes/native CHK."""
from pathlib import Path
import argparse, hashlib, json, os, re, struct, subprocess, zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = 'fa60a6a33658853007d5b521df7632e2945fc853c8806697f77d2d38eac49b3a'
JAVA = ('NativeData.java', 'NativeMapArchive.java', 'NearbyProtocol.java')
MAPS = {
    '[EUD]Poker Defense 7.1.4.scx': ('9a527bf55b90ee0abcc0fd6644ee7243304fc2bbb93a5fbe6c590deb9df74d7f', '4f47dd8a6ce3f500f17b6c9df5dc0a3463c877608e32c2a5a095c45de2cfea90'),
    '[EUD]Poker Defense 7.1.7.scx': ('31a002795ad693351e3dcab301848b18a6aee8eafea023f4a7acb237dc8e8ba3', '9587e8f448cdcb064d3af3adb1f0d0c3c1d0b6c19a66a8e21265be34a53371ca'),
    '[EUD]PokerDefense7SOLO.scx': ('15b3cf630f6aff4706d644dd39e89876d8b353d837c7579cfcf05c090fff9f37', '953d9d407ded5c95d51051480599f4172c4ec1da37ca3a93ef66dae1b787da61'),
}


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-root', type=Path, required=True)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--maps', type=Path, required=True)
    parser.add_argument('--json-jar', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    report_path = ROOT / 'validation/map-original1911.json'
    report_path.unlink(missing_ok=True)
    out = args.output.resolve(); out.mkdir(parents=True, exist_ok=True)
    assert not any(out.iterdir()), 'Use an empty output directory'
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published 1.9.10 source ZIP'
    with zipfile.ZipFile(args.baseline_source) as archive:
        manifest = json.loads(archive.read('StarDroid-1.9.10/NATIVE-BUILD.json'))
        baseline_files = {}
        for name in JAVA:
            relative = 'app/src/main/java/org/openbw/androidtest/' + name
            value = hashlib.sha256(archive.read('StarDroid-1.9.10/' + relative)).hexdigest()
            assert sha(args.baseline_root / relative) == value
            baseline_files[relative] = value

    inputs = {}
    def include(path):
        path = path.resolve(); relative = path.relative_to(ROOT).as_posix()
        if relative in inputs: return
        inputs[relative] = sha(path)
        for name in re.findall(r'^#include "([^\"]+)"', path.read_text(), re.M):
            include(path.parent / name)
    include(ROOT / 'native-engine/data_loading.h')
    native_inputs = dict(inputs)
    for relative, value in native_inputs.items():
        assert manifest['preparedEngineSources'][relative.removeprefix('native-engine/')] == value, 'Native decoder changed'
    extra = ['tests/run_map_original1911.py', 'tests/MapOriginal1911Harness.java', 'tests/native_mpq_zlib100.cpp']
    extra += ['app/src/main/java/org/openbw/androidtest/' + name for name in JAVA]
    inputs.update({name: sha(ROOT / name) for name in extra})
    original_maps = {}
    for name, (expected, _) in MAPS.items():
        path = args.maps / name; assert sha(path) == expected, 'Original map differs: ' + name
        raw = path.read_bytes(); fields = struct.unpack_from('<4sIIHHIIII', raw)
        assert fields[0] == b'MPQ\x1a' and fields[6] == 0, 'Protected layout changed'
        original_maps[name] = dict(sha256=expected, bytes=len(raw), blockTableOffset=fields[6], blockTableEntries=fields[8])
    jar_hash = sha(args.json_jar)
    steps = []
    def run(label, command):
        result = subprocess.run([str(part) for part in command], capture_output=True, text=True, timeout=180)
        log = out / (label + '.log'); log.write_text(result.stdout + result.stderr)
        steps.append(dict(name=label, exitCode=result.returncode, logSha256=sha(log)))
        assert result.returncode == 0, result.stderr[-4000:] or result.stdout[-4000:]
        return result.stdout
    jdk = ROOT / '.tools/jdk-17.0.21+9/bin'
    java_results = {}
    for mode, source in [('baseline', args.baseline_root), ('candidate', ROOT)]:
        classes = out / (mode + '-classes'); classes.mkdir()
        run(mode + '-compile', [jdk/'javac', '-source', '8', '-target', '8', '-cp', args.json_jar,
            '-d', classes, *[source/'app/src/main/java/org/openbw/androidtest'/name for name in JAVA],
            ROOT/'tests/MapOriginal1911Harness.java'])
        result = run(mode + '-lobby', [jdk/'java', '-cp', str(classes) + os.pathsep + str(args.json_jar),
            'org.openbw.androidtest.MapOriginal1911Harness', mode, out/(mode+'-cache'), *[args.maps/name for name in MAPS]])
        java_results[mode] = json.loads(result)

    binary = out/'native-extract'
    run('native-compile', ['g++', '-std=c++17', '-O1', '-I'+str(ROOT/'native-engine'), ROOT/'tests/native_mpq_zlib100.cpp', '-o', binary])
    extraction = []
    for i, (name, (_, expected_chk)) in enumerate(MAPS.items()):
        original = args.maps/name
        cached = out/'candidate-cache'/('map'+str(i))/'nearby-map.mpq'
        assert sha(cached) == sha(original)
        pair = []
        for label, source in [('original', original), ('cached', cached)]:
            chk = out/(str(i)+'-'+label+'.chk')
            run(str(i)+'-'+label+'-decode', [binary, '--extract', source, chk])
            assert sha(chk) == expected_chk, 'Scenario changed'
            pair.append(dict(bytes=chk.stat().st_size, sha256=sha(chk)))
        assert pair[0] == pair[1]
        title = b'Poker Defense \x02Nova\x03Y2 \x047.1' in (out/(str(i)+'-original.chk')).read_bytes()
        if '7.1.' in name: assert title, 'Screenshot title family not found'
        extraction.append(dict(name=name, nativeReadPassed=True, originalAndCachedScenarioEqual=True,
            decodedScenario=pair[0], containsScreenshotTitleFamily=title))
    assert all(sha(ROOT/name) == value for name, value in inputs.items())
    assert all(sha(args.maps/name) == values[0] for name, values in MAPS.items())
    assert sha(args.json_jar) == jar_hash
    assert all(sha(args.baseline_root/name) == value for name, value in baseline_files.items())
    report = dict(passed=True, version='1.9.11', build=192, baselineSourceSha256=BASE_SHA,
        sourceSha256=inputs, sourcesUnchangedDuringRun=True, callerInputsUnchanged=True,
        originalMaps=original_maps, baselineJavaSourceSha256=baseline_files, java=java_results,
        nativeSourceFilesVerifiedUnchanged=len(native_inputs), nativeExtract=extraction,
        jsonJarSha256=jar_hash, nativeBinarySha256=sha(binary), steps=steps,
        limitations=['The exact reporter file was not supplied; original Poker Defense 7.1.4 and 7.1.7 contain the same visible NovaY2 title family.',
            'This test exercises real Java archive validation/cache writes and real native scenario decoding on the host; it is not a physical phone or two-radio test.',
            'This is archive compatibility evidence, not a complete Poker Defense playthrough.'])
    report_path.write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps(dict(passed=True, originalMaps=len(MAPS), javaChecks=sum(r['checks'] for r in java_results.values()), nativeExtractions=len(extraction)*2)))


if __name__ == '__main__':
    main()
