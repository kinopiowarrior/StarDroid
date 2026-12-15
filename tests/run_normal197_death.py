#!/usr/bin/env python3
"""Keep original Dragoon/Fenix death timing while fixing authored HD rendering."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '50a84f88939844e465e211d28f674da32e96d6e23487c720e3aeb70ba811d72b'


def sha(path):
    result = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            result.update(block)
    return result.hexdigest()


def inputs(root):
    return {str(path.relative_to(root)): sha(path)
            for folder in ('native', 'native-engine', 'vendor/libsmacker')
            for path in (root / folder).rglob('*')
            if path.is_file() and path.suffix in ('.h', '.hpp', '.cpp', '.c')}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-root', type=Path, required=True)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--core', type=Path, required=True)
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
    test_paths = ('tests/native_normal197_death_timeline.cpp', 'tests/run_normal197_death.py',
                  'app/src/main/assets/native/weave.scx')
    candidate_inputs = inputs(ROOT)
    candidate_inputs.update({name: sha(ROOT / name) for name in test_paths})
    archives = [args.core.resolve() / name for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')]
    asset_hashes = {path.name: sha(path) for path in archives}
    work = ROOT / 'build-native/normal197-death'
    work.mkdir(parents=True, exist_ok=True)
    report = ROOT / 'validation/normal197-death.json'
    report.unlink(missing_ok=True)
    runs = {}
    for label, source in (('baseline', baseline), ('candidate', ROOT)):
        stage = work / label
        stage.mkdir(exist_ok=True)
        smacker = stage / 'smacker.o'
        subprocess.run(['gcc', '-O2', '-c', str(source / 'vendor/libsmacker/smacker.c'),
                        '-o', str(smacker)], check=True)
        binary = stage / 'timeline'
        command = [os.environ.get('CXX', 'g++'), '-std=c++17', '-O0', '-g0', '-pthread',
                   '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                   *['-I' + str(source / name) for name in
                     ('native', 'native-engine', 'native-engine/ui', 'native-engine/web')],
                   str(ROOT / test_paths[0]), str(source / 'native/generated/wasm_backend.cpp'),
                   str(smacker), '-o', str(binary)]
        with (stage / 'compile.log').open('w') as output:
            subprocess.run(command, check=True, stdout=output, stderr=subprocess.STDOUT, timeout=900)
        run_command = [str(binary), *map(str, archives), str(ROOT / test_paths[2])]
        run = subprocess.run(run_command, capture_output=True, text=True, timeout=180)
        (stage / 'run.log').write_text(run.stdout + run.stderr)
        assert run.returncode == 0, (label, (run.stdout + run.stderr)[-4000:])
        result = next(json.loads(line[7:]) for line in run.stdout.splitlines() if line.startswith('RESULT '))
        assert result['passed'] is True and result['variants'] == 64
        runs[label] = dict(result=result, compileCommand=command, command=run_command,
                           binarySha256=sha(binary), compileLogSha256=sha(stage / 'compile.log'),
                           runLogSha256=sha(stage / 'run.log'))
        print(json.dumps({'variant': label, **result}), flush=True)
    assert runs['baseline']['result'] == runs['candidate']['result'], 'Simulation death sequence changed'
    assert inputs(baseline) == baseline_inputs, 'Baseline changed during validation'
    current = inputs(ROOT)
    current.update({name: sha(ROOT / name) for name in test_paths})
    assert current == candidate_inputs, 'Candidate changed during validation'
    assert asset_hashes == {path.name: sha(path) for path in archives}, 'Original archives changed'
    data = dict(passed=True, version='1.9.7', build=188, sourceSha256=candidate_inputs,
                sourcesUnchangedDuringRun=True, baselineSourceSha256=BASE_SHA,
                assetsSha256=asset_hashes, fullNativeEngine=True, variantsPerBuild=64,
                simulationTimelineUnchanged=True, runs=runs,
                observations=[
                    'Original Dragoon and Fenix iscript displays body image 122 frames 408–414 for 14 simulation frames.',
                    'Every one of 32 facings per unit resets the death directional offset to zero.',
                    'Remnants image 124 starts at simulation frame 13; the original death body disappears at frame 14.',
                    'All Classic death frames have nonempty geometry, so the empty-Classic-frame guard is not the reported cause.'
                ],
                limitations=[
                    'This gate verifies the actual native death sequence against original Classic archives, not authored HD pixels.',
                    'Authored HD alpha, CPU/GLES rendering and asynchronous cache behavior are verified by the separate normal197 renderer gate.',
                    'No physical Android phone was tested.'
                ])
    report.write_text(json.dumps(data, indent=2) + '\n')
    print(json.dumps({'passed': True, 'report': str(report.relative_to(ROOT)), 'variantsPerBuild': 64}))


if __name__ == '__main__':
    main()
