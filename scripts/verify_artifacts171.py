#!/usr/bin/env python3
"""Verify release171 archives without extracting or trusting the working tree."""
from pathlib import Path, PurePosixPath
import argparse
import hashlib
import json
import os
import re
import struct
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[1]
PREFIX = 'StarDroid-1.8.29/'
CERT = '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
BASE_SHA = '982880438253e6e044fa91ef0b7d2cb7d2206f81d998bd1e25d4a0d319c089a3'
REQUIRED = {'android-build171.json', 'android-package171.json', 'signed-package171.json',
            'source-reproduction171.json', 'scope171.json', 'bundled-maps171.json', 'poker171.json', 'poker-combat171.json',
            'eud-capability171.json', 'compatibility171.json', 'eud-profile171.json', 'eud-defaults171.json', 'profile-review171.json', 'independent-review171.json'}
NATIVE_INPUTS = {'UPSTREAM.json', 'CAMPAIGN-BUILD.json', 'scripts/prepare_native.py',
                 'scripts/prepare_presentation.py', 'scripts/prepare_feedback.py',
                 'scripts/build_native_engine.py', 'scripts/build_vpx.py',
                 'scripts/build_unrar.py', 'scripts/build_native171.py'}
PACKAGE_INPUTS = {'scripts/package_android_offline.py', 'scripts/package_release171.py',
                  'vendor/libsmacker/COPYING', 'vendor/libsmacker/NOTICE.txt'}
