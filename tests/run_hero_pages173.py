#!/usr/bin/env python3
"""Reproduce exact-button Hero Mixer checks on caller-owned original Poker maps.

The native test seeds quest-token fixtures for exhaustive purchases and separately
checks a purchase using the map's ordinary starting tokens. It does not bypass
requirements, patch map bytes, run recovery mode, or claim a full playthrough.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import datetime
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
MAPS = {
    '7.1.4': '9a527bf55b90ee0abcc0fd6644ee7243304fc2bbb93a5fbe6c590deb9df74d7f',
    '7.1.7': '31a002795ad693351e3dcab301848b18a6aee8eafea023f4a7acb237dc8e8ba3',
}
CORE_FILES = ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')
LIBRARIES = tuple(f'native-libs/{abi}/{name}'
                  for abi in ('arm64-v8a', 'x86_64')
                  for name in ('libopenbw.so', 'libsmacker.so', 'libstardroid_archive.so'))


def sha(path):
    digest = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(block)
    return digest.hexdigest()


def sources(engine):
    paths = {}
    for folder in ('native', 'vendor'):
        for path in (ROOT / folder).rglob('*'):
            if path.is_file():
                paths[str(path.relative_to(ROOT))] = sha(path)
    for path in engine.rglob('*'):
        if path.is_file():
            paths['native-engine/' + str(path.relative_to(engine))] = sha(path)
    for relative in ('tests/native_hero_pages173.cpp', 'tests/run_hero_pages173.py',
                     'tests/native_ums_integration89.cpp'):
        paths[relative] = sha(ROOT / relative)
    return dict(sorted(paths.items()))


def default_compiler():
    ndk = ROOT / '.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++'
    return str(ndk) if ndk.is_file() else (shutil.which('clang++') or 'clang++')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--core', type=Path, required=True, help='Directory containing the three original game MPQs')
    parser.add_argument('--map714', type=Path, required=True)
    parser.add_argument('--map717', type=Path, required=True)
    parser.add_argument('--engine-root', type=Path, default=ROOT / 'native-engine')
    parser.add_argument('--compiler', default=default_compiler(), help='Host-compatible clang++ executable')
    parser.add_argument('--c-compiler', default='gcc', help='Host C compiler for libsmacker')
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/hero-pages173')
    parser.add_argument('--skip-build', action='store_true', help='Reuse only a binary matching this runner\'s source-bound receipt')
    args = parser.parse_args()
    engine = args.engine_root.resolve()
    if not (engine / 'web/sandbox.h').is_file():
        parser.error('Missing prepared engine; run scripts/prepare_native.py or supply --engine-root')
    maps = {'7.1.4': args.map714.resolve(), '7.1.7': args.map717.resolve()}
    for version, path in maps.items():
        if not path.is_file() or sha(path) != MAPS[version]:
            parser.error('Original Poker Defense ' + version + ' map hash differs or file is missing')
    core = args.core.resolve()
    for name in CORE_FILES:
        if not (core / name).is_file():
            parser.error('Missing core archive: ' + name)
    expected_libraries = set(LIBRARIES)
    actual_libraries = {str(path.relative_to(ROOT)) for path in (ROOT / 'native-libs').rglob('*.so')}
    if expected_libraries != actual_libraries:
        parser.error('Expected exactly the six retained native libraries')
    library_before = {name: sha(ROOT / name) for name in LIBRARIES}
    before = sources(engine)
    inputs = {str(path): sha(path) for path in [*maps.values(), *(core / n for n in CORE_FILES)]}
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    binary = out / 'native-hero-pages173'
    receipt = out / 'binary-sources.json'
    steps, runs, errors = [], [], []

    def run(name, command, runtime=None):
        log = out / (name + '.log')
        start = time.monotonic()
        if runtime is not None:
            runtime.mkdir(parents=True, exist_ok=True)
        with log.open('w') as stream:
            process = subprocess.run([str(v) for v in command], cwd=runtime or ROOT,
                                     stdout=stream, stderr=subprocess.STDOUT, timeout=3600)
        result = {'name': name, 'command': [str(v) for v in command], 'exitCode': process.returncode,
                  'seconds': round(time.monotonic() - start, 2), 'log': str(log), 'logSha256': sha(log)}
        print(name, process.returncode, flush=True)
        return result

    try:
        if args.skip_build:
            prior = json.loads(receipt.read_text())
            if prior['sources'] != before or prior['binarySha256'] != sha(binary):
                raise RuntimeError('Stale binary or source receipt; compile again')
        else:
            steps.append(run('compile-smacker', [args.c_compiler, '-O2', '-c',
                                                ROOT / 'vendor/libsmacker/smacker.c', '-o', out / 'smacker.o']))
            if steps[-1]['exitCode']:
                raise RuntimeError('libsmacker compilation failed')
            steps.append(run('compile-native', [args.compiler, '--driver-mode=g++', '--target=x86_64-linux-gnu',
                                                '-std=c++17', '-O1', '-g0', '-pthread',
                                                '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                                                *('-I' + str(engine / d) for d in ('', 'ui', 'web')),
                                                ROOT / 'tests/native_hero_pages173.cpp',
                                                ROOT / 'native/generated/wasm_backend.cpp', out / 'smacker.o',
                                                '-o', binary]))
            if steps[-1]['exitCode']:
                raise RuntimeError('Native compilation failed')
            if sources(engine) != before:
                raise RuntimeError('Sources changed during compilation')
            receipt.write_text(json.dumps({'sources': before, 'binarySha256': sha(binary),
                                           'engineRoot': str(engine), 'compiler': args.compiler,
                                           'compileSteps': steps}, indent=2) + '\n')

        def execute(version):
            row = run('poker-' + version, [binary, core, maps[version]], out / ('runtime-' + version))
            results = [json.loads(line[7:]) for line in Path(row['log']).read_text().splitlines()
                       if line.startswith('RESULT ')]
            row['summary'] = results[0] if len(results) == 1 else {}
            row['mapVersion'] = version
            return row

        with ThreadPoolExecutor(max_workers=2) as pool:
            runs = list(pool.map(execute, MAPS))
        for row in runs:
            summary = row['summary']
            required = {'validationPassed': True, 'pages': 4, 'pageCycles': 3,
                        'controlledPurchases': 23, 'ordinaryStartingTokenPurchases': 1,
                        'exactTokenCosts': True, 'saveRoundtrips': 24, 'stalePageRejected': True,
                        'unfundedPurchaseRejected': True, 'strict': True, 'recoveredOperations': 0,
                        'fullPlaythrough': False}
            if row['exitCode'] or any(summary.get(key) != value for key, value in required.items()):
                errors.append(row['name'] + ' did not pass every required native check')
    except (OSError, ValueError, KeyError, RuntimeError, subprocess.TimeoutExpired) as error:
        errors.append(str(error))

    stable = (sources(engine) == before
              and all(Path(path).is_file() and sha(path) == digest for path, digest in inputs.items())
              and all(sha(ROOT / name) == digest for name, digest in library_before.items()))
    if not stable:
        errors.append('Source files, native libraries, or original assets changed during validation')
    passed = not errors and len(runs) == 2 and {row['mapVersion'] for row in runs} == set(MAPS)
    report = {
        'build': 173, 'engineBuild': 171, 'validationPassed': passed,
        'createdUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'sourceSha256': before, 'inputSha256': inputs, 'retainedNativeLibrarySha256': library_before,
        'sourcesAndInputsUnchanged': stable, 'binarySha256': sha(binary) if binary.exists() else None,
        'binarySourceReceiptSha256': sha(receipt) if receipt.exists() else None,
        'originalMaps': {version: {'sha256': MAPS[version], 'bytes': path.stat().st_size, 'modified': False}
                         for version, path in maps.items()},
        'steps': steps, 'runs': runs, 'errors': errors,
        'fullPlaythrough': False, 'physicalDeviceTested': False,
        'scope': 'Host execution of actual project runtime and strict unchanged original maps. Authored exact-button events navigate four pages and purchase each hero using recipe token fixtures.',
        'limitations': [
            'Exhaustive purchases use explicitly seeded quest-token fixtures; these tokens were not earned through ordinary gameplay.',
            'The separate High Templar purchase uses ordinary starting tokens with no token grant.',
            'This verifies bounded shop actions and save roundtrips, not a full map playthrough or physical Android touch input.',
            'Native libraries are unchanged retained release binaries; the host test is compiled from matching project runtime sources.',
        ],
    }
    dest = ROOT / 'validation/hero-pages173.json'
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'validationPassed': passed, 'report': str(dest), 'errors': errors}))
    return 0 if passed else 1


if __name__ == '__main__':
    raise SystemExit(main())
