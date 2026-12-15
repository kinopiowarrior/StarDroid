#!/usr/bin/env python3
"""Reproduce missing HD burrow markers and compare Classic/visibility behavior."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import zipfile
from run_normal197_death import sha, inputs, BASE_SHA

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-root', type=Path, required=True)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--core', type=Path, required=True)
    parser.add_argument('--hd-pack', type=Path, required=True)
    args = parser.parse_args()
    baseline = args.baseline_root.resolve()
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published 1.9.6 baseline'
    with zipfile.ZipFile(args.baseline_source) as archive:
        manifest = json.loads(archive.read('StarDroid-1.9.6/NATIVE-BUILD.json'))
    assert (manifest['version'], manifest['versionCode']) == ('1.9.6', 187)
    baseline_inputs = inputs(baseline)
    for relative, digest in baseline_inputs.items():
        expected = (manifest['preparedEngineSources'][relative.removeprefix('native-engine/')]
                    if relative.startswith('native-engine/') else manifest['sources'][relative])
        assert digest == expected, ('Baseline input differs', relative)
    test_paths = ('tests/native_normal197_burrow.cpp', 'tests/run_normal197_burrow.py',
                  'tests/run_normal197_death.py', 'app/src/main/assets/native/weave.scx')
    candidate_inputs = inputs(ROOT)
    candidate_inputs.update({name: sha(ROOT / name) for name in test_paths})
    assets = {str(path): sha(path) for folder in (args.core, args.hd_pack)
              for path in folder.resolve().iterdir() if path.is_file()}
    work = ROOT / 'build-native/normal197-burrow'
    work.mkdir(parents=True, exist_ok=True)
    report = ROOT / 'validation/normal197-burrow.json'
    report.unlink(missing_ok=True)
    runs = {}
    for label, source in (('baseline', baseline), ('candidate', ROOT)):
        stage = work / label
        stage.mkdir(exist_ok=True)
        smacker = stage / 'smacker.o'
        subprocess.run(['gcc', '-O2', '-c', str(source / 'vendor/libsmacker/smacker.c'), '-o', str(smacker)], check=True)
        binary = stage / 'burrow'
        command = [os.environ.get('CXX', 'g++'), '-std=c++17', '-O0', '-g0', '-pthread',
                   '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                   '-DNORMAL197_EXPECT_FIXED=' + str(int(label == 'candidate')),
                   *['-I' + str(source / name) for name in
                     ('native', 'native-engine', 'native-engine/ui', 'native-engine/web')],
                   str(ROOT / test_paths[0]), str(source / 'native/generated/wasm_backend.cpp'),
                   str(smacker), '-o', str(binary)]
        with (stage / 'compile.log').open('w') as output:
            subprocess.run(command, check=True, stdout=output, stderr=subprocess.STDOUT, timeout=900)
        run_command = [str(binary), str(args.core.resolve()), str(args.hd_pack.resolve()), str(stage)]
        run = subprocess.run(run_command, cwd=ROOT, capture_output=True, text=True, timeout=180)
        (stage / 'run.log').write_text(run.stdout + run.stderr)
        assert run.returncode == 0, (label, (run.stdout + run.stderr)[-4000:])
        result = next(json.loads(line[7:]) for line in run.stdout.splitlines() if line.startswith('RESULT '))
        cases = [json.loads(line[5:]) for line in run.stdout.splitlines() if line.startswith('CASE ')]
        assert result['passed'] is True and len(cases) == 6
        captures = {path.name: sha(path) for path in stage.glob('classic-*.rgba')}
        assert len(captures) == 6
        runs[label] = dict(result=result, cases=cases, classicCapturesSha256=captures,
                           compileCommand=command, command=run_command, binarySha256=sha(binary),
                           compileLogSha256=sha(stage / 'compile.log'), runLogSha256=sha(stage / 'run.log'))
        print(json.dumps({'variant': label, **result}), flush=True)
    assert runs['baseline']['classicCapturesSha256'] == runs['candidate']['classicCapturesSha256'], 'Classic pixels changed'
    for old, new in zip(runs['baseline']['cases'], runs['candidate']['cases']):
        assert old['unit'] == new['unit'] and old['frame'] == new['frame']
        assert old['bakedPixels'] == new['bakedPixels'] > 0
        assert old['litPixels'] == 0 and new['litPixels'] > 0
        assert old['detectedEnemyPixels'] == 0 and new['detectedEnemyPixels'] > 0
        assert old['undetectedEnemyPixels'] == new['undetectedEnemyPixels'] == 0
        assert old['fogEnemyPixels'] == new['fogEnemyPixels'] == 0
        assert old['missingHdClassicExact'] and new['missingHdClassicExact']
    assert inputs(baseline) == baseline_inputs, 'Baseline changed during validation'
    current = inputs(ROOT)
    current.update({name: sha(ROOT / name) for name in test_paths})
    assert current == candidate_inputs, 'Candidate changed during validation'
    assert assets == {path: sha(path) for path in assets}, 'Original assets changed'
    data = dict(passed=True, version='1.9.7', build=188, sourceSha256=candidate_inputs,
                baselineSourceSha256=BASE_SHA, assetsSha256=assets, sourcesUnchangedDuringRun=True,
                fullNativeEngine=True, realBurrowOrders=True, classicPixelsUnchanged=True, missingHdFallbackExact=True,
                undetectedEnemiesRemainHidden=True, runs=runs,
                limitations=['Visibility masks are controlled fixture observations; unit burrow/unburrow orders use the real simulation.',
                             'This gate exercises the CPU game sprite renderer. Real GLES authored-frame pixels are covered by the separate renderer gate.',
                             'No physical Android phone was tested.'])
    report.write_text(json.dumps(data, indent=2) + '\n')
    print(json.dumps({'passed': True, 'report': str(report.relative_to(ROOT))}))


if __name__ == '__main__':
    main()