ALLOWED_REMOVALS = {
    'app/src/main/assets/ums/' + name for name in (
        'EclecticDefense_v1.scx', 'ZergObstacleCourse_v1.scx',
        'TerranObstacleCourse_v1.scx', 'StarDroid_UmsLightsStackingLab.scx',
        'StarDroid_UmsNamesTextCarrierLab.scx')}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def inventory(archive, prefix=''):
    names = archive.namelist()
    assert len(names) == len(set(names)), 'Duplicate archive entries'
    assert archive.testzip() is None, 'Corrupt archive'
    result = {}
    for name in names:
        assert name.startswith(prefix), 'Unexpected archive root: ' + name
        relative = name[len(prefix):]
        path = PurePosixPath(relative)
        assert not path.is_absolute() and '..' not in path.parts and '\\' not in relative, 'Unsafe archive path'
        if name.endswith('/'):
            continue
        mode = archive.getinfo(name).external_attr >> 16
        assert mode & 0o170000 != 0o120000, 'Archive contains a symlink'
        data = archive.read(name)
        result[relative] = {'bytes': len(data), 'sha256': digest(data)}
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, required=True)
    parser.add_argument('--apk', type=Path, required=True)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    assert digest(args.baseline_source.read_bytes()) == BASE_SHA
    with zipfile.ZipFile(args.baseline_source) as archive:
        baseline = inventory(archive, 'StarDroid-1.8.28/')
        baseline_manifest = json.loads(archive.read('StarDroid-1.8.28/NATIVE-BUILD.json'))
    baseline_hashes = {**{name: item['sha256'] for name, item in baseline.items()},
                       **{'native-engine/' + name: expected
                          for name, expected in baseline_manifest['preparedEngineSources'].items()}}
    with zipfile.ZipFile(args.source) as source, zipfile.ZipFile(args.apk) as apk:
        files = inventory(source, PREFIX)
        payload = inventory(apk)

        def read_json(name):
            return json.loads(source.read(PREFIX + name))

        manifest = read_json('NATIVE-BUILD.json')
        assert (manifest['version'], manifest['versionCode']) == ('1.8.29', 171)
        assert manifest['baseSourceSha256'] == BASE_SHA
        assert set(files) == set(manifest['sources']) | {'NATIVE-BUILD.json'}, 'Source inventory mismatch'
        for name, expected in manifest['sources'].items():
            assert files[name]['sha256'] == expected, 'Source hash mismatch: ' + name
        removed = set(baseline) - set(files)
        assert removed == set(manifest['removedFiles']) and removed <= ALLOWED_REMOVALS
        changed = sorted(name for name in files if name != 'NATIVE-BUILD.json'
                         and (name not in baseline or files[name] != baseline[name]))
        assert manifest['changedFiles'] == changed, 'Source change inventory mismatch'
        maps = read_json('validation/bundled-maps171.json')
        assert maps['passed'] and removed == set(maps['removedFiles'])
        for name in baseline:
            if name.startswith(('tests/', 'validation/', 'patches/')):
                assert files[name] == baseline[name], 'Historical evidence changed: ' + name
        for name in files:
            path = PurePosixPath(name)
            assert not any(p.startswith('private') or p in ('.tools', 'build-native', 'signing', 'dist') for p in path.parts[:-1])
            assert path.suffix.lower() not in ('.p12', '.pfx', '.pkcs12', '.jks', '.keystore', '.key', '.apk')
            if path.suffix.lower() in ('.mpq', '.scm', '.scx', '.dds', '.rep', '.sav', '.obwsave'):
                assert name in baseline and files[name] == baseline[name], 'Unexpected data in source: ' + name
        assert {'validation/' + name for name in REQUIRED} <= set(manifest['validation']), 'Missing required current validation'
        package = read_json('validation/android-package171.json')
        signed = read_json('validation/signed-package171.json')
        native = read_json('validation/android-build171.json')
        repro = read_json('validation/source-reproduction171.json')
        assert repro['preparedEngineSources'] == manifest['preparedEngineSources'], 'Prepared engine inventories disagree'
        source_hashes = {name: item['sha256'] for name, item in files.items()}
        for name, expected in repro['preparedEngineSources'].items():
            path = PurePosixPath(name)
            assert not path.is_absolute() and '..' not in path.parts and '\\' not in name
            source_hashes['native-engine/' + name] = expected

        def verify_source_bindings(value):
            if isinstance(value, dict):
                for key, child in value.items():
                    if key == 'baselineSourceSha256' and isinstance(child, dict):
                        for name, expected in child.items():
                            assert baseline_hashes.get(name) == expected, 'Baseline report input differs from pinned archive: ' + name
                    elif key in ('sourceSha256', 'preparationInputSha256', 'generatedSources') and isinstance(child, dict):
                        for name, expected in child.items():
                            path = PurePosixPath(name)
                            assert not path.is_absolute() and '..' not in path.parts and '\\' not in name, 'Nonportable report input: ' + name
                            assert source_hashes.get(name) == expected, 'Stale archived report input: ' + name
                    else:
                        verify_source_bindings(child)
            elif isinstance(value, list):
                for child in value:
                    verify_source_bindings(child)

        for name, expected in manifest['validation'].items():
            assert files[name]['sha256'] == expected
            report = read_json(name)
            assert report.get('passed', report.get('validationPassed')) is True
            verify_source_bindings(report)
        native_inputs = {name: expected for name, expected in source_hashes.items()
                         if name.startswith(('native/', 'native-engine/', 'vendor/', 'third_party/', 'patches/'))
                         or name in NATIVE_INPUTS}
        package_inputs = {name: expected for name, expected in source_hashes.items()
                          if name.startswith(('app/', 'native-libs/')) or name in PACKAGE_INPUTS}
        assert native['sourceSha256'] == native_inputs, 'Native build input inventory mismatch'
        assert package['sourceSha256'] == package_inputs, 'Package input inventory mismatch'
        generated = {name: expected for name, expected in source_hashes.items()
                     if PurePosixPath(name).parent.as_posix() == 'native/generated' and name.endswith('.cpp')}
        assert repro['generatedSources'] == generated, 'Generated wrapper inventory mismatch'
        recipe_names = {'UPSTREAM.json', 'CAMPAIGN-BUILD.json', 'scripts/prepare_native.py',
                        'scripts/prepare_presentation.py', 'scripts/prepare_feedback.py',
                        'scripts/verify_reproduction171.py', read_json('UPSTREAM.json')['source_archive']['file']}
        recipe_names.update(name for name in files if PurePosixPath(name).parent.as_posix() == 'patches' and name.endswith('.patch'))
        assert repro['preparationInputSha256'] == {name: source_hashes[name] for name in recipe_names}, 'Preparation recipe inventory mismatch'
        assert repro['patches'] == {name: source_hashes[name] for name in recipe_names if name.startswith('patches/')}
        assert native['sourceStableDuringBuild'] and repro['sourcesUnchangedDuringReproduction']
        assert package['inputsStableDuringPackaging'] and signed['payloadUnchanged']
        assert signed['unsignedApkSha256'] == package['unsignedApkSha256'], 'Signing receipt refers to another package'
        compatibility = {}
        for key, name, pattern in (
                ('nativeSimulationVersion', 'native/replay.h', r'ENGINE\s*=\s*(\d+)'),
                ('nearbyProtocolBuild', 'app/src/main/java/org/openbw/androidtest/NearbyProtocol.java', r'BUILD\s*=\s*(\d+)'),
                ('multiplayerProtocolBuild', 'app/src/main/java/org/openbw/androidtest/RoomProtocol.java', r'BUILD\s*=\s*(\d+)'),
                ('saveSchema', 'native/save_state.h', r'uint64_t\s+version\s*=\s*(\d+)')):
            match = re.search(pattern, source.read(PREFIX + name).decode('utf-8'))
            assert match, 'Missing compatibility marker: ' + name
            compatibility[key] = int(match[1])
        assert read_json('validation/scope171.json')['compatibility'] == compatibility
        assert all(manifest[key] == value for key, value in compatibility.items()), 'Compatibility manifest mismatch'
        assert payload == package['unsignedPayload'], 'APK payload differs from packaging receipt'
        assert signed['apkSha256'] == digest(args.apk.read_bytes())
        assert signed['apkBytes'] == args.apk.stat().st_size
        assert signed == manifest['apk'] and signed['certificateSha256'] == CERT
        bundled_maps = sorted(n for n in payload if n.lower().endswith(('.scm', '.scx')))
        assert bundled_maps == ['assets/native/weave.scx']
        expected_libraries = {'native-libs/' + abi + '/' + name
                              for abi in ('arm64-v8a', 'x86_64')
                              for name in ('libopenbw.so', 'libsmacker.so', 'libstardroid_archive.so')}
        assert set(native['libraries']) == expected_libraries
        assert manifest['nativeLibraries'] == native['libraries']
        assert {name for name in payload if name.startswith('lib/')} == {'lib/' + name.removeprefix('native-libs/') for name in expected_libraries}
        libraries = {}
        for name, expected in native['libraries'].items():
            apk_name = 'lib/' + name.removeprefix('native-libs/')
            assert files[name]['sha256'] == expected, 'Archived native library differs from APK: ' + name
            assert payload[apk_name]['sha256'] == expected
            data = apk.read(apk_name)
            assert data[:6] == b'\x7fELF\x02\x01'
            phoff = struct.unpack_from('<Q', data, 32)[0]
            entsize, count = struct.unpack_from('<HH', data, 54)
            assert entsize >= 56 and phoff + count * entsize <= len(data)
            loads = 0
            for index in range(count):
                entry = phoff + index * entsize
                if struct.unpack_from('<I', data, entry)[0] == 1:
                    offset, address = struct.unpack_from('<QQ', data, entry + 8)
                    alignment = struct.unpack_from('<Q', data, entry + 48)[0]
                    assert alignment >= 16384 and (address - offset) % 16384 == 0
                    loads += 1
            assert loads
            libraries[apk_name] = expected
        assert len(libraries) == 6
    java = ROOT / '.tools/jdk-17.0.21+9'
    bt = ROOT / '.tools/android-15'
    env = dict(os.environ, JAVA_HOME=str(java), PATH=str(java / 'bin') + os.pathsep + os.environ['PATH'])
    verified = subprocess.check_output([str(bt / 'apksigner'), 'verify', '--verbose', '--print-certs', str(args.apk)], env=env, text=True)
    assert 'certificate SHA-256 digest: ' + CERT in verified
    assert all(f'Verified using v{v} scheme (APK Signature Scheme v{v}): true' in verified for v in (2, 3))
    subprocess.run([str(bt / 'zipalign'), '-c', '-P', '16', '4', str(args.apk)], check=True, capture_output=True)
    badging = subprocess.check_output([str(bt / 'aapt'), 'dump', 'badging', str(args.apk)], text=True)
    assert all(s in badging for s in ("name='org.openbw.androidtest'", "versionCode='171'", "versionName='1.8.29'", "sdkVersion:'26'", "targetSdkVersion:'35'"))
    report = {'passed': True, 'build': 171, 'sourceFiles': len(files), 'apkEntries': len(payload),
              'sourceZipSha256': digest(args.source.read_bytes()), 'apkSha256': digest(args.apk.read_bytes()),
              'bundledMaps': bundled_maps, 'removedFiles': sorted(removed), 'nativeLibraries': libraries,
              'certificateSha256': CERT, 'v2': True, 'v3': True, 'alignment16KiB': True,
              'physicalDeviceTested': False}
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report))


if __name__ == '__main__':
    main()
