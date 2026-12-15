#!/usr/bin/env python3
"""Retain shared GLES effects, fog and Classic pixels while testing the current renderer."""
from pathlib import Path
import argparse, hashlib, json, os, shutil, subprocess, sys, zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '50a84f88939844e465e211d28f674da32e96d6e23487c720e3aeb70ba811d72b'

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def inventory(root):
    return {p.relative_to(root).as_posix(): sha(p)
            for folder in ('native', 'native-engine', 'vendor/libsmacker', 'patches')
            for p in (root / folder).rglob('*') if p.is_file() and not p.name.endswith(('.orig', '.rej'))}

def run(label, command, work, env=None):
    result = subprocess.run(list(map(str, command)), cwd=ROOT, capture_output=True,
                            text=True, env=env, timeout=1200)
    log = work / (label + '.log')
    log.write_text(result.stdout + result.stderr)
    if result.returncode:
        raise RuntimeError(label + '\n' + (result.stdout + result.stderr)[-7000:])
    rows = [json.loads(s[7:]) for s in result.stdout.splitlines() if s.startswith('RESULT ')]
    if rows:
        assert rows[-1]['passed'] is True
    return {'command': list(map(str, command)), 'logSha256': sha(log),
            'result': rows[-1] if rows else None}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('baseline-root', 'baseline-source', 'include', 'ndk', 'core', 'authored'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    baseline = args.baseline_root.resolve()
    assert sha(args.baseline_source) == BASE_SHA
    with zipfile.ZipFile(args.baseline_source) as archive:
        prefix = 'StarDroid-1.9.6/'
        manifest = json.loads(archive.read(prefix + 'NATIVE-BUILD.json'))
        original = {n[len(prefix):]: hashlib.sha256(archive.read(n)).hexdigest()
                    for n in archive.namelist() if not n.endswith('/')}
    old = inventory(baseline)
    for name, digest in old.items():
        expected = manifest['preparedEngineSources'][name.removeprefix('native-engine/')] if name.startswith('native-engine/') else original[name]
        assert digest == expected, ('Baseline differs', name)
    before = inventory(ROOT)
    units = ('native_normal195_effects.cpp', 'native_normal195_math.cpp', 'native_effect_math179.cpp',
             'native_gpu132.cpp', 'render165_fog.h', 'gpu132_egl.h',
             'native_normal197_materials.cpp', 'async_fixture159.h')
    tests = (*units, 'run_normal197_render.py', 'run_classic_gpu169.py', 'run_classic_gpu_review169.py')
    before.update({'tests/' + name: sha(ROOT / 'tests' / name) for name in tests})
    before['scripts/prepare_native.py'] = sha(ROOT / 'scripts/prepare_native.py')
    assets = {p.name: sha(p) for p in args.authored.iterdir() if p.is_file()}
    work = ROOT / 'build-native/normal197-render'
    work.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1')
    runs = {}
    for name, source in (('baseline', baseline), ('candidate', ROOT)):
        stage = work / name
        stage.mkdir(exist_ok=True)
        if not (stage / 'native').exists():
            (stage / 'native').symlink_to(source / 'native', target_is_directory=True)
        target = stage / 'tests'
        target.mkdir(exist_ok=True)
        for unit in units:
            shutil.copy2(ROOT / 'tests' / unit, target / unit)
        captures = stage / 'captures'
        captures.mkdir(exist_ok=True)
        for previous in captures.glob('*.rgba'):
            previous.unlink()
        for kind in ('effects', 'math', 'materials'):
            exe = stage / kind
            command = ['g++', '-std=c++17', '-O2', '-g0', '-pthread', '-DUSE_OZONE',
                       '-I' + str(args.include.resolve()), target / ('native_normal' + ('197' if kind == 'materials' else '195') + '_' + kind + '.cpp')]
            if kind != 'math':
                command.extend([source / 'native/gpu_renderer.cpp', '-l:libGL.so.1', '-l:libEGL.so.1'])
            command.extend(['-o', exe])
            run(name + '-' + kind + '-compile', command, work)
            parameters = [stage / 'material-work', name, args.authored.resolve()] if kind == 'materials' else []
            runs[name + '-' + kind] = run(name + '-' + kind, [exe, *parameters], work,
                                         dict(env, NORMAL195_EFFECT_CAPTURES=str(captures)))
    capture_hashes = {name: {p.name: sha(p) for p in (work / name / 'captures').glob('*.rgba')}
                      for name in ('baseline', 'candidate')}
    assert capture_hashes['candidate'] and capture_hashes['baseline'] == capture_hashes['candidate'], 'Shared effects/fog pixels changed'
    authored_captures = {name: {p.name: sha(p) for p in (work / name / 'material-work/captures').glob('*.rgba')}
                         for name in ('baseline', 'candidate')}
    assert len(authored_captures['candidate']) == 20
    for name, digest in authored_captures['candidate'].items():
        assert (digest == authored_captures['baseline'][name]) == name.startswith('retained-lit-'), name
    for name, command in (
        ('classic-unit', [sys.executable, ROOT / 'tests/run_classic_gpu169.py', '--include', args.include,
                          '--report', work / 'classic-unit.json']),
        ('classic-engine', [sys.executable, ROOT / 'tests/run_classic_gpu_review169.py', '--work', work / 'classic-engine',
                            '--report', work / 'classic-engine.json', '--ndk', args.ndk, '--data', args.core])):
        row = run(name, command, work, env)
        focused = json.loads((work / (name + '.json')).read_text())
        assert focused['passed']
        for path, digest in focused['sourceSha256'].items():
            assert path not in before or before[path] == digest, ('Conflicting source binding', path)
            before[path] = digest
        row['report'] = focused
        runs[name] = row
    assert all(sha(ROOT / name) == digest for name, digest in before.items()), 'Candidate changed during run'
    assert old == inventory(baseline), 'Baseline changed during run'
    assert assets == {p.name: sha(p) for p in args.authored.iterdir() if p.is_file()}, 'Authored assets changed during run'
    report = {'passed': True, 'version': '1.9.7', 'build': 188, 'sourceSha256': before,
              'sourcesUnchangedDuringRun': True, 'baselineSourceSha256': BASE_SHA,
              'unchanged196Captures': len(capture_hashes['candidate']), 'captureSha256': capture_hashes['candidate'],
              'realGLES': True, 'fullClassicEngine': True, 'runs': runs,
              'authoredAssetSha256': assets, 'assetsUnchangedDuringRun': True,
              'authoredCaptureSha256': authored_captures, 'authoredPoseCases': 13,
              'scope': 'Published 1.9.6 reproduces invisible bright-layer crops in both production CPU/GLES renderers. Candidate restores all six authored burrow endpoints and seven Dragoon death poses, with both lighting modes, optional material decode, exact CPU/GPU and cold/warm async pixels. Warm valid unlit frames do not repeatedly decode materials. Seven ordinary lit body poses and shared GLES effects/fog match 1.9.6 exactly. Full Classic engine retains exact CPU/GPU pixels and unchanged world/command state.',
              'physicalAndroidTested': False,
              'limits': ['Mesa software GLES validates shader behavior, not phone GPU performance.',
                         'Per-pose pixel checks complement the separate real engine burrow visibility and death timeline tests; this suite does not drive gameplay.']}
    (ROOT / 'validation/normal197-render.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': True, 'unchanged196Captures': report['unchanged196Captures'], 'realGLES': True, 'fullClassicEngine': True}))

if __name__ == '__main__':
    main()
