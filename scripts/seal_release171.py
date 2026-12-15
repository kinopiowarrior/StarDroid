#!/usr/bin/env python3
"""Package release171 only after current source-bound checks and APK verification."""
from pathlib import Path
import argparse, datetime, hashlib, importlib.util, json, re, zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '982880438253e6e044fa91ef0b7d2cb7d2206f81d998bd1e25d4a0d319c089a3'
REQUIRED = {'android-build171.json', 'android-package171.json', 'signed-package171.json',
            'source-reproduction171.json', 'scope171.json', 'bundled-maps171.json', 'poker171.json', 'poker-combat171.json',
            'eud-capability171.json', 'compatibility171.json', 'eud-profile171.json', 'eud-defaults171.json', 'profile-review171.json', 'independent-review171.json'}
ALLOWED_REMOVALS = {
    'app/src/main/assets/ums/' + name for name in (
        'EclecticDefense_v1.scx', 'ZergObstacleCourse_v1.scx',
        'TerranObstacleCourse_v1.scx', 'StarDroid_UmsLightsStackingLab.scx',
        'StarDroid_UmsNamesTextCarrierLab.scx')}

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def load(name):
    return json.loads((ROOT / name).read_text())

def inventory(directory):
    return {p.relative_to(directory).as_posix(): sha(p)
            for p in sorted(directory.rglob('*')) if p.is_file()}

