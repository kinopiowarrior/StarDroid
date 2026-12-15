#!/usr/bin/env python3
"""Reproduce displaced burrow shadows on real timelines and retain 1.9.7 body pixels."""
import argparse, hashlib, json, os, shutil, subprocess, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '5f1d0b958396014dd4bd1333aa935fced1c764dcf28e838c81f03d409fa4ff23'

def sha(path):
    value = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            value.update(block)
    return value.hexdigest()

def inventory(root):
    return {p.relative_to(root).as_posix(): sha(p)
            for folder in ('native', 'native-engine', 'vendor/libsmacker', 'patches')
            for p in (root / folder).rglob('*') if p.is_file() and not p.name.endswith(('.orig', '.rej'))}

def run(command, log, env=None):
    result = subprocess.run(list(map(str, command)), cwd=ROOT, capture_output=True,
                            text=True, env=env, timeout=1200)
    log.write_text(result.stdout + result.stderr)
    if result.returncode:
        raise RuntimeError(str(log) + '\n' + (result.stdout + result.stderr)[-6000:])
    rows = [json.loads(line[7:]) for line in result.stdout.splitlines() if line.startswith('RESULT ')]
    if rows:
        assert rows[-1]['passed'] is True
    return dict(command=list(map(str, command)), logSha256=sha(log), result=rows[-1] if rows else None)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('baseline-root', 'baseline-source', 'include', 'core', 'hd-pack'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    baseline = args.baseline_root.resolve()
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published 1.9.7 source'
    with zipfile.ZipFile(args.baseline_source) as archive:
        prefix = 'StarDroid-1.9.7/'
        manifest = json.loads(archive.read(prefix + 'NATIVE-BUILD.json'))
        original = {name[len(prefix):]: hashlib.sha256(archive.read(name)).hexdigest()
                    for name in archive.namelist() if not name.endswith('/')}
    old = inventory(baseline)
    for name, digest in old.items():
        expected = manifest['preparedEngineSources'][name.removeprefix('native-engine/')] if name.startswith('native-engine/') else original[name]
        assert digest == expected, ('Baseline differs', name)
    units = ('native_normal198_render.cpp', 'native_normal197_burrow.cpp', 'gpu132_egl.h',
             'native_normal197_materials.cpp', 'native_gpu132.cpp', 'async_fixture159.h')
    bound = (*('tests/' + name for name in units), 'tests/run_normal198_render.py',
             'scripts/prepare_native.py', 'app/src/main/assets/native/weave.scx')
    before = inventory(ROOT)
    before.update({name: sha(ROOT / name) for name in bound})
    assets = {str(p.resolve()): sha(p) for folder in (args.core, args.hd_pack)
              for p in folder.iterdir() if p.is_file()}
    work = ROOT / 'build-native/normal198-render'
    work.mkdir(parents=True, exist_ok=True)
    report_path = ROOT / 'validation/normal198-render.json'
    report_path.unlink(missing_ok=True)
    env = dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1')
    runs = {}
    for label, source in (('baseline', baseline), ('candidate', ROOT)):
        stage = work / label
        stage.mkdir(exist_ok=True)
        if not (stage / 'native').exists():
            (stage / 'native').symlink_to(source / 'native', target_is_directory=True)
        assert (stage / 'native').resolve() == source / 'native'
        tests = stage / 'tests'; tests.mkdir(exist_ok=True)
        for name in units: shutil.copy2(ROOT / 'tests' / name, tests / name)
        captures = stage / 'captures'; captures.mkdir(exist_ok=True)
        for previous in captures.glob('*.rgba'): previous.unlink()
        base = [os.environ.get('CXX', 'g++'), '-std=c++17', '-g0', '-pthread', '-DUSE_OZONE',
                '-I' + str(args.include.resolve())]
        smacker = stage / 'smacker.o'
        run(['gcc', '-O2', '-c', source / 'vendor/libsmacker/smacker.c', '-o', smacker], stage / 'smacker.log')
        engine = [*base, '-O0', '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                  *['-I' + str(source / part) for part in ('native', 'native-engine', 'native-engine/ui', 'native-engine/web')],
                  tests / 'native_normal198_render.cpp', source / 'native/generated/wasm_backend.cpp',
                  source / 'native/gpu_renderer.cpp', smacker, '-l:libGL.so.1', '-l:libEGL.so.1', '-o', stage / 'render']
        compile_result = run(engine, stage / 'compile.log')
        outcome = run([stage / 'render', args.core.resolve(), args.hd_pack.resolve(), captures, label], stage / 'run.log', env)
        runs[label + '-timeline'] = dict(compile=compile_result, **outcome, binarySha256=sha(stage / 'render'))
        print(json.dumps({'variant': label, **outcome['result']}), flush=True)
        materials = [*base, '-O2', tests / 'native_normal197_materials.cpp', source / 'native/gpu_renderer.cpp',
                     '-l:libGL.so.1', '-l:libEGL.so.1', '-o', stage / 'materials']
        compile_result = run(materials, stage / 'materials-compile.log')
        outcome = run([stage / 'materials', stage / 'materials-work', 'candidate', args.hd_pack.resolve()], stage / 'materials.log', env)
        runs[label + '-retained197'] = dict(compile=compile_result, **outcome, binarySha256=sha(stage / 'materials'))
    old_result, new_result = (runs[name + '-timeline']['result'] for name in ('baseline', 'candidate'))
    assert old_result['misplacedSamples'] > 0 and new_result['misplacedSamples'] == 0
    assert old_result['shadowSamples'] == new_result['shadowSamples'] > 0
    assert old_result['comparedFrames'] == new_result['comparedFrames'] >= 80
    retained = {label: {p.name: sha(p) for p in (work / label / 'materials-work/captures').glob('*.rgba')}
                for label in ('baseline', 'candidate')}
    assert len(retained['candidate']) == 20 and retained['candidate'] == retained['baseline'], '1.9.7 body/death fix changed'
    timeline = {label: {p.name: sha(p) for p in (work / label / 'captures').glob('*.rgba')}
                for label in ('baseline', 'candidate')}
    # This pinned Weave fixture places the six units at these HD screen centers.
    # Classic creep chooses presentation texture variants independently between
    # processes, so compare each held unit's complete 76-world-pixel square;
    # the C++ test still compares complete CPU/GLES frames within each process.
    held = {label: (work / label / 'captures/timeline-60.rgba').read_bytes()
            for label in ('baseline', 'candidate')}
    held_crops = {}
    for cx, cy in ((640, 256), (896, 256), (128, 512), (384, 512), (640, 512), (896, 512)):
        crops = {label: b''.join(data[((y * 1280 + cx - 76) * 4):((y * 1280 + cx + 76) * 4)]
                                for y in range(cy - 76, cy + 76)) for label, data in held.items()}
        assert crops['baseline'] == crops['candidate'], ('Held unit pixels changed', cx, cy)
        held_crops[str((cx, cy))] = hashlib.sha256(crops['candidate']).hexdigest()
    assert timeline['baseline']['timeline-16.rgba'] != timeline['candidate']['timeline-16.rgba'], 'Negative transition control did not change'
    after = inventory(ROOT); after.update({name: sha(ROOT / name) for name in bound})
    assert before == after and old == inventory(baseline), 'Production or test sources changed during validation'
    assert assets == {name: sha(name) for name in assets}, 'External original assets changed during validation'
    report = dict(passed=True, version='1.9.8', build=189, sourceSha256=before, assetsSha256=assets,
                  sourcesUnchangedDuringRun=True, assetsUnchangedDuringRun=True, baselineSourceSha256=BASE_SHA,
                  realGLES=True, fullNativeEngine=True, baselineDisplacedSamples=old_result['misplacedSamples'],
                  candidateDisplacedSamples=0, retained197CapturesUnchanged=20, timelineCaptureSha256=timeline,
                  heldUnitCropSha256=held_crops,
                  retainedCaptureSha256=retained['candidate'], runs=runs,
                  scope='Actual six-unit burrow/held/unburrow simulation over 157 ticks, sampled through complete production CPU/GLES world rendering. Paired shadow-hidden captures prove baseline displacement and its removal. Held markers, camera-away/return history, and all previously fixed authored burrow/Dragoon death crops remain stable.',
                  limitations=['Mesa software GLES is renderer correctness evidence; no physical Android phone performance was measured.',
                               'Original sprites, shadows, dust and Classic terrain are external fixture inputs; this targeted pack does not include HD terrain artwork.',
                               'Classic creep presentation variants differ between separate processes. Baseline/candidate held equality is asserted for the six fixed unit regions, not the entire viewport; CPU/GLES equality within each run covers complete frames.'])
    report_path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': True, 'report': str(report_path.relative_to(ROOT)),
                      'baselineDisplacedSamples': report['baselineDisplacedSamples'], 'candidateDisplacedSamples': 0}))

if __name__ == '__main__': main()
