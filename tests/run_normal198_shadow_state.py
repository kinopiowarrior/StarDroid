#!/usr/bin/env python3
"""Keep burrow simulation unchanged and validate bounded shadow-anchor guards."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import zipfile
from run_normal197_death import sha, inputs

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '5f1d0b958396014dd4bd1333aa935fced1c764dcf28e838c81f03d409fa4ff23'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('baseline-root', 'baseline-source', 'core', 'hd-pack'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    baseline = args.baseline_root.resolve()
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published 1.9.7 source'
    with zipfile.ZipFile(args.baseline_source) as archive:
        manifest = json.loads(archive.read('StarDroid-1.9.7/NATIVE-BUILD.json'))
    assert (manifest['version'], manifest['versionCode']) == ('1.9.7', 188)
    baseline_inputs = inputs(baseline)
    for rel, digest in baseline_inputs.items():
        expected = (manifest['preparedEngineSources'][rel.removeprefix('native-engine/')]
                    if rel.startswith('native-engine/') else manifest['sources'][rel])
        assert digest == expected, ('Baseline changed', rel)
    paths = ('tests/native_normal198_shadow_state.cpp', 'tests/run_normal198_shadow_state.py',
             'tests/native_normal197_burrow.cpp', 'tests/run_normal197_death.py',
             'patches/native-burrow-shadow198.patch', 'scripts/prepare_native.py',
             'app/src/main/assets/native/weave.scx')
    source = inputs(ROOT)
    source.update({name: sha(ROOT / name) for name in paths})
    assets = {str(p): sha(p) for folder in (args.core, args.hd_pack)
              for p in folder.resolve().iterdir() if p.is_file()}
    work = ROOT / 'build-native/normal198-shadow-state'
    work.mkdir(exist_ok=True, parents=True)
    report = ROOT / 'validation/normal198-shadow-state.json'
    report.unlink(missing_ok=True)
    runs = {}
    for label, tree in (('baseline', baseline), ('candidate', ROOT)):
        stage = work / label
        stage.mkdir(exist_ok=True)
        smacker = stage / 'smacker.o'
        subprocess.run(['gcc', '-O2', '-c', str(tree / 'vendor/libsmacker/smacker.c'), '-o', str(smacker)], check=True)
        binary = stage / 'state'
        command = [os.environ.get('CXX', 'g++'), '-std=c++17', '-O0', '-g0', '-pthread',
                   '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                   '-DNORMAL198_EXPECT_FIXED=' + str(int(label == 'candidate')),
                   *['-I' + str(tree / name) for name in
                     ('native', 'native-engine', 'native-engine/ui', 'native-engine/web')],
                   str(ROOT / paths[0]), str(tree / 'native/generated/wasm_backend.cpp'),
                   str(smacker), '-o', str(binary)]
        with (stage / 'compile.log').open('w') as output:
            subprocess.run(command, stdout=output, stderr=subprocess.STDOUT, check=True, timeout=900)
        run_command = [str(binary), str(args.core.resolve()), str(args.hd_pack.resolve())]
        run = subprocess.run(run_command, cwd=ROOT, capture_output=True, text=True, timeout=240)
        (stage / 'run.log').write_text(run.stdout + run.stderr)
        assert run.returncode == 0, (label, (run.stdout + run.stderr)[-4000:])
        result = next(json.loads(line[7:]) for line in run.stdout.splitlines() if line.startswith('RESULT '))
        assert result['passed'] and result['ticks'] == 1000 and result['legacyFrames'] == 170
        assert result['anchorCases'] == 4 and result['negativeGuards'] == (10 if label == 'candidate' else 0)
        runs[label] = dict(result=result, compileCommand=command, command=run_command,
                           binarySha256=sha(binary), compileLogSha256=sha(stage / 'compile.log'),
                           runLogSha256=sha(stage / 'run.log'))
        print(json.dumps({'variant': label, **result}), flush=True)
    old, new = (runs[name]['result'] for name in ('baseline', 'candidate'))
    for key in ('timelineHash', 'worldHash', 'visibleLegacyTransitionImages', 'attachedDustImages',
                'independentDustImages', 'heldTicks', 'ordinaryShadowHash', 'zerglingShadowHash', 'dustHash'):
        assert old[key] == new[key], ('Existing behavior changed', key)
    assert inputs(baseline) == baseline_inputs
    current = inputs(ROOT)
    current.update({name: sha(ROOT / name) for name in paths})
    assert current == source, 'Candidate source changed during validation'
    assert assets == {name: sha(name) for name in assets}, 'External artwork changed during validation'
    report.write_text(json.dumps(dict(passed=True, version='1.9.8', build=189,
        sourceSha256=source, assetsSha256=assets, baselineSourceSha256=BASE_SHA,
        sourcesUnchangedDuringRun=True, simulationUnchanged=True, legacyFramesValidated=170,
        normalShadowAndDustPixelsUnchanged=True, mirrorAndFrozenYValidated=True,
        guardCases=10, cachedPosesUnchanged=True, runs=runs,
        limitations=['Guard routing uses the real draw function with a recording scene; real CPU/GLES pixels are covered by normal198-render.json.',
                     'No physical Android phone was tested.']), indent=2) + '\n')
    print(json.dumps({'passed': True, 'report': str(report.relative_to(ROOT))}))


if __name__ == '__main__':
    main()