def build_inputs(script):
    # Import only the trusted working-tree wrapper, never a packaged source file.
    spec = importlib.util.spec_from_file_location(script, ROOT / 'scripts' / (script + '.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.inputs()

def verify_source_bindings(value, baseline_hashes):
    if isinstance(value, dict):
        for key, child in value.items():
            if key == 'baselineSourceSha256' and isinstance(child, dict):
                for name, digest in child.items():
                    assert baseline_hashes.get(name) == digest, 'Baseline report input differs from pinned archive: ' + name
            elif key in ('sourceSha256', 'preparationInputSha256', 'generatedSources') and isinstance(child, dict):
                for name, digest in child.items():
                    target = Path(name)
                    assert not target.is_absolute() and '..' not in target.parts and '\\' not in name, 'Nonportable report input: ' + name
                    target = ROOT / target
                    assert target.resolve().is_relative_to(ROOT.resolve()), 'External report input: ' + name
                    assert target.is_file() and sha(target) == digest, 'Stale report input: ' + str(target)
            else:
                verify_source_bindings(child, baseline_hashes)
    elif isinstance(value, list):
        for child in value:
            verify_source_bindings(child, baseline_hashes)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--apk', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--required-report', action='append', default=[])
    args = parser.parse_args()
    assert sha(args.baseline_source) == BASE_SHA
    with zipfile.ZipFile(args.baseline_source) as archive:
        old = {n.removeprefix('StarDroid-1.8.28/'): hashlib.sha256(archive.read(n)).hexdigest()
               for n in archive.namelist() if not n.endswith('/')}
        baseline_manifest = json.loads(archive.read('StarDroid-1.8.28/NATIVE-BUILD.json'))
    baseline_hashes = {**old, **{'native-engine/' + name: digest
                              for name, digest in baseline_manifest['preparedEngineSources'].items()}}
    removed = {n for n in old if not (ROOT / n).is_file()}
    assert removed <= ALLOWED_REMOVALS, 'Unapproved source deletion: ' + repr(removed - ALLOWED_REMOVALS)
    maps_report = load('validation/bundled-maps171.json')
    assert removed == set(maps_report['removedFiles']), 'Map removal receipt differs from actual deleted files'
    # Historical checks remain evidence for their original build, never rewritten as new passes.
    history = {n for n in old if n.startswith(('tests/', 'validation/', 'patches/'))}
    assert all(sha(ROOT / n) == old[n] for n in history), 'Historical evidence or patch changed'
    found = {p.name for p in (ROOT / 'validation').glob('*171.json')}
    required = REQUIRED | set(args.required_report)
    assert required <= found, 'Missing current reports: ' + repr(required - found)
    reports = {}
    for name in sorted(required):
        report = load('validation/' + name)
        assert report.get('passed', report.get('validationPassed')) is True, 'Failed report: ' + name
        verify_source_bindings(report, baseline_hashes)
        reports['validation/' + name] = sha(ROOT / 'validation' / name)
    native = load('validation/android-build171.json')
    package = load('validation/android-package171.json')
    signed = load('validation/signed-package171.json')
    repro = load('validation/source-reproduction171.json')
    assert native['sourceStableDuringBuild'] and repro['sourcesUnchangedDuringReproduction']
    assert package['inputsStableDuringPackaging'] and signed['payloadUnchanged']
    assert native['sourceSha256'] == build_inputs('build_native171'), 'Native input inventory changed after build'
    assert package['sourceSha256'] == build_inputs('package_release171'), 'Package input inventory changed after build'
    assert repro['preparedEngineSources'] == inventory(ROOT / 'native-engine'), 'Prepared engine inventory changed after reproduction'
    generated = {p.relative_to(ROOT).as_posix(): sha(p)
                 for p in sorted((ROOT / 'native/generated').glob('*.cpp'))}
    assert repro['generatedSources'] == generated, 'Generated wrapper inventory changed after reproduction'
    recipe_names = {'UPSTREAM.json', 'CAMPAIGN-BUILD.json', 'scripts/prepare_native.py',
                    'scripts/prepare_presentation.py', 'scripts/prepare_feedback.py',
                    'scripts/verify_reproduction171.py', load('UPSTREAM.json')['source_archive']['file']}
    recipe_names.update(p.relative_to(ROOT).as_posix() for p in (ROOT / 'patches').glob('*.patch'))
    assert repro['preparationInputSha256'] == {name: sha(ROOT / name) for name in recipe_names}, 'Preparation recipe inventory changed'
    expected_libraries = {'native-libs/' + abi + '/' + name
                          for abi in ('arm64-v8a', 'x86_64')
                          for name in ('libopenbw.so', 'libsmacker.so', 'libstardroid_archive.so')}
    assert set(native['libraries']) == expected_libraries, 'Unexpected native library inventory'
    assert signed['unsignedApkSha256'] == package['unsignedApkSha256'], 'Signing receipt refers to another package'
    assert signed['certificateSha256'] == '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
    assert signed['apkSha256'] == sha(args.apk) and signed['apkBytes'] == args.apk.stat().st_size
    for name, digest in native['libraries'].items():
        assert sha(ROOT / name) == digest, 'Stale native library'
    for name, digest in repro['preparedEngineSources'].items():
        assert sha(ROOT / 'native-engine' / name) == digest, 'Stale generated engine'
    for name, digest in repro['preparationInputSha256'].items():
        assert sha(ROOT / name) == digest, 'Stale engine recipe'
    with zipfile.ZipFile(args.apk) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(set(archive.namelist()))
        assert {n for n in archive.namelist() if n.lower().endswith(('.scm', '.scx'))} == {'assets/native/weave.scx'}
        assert set(archive.namelist()) == set(package['unsignedPayload'])
        for name, record in package['unsignedPayload'].items():
            content = archive.read(name)
            assert len(content) == record['bytes'] and hashlib.sha256(content).hexdigest() == record['sha256']
        for name, digest in native['libraries'].items():
            assert hashlib.sha256(archive.read('lib/' + name.removeprefix('native-libs/'))).hexdigest() == digest
    source = set(old) - removed
    for directory in ('app', 'native', 'native-libs', 'vendor', 'third_party', 'patches', 'scripts', 'tests', 'validation', 'docs'):
        source.update(str(p.relative_to(ROOT)) for p in (ROOT / directory).rglob('*')
                      if p.is_file() and '__pycache__' not in p.parts and p.suffix != '.pyc')
    source.update({'BUILD-1.8.29.txt', 'VALIDATION.md'})
    source.discard('NATIVE-BUILD.json')
    for name in source:
        path = ROOT / name
        assert path.is_file() and not path.is_symlink() and path.resolve().is_relative_to(ROOT.resolve())
        assert not any(p.startswith('private') or p in ('.tools', 'build-native', 'signing', 'dist') for p in Path(name).parts[:-1]), 'Private/build directory in source: ' + name
        assert path.suffix.lower() not in ('.p12', '.pfx', '.pkcs12', '.jks', '.keystore', '.key', '.apk')
        if path.suffix.lower() in ('.mpq', '.scm', '.scx', '.dds', '.rep', '.sav', '.obwsave'):
            assert name in old and sha(path) == old[name], 'New user/private data in source: ' + name
    changes = sorted(n for n in source if n not in old or sha(ROOT / n) != old[n])
    def number(path, pattern):
        match = re.search(pattern, (ROOT / path).read_text())
        assert match, 'Missing compatibility marker: ' + path
        return int(match[1])
    compatibility = {
        'nativeSimulationVersion': number('native/replay.h', r'ENGINE\s*=\s*(\d+)'),
        'nearbyProtocolBuild': number('app/src/main/java/org/openbw/androidtest/NearbyProtocol.java', r'BUILD\s*=\s*(\d+)'),
        'multiplayerProtocolBuild': number('app/src/main/java/org/openbw/androidtest/RoomProtocol.java', r'BUILD\s*=\s*(\d+)'),
        'saveSchema': number('native/save_state.h', r'uint64_t\s+version\s*=\s*(\d+)')}
    assert load('validation/scope171.json')['compatibility'] == compatibility, 'Compatibility receipt disagrees with final sources'
    manifest = {'projectName': 'StarDroid', 'version': '1.8.29', 'versionCode': 171,
                'buildDate': datetime.datetime.now(datetime.timezone.utc).isoformat(),
                'baseSourceSha256': BASE_SHA, **compatibility,
                'readableSaveSchemas': {'minimum': 1, 'maximum': compatibility['saveSchema']},
                'apk': signed, 'nativeLibraries': native['libraries'], 'validation': reports,
                'preparedEngineSources': repro['preparedEngineSources'], 'changedFiles': changes, 'removedFiles': sorted(removed),
                'sources': {n: sha(ROOT / n) for n in sorted(source)},
                'limitations': ['No physical Android GPU, battery, touch or two-phone radio test.',
                                'Poker progress is bounded by validation/poker171.json; no full playthrough is implied.']}
    (ROOT / 'NATIVE-BUILD.json').write_text(json.dumps(manifest, indent=2) + '\n')
    source.add('NATIVE-BUILD.json')
    hashes = {**manifest['sources'], 'NATIVE-BUILD.json': sha(ROOT / 'NATIVE-BUILD.json')}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for name in sorted(source):
            archive.write(ROOT / name, 'StarDroid-1.8.29/' + name)
    with zipfile.ZipFile(args.output) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(hashes)
        for name, digest in hashes.items():
            assert hashlib.sha256(archive.read('StarDroid-1.8.29/' + name)).hexdigest() == digest
    print(json.dumps({'passed': True, 'files': len(hashes), 'changedFiles': changes, 'removedFiles': sorted(removed),
                      'sourceZipSha256': sha(args.output), 'apkSha256': sha(args.apk)}))

if __name__ == '__main__':
    main()
