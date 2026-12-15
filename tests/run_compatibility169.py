#!/usr/bin/env python3
"""Export with unmodified168, then compare actual169 save/replay continuations."""
from pathlib import Path
import argparse, datetime, hashlib, json, shlex, subprocess, sys, time, zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '39ab69c2b35df98ab3282b981f5578b63b03942456db963ebf99e5e1a3d8b10f'

def sha(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as f:
        for block in iter(lambda: f.read(1024 * 1024), b''): h.update(block)
    return h.hexdigest()

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline', type=Path, required=True)
    p.add_argument('--baseline-archive', type=Path, required=True)
    p.add_argument('--data', type=Path, required=True)
    p.add_argument('--phase', choices=('export', 'verify', 'all'), default='all')
    p.add_argument('--compiler', default=str(ROOT / '.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++'))
    a = p.parse_args(); baseline = a.baseline.resolve()
    assert sha(a.baseline_archive) == BASE_SHA, 'Baseline archive differs from delivered168'
    out = ROOT / 'build-native/compatibility169'; out.mkdir(parents=True, exist_ok=True)
    fixtures = out / 'fixtures'; artifacts = out / 'artifacts'; steps = []
    inputs = {str((a.data / n).resolve()): sha(a.data / n) for n in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')}

    def run(label, command, timeout=1800):
        command = list(map(str, command)); log = out / (label + '.log'); started = time.monotonic()
        with log.open('w') as f: result = subprocess.run(command, cwd=ROOT, stdout=f, stderr=subprocess.STDOUT, timeout=timeout)
        content = log.read_text(errors='replace')
        steps.append({'name': label, 'command': command, 'returnCode': result.returncode,
                      'seconds': round(time.monotonic() - started, 3), 'logSha256': sha(log)})
        if result.returncode: raise RuntimeError(label + ' failed: ' + content[-6000:])
        print(label + ' PASS', flush=True); return content

    def build(stage, label, is_baseline):
        include = ['-I' + str(stage / path) for path in ('native-engine', 'native-engine/ui', 'native-engine/web')]
        flags = ['--target=x86_64-linux-gnu', '-std=c++17', '-O1', '-g0', '-pthread',
                 '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                 '-DSTARDROID_COMPAT_RUNTIME="' + str(stage / 'native/runtime.cpp') + '"']
        if not is_baseline: flags += ['-DSTARDROID_COMPAT_CANDIDATE=1']
        units = [ROOT / 'tests/native_compatibility169.cpp', stage / 'native/generated/wasm_backend.cpp']
        deps = run(label + '-deps', [a.compiler, *flags, *include, '-MM', *units])
        sources = {}
        for line in deps.replace('\\\n', ' ').splitlines():
            for name in shlex.split(line.partition(':')[2]):
                path = Path(name); path = path if path.is_absolute() else ROOT / path
                if path.is_file(): sources[str(path.resolve())] = sha(path)
        sources[str(stage / 'vendor/libsmacker/smacker.c')] = sha(stage / 'vendor/libsmacker/smacker.c')
        sources[str(ROOT / 'tests/create_compatibility169.py')] = sha(ROOT / 'tests/create_compatibility169.py')
        if is_baseline:
            with zipfile.ZipFile(a.baseline_archive) as z:
                manifest = json.loads(z.read('StarDroid-1.8.26/NATIVE-BUILD.json'))
                for name, digest in sources.items():
                    path = Path(name)
                    if not path.is_relative_to(baseline): continue
                    rel = str(path.relative_to(baseline))
                    if rel.startswith('native-engine/'):
                        expected = manifest['preparedEngineSources'][rel.removeprefix('native-engine/')]
                    else: expected = hashlib.sha256(z.read('StarDroid-1.8.26/' + rel)).hexdigest()
                    assert expected == digest, 'Immutable baseline changed: ' + name
        translated = []
        for index, unit in enumerate(units):
            pp = out / (label + '-' + str(index) + '.ii')
            run(label + '-preprocess' + str(index), [a.compiler, *flags, *include, '-E', unit, '-o', pp])
            translated.append(pp)
        assert all(sha(n) == d for n, d in sources.items()), 'Source changed while freezing compiler inputs'
        obj = out / (label + '-smacker.o'); run(label + '-smacker', ['gcc', '-O2', '-c', stage / 'vendor/libsmacker/smacker.c', '-o', obj])
        binary = out / label
        run(label + '-build', [a.compiler, '--target=x86_64-linux-gnu', '-std=c++17', '-O1', '-g0', '-pthread', *translated, obj, '-o', binary])
        assert all(sha(n) == d for n, d in sources.items()), 'Source changed during compilation'
        return {'sourceSha256': sources, 'binarySha256': sha(binary),
                'preprocessedSha256': {str(n): sha(n) for n in translated},
                'compilerSha256': sha(a.compiler), 'baselineArchiveSha256': BASE_SHA if is_baseline else None}, binary

    if a.phase in ('export', 'all'):
        run('create-fixtures', [sys.executable, ROOT / 'tests/create_compatibility169.py', fixtures])
        proof, binary = build(baseline, 'baseline168', True)
        output = run('export168', [binary, 'export', a.data.resolve(), fixtures, artifacts]); print(output, end='')
        proof.update({'passed': True, 'sourceEngine': 168, 'schema': 26, 'inputSha256': inputs,
                      'fixtures': {p.name: sha(p) for p in fixtures.iterdir() if p.is_file()},
                      'artifacts': {p.name: sha(p) for p in artifacts.iterdir() if p.is_file()}, 'steps': steps})
        assert all(sha(n) == d for n, d in inputs.items()), 'Original game archives changed'
        (out / 'export168.json').write_text(json.dumps(proof, indent=2) + '\n')

    if a.phase in ('verify', 'all'):
        # Never leave an older successful receipt behind after a failed rerun.
        (ROOT / 'validation/compatibility169.json').unlink(missing_ok=True)
        exported = json.loads((out / 'export168.json').read_text())
        assert exported['passed'] and exported['baselineArchiveSha256'] == BASE_SHA
        assert exported['inputSha256'] == inputs
        for n, d in exported['sourceSha256'].items(): assert sha(n) == d, 'Exporter input changed: ' + n
        for n, d in exported['fixtures'].items(): assert sha(fixtures / n) == d
        for n, d in exported['artifacts'].items(): assert sha(artifacts / n) == d
        proof, binary = build(ROOT, 'candidate169', False)
        output = run('verify169', [binary, 'verify', a.data.resolve(), fixtures, artifacts]); print(output, end='')
        summary = json.loads(next(line[7:] for line in output.splitlines() if line.startswith('RESULT ')))
        assert summary['passed'] and all(sha(n) == d for n, d in proof['sourceSha256'].items())
        assert all(sha(n) == d for n, d in inputs.items())
        report = {'passed': True, 'build': 169, 'createdUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
                  'baselineSourceSha256': BASE_SHA, 'baselineExport': exported, 'compiled': proof,
                  'sourceStableDuringRun': True, 'inputSha256': inputs, 'results': summary,
                  'steps': steps, 'limitations': ['Host native runtime with caller-owned game archives; no physical Android test.',
                  'Two original CC0 fixtures establish targeted168 continuation; not every EUD map or historical engine.']}
        (ROOT / 'validation/compatibility169.json').write_text(json.dumps(report, indent=2) + '\n')

if __name__ == '__main__':
    try:
        main()
    except Exception as error:
        report = {'passed': False, 'build': 169,
                  'createdUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
                  'error': str(error) or type(error).__name__,
                  'scope': 'The attempted run did not seal successfully; no current compatibility pass is claimed.'}
        (ROOT / 'validation/compatibility169.json').write_text(json.dumps(report, indent=2) + '\n')
        raise
