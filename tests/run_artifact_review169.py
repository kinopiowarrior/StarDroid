#!/usr/bin/env python3
"""Independent, read-only verification of the final build169 APK and source ZIP.

The resulting receipt is deliberately written after sealing. It binds the final
ZIP hash and must not be included in that ZIP (which would create a hash cycle).
No signing configuration or signing key is read by this verifier.
"""
from pathlib import Path, PurePosixPath
import argparse
import datetime
import hashlib
import json
import os
import re
import stat
import struct
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '39ab69c2b35df98ab3282b981f5578b63b03942456db963ebf99e5e1a3d8b10f'
CERT = '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
PREFIX = 'StarDroid-1.8.27/'
MIN_REPORTS = {
    'android-build169.json', 'android-package169.json', 'signed-package169.json',
    'source-reproduction169.json', 'classic-gpu169.json',
    'classic-gpu-engine-review169.json', 'match-end169.json',
    'room-defeat169.json', 'match-review169.json', 'poker169.json',
    'compatibility169.json', 'eud-capability169.json',
    'casc-conflicts169.json', 'protocol169.json',
}
SECRET_SUFFIXES = {'.p12', '.pfx', '.pkcs12', '.jks', '.keystore', '.key'}
GAME_SUFFIXES = {'.mpq', '.scm', '.scx', '.dds', '.grp', '.rep', '.sav', '.obwsave'}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def sha(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()


def require(value, message):
    if not value:
        raise RuntimeError(message)


def zip_entries(archive):
    infos = archive.infolist()
    require(len(infos) == len({i.filename for i in infos}), 'Duplicate ZIP entry')
    for info in infos:
        p = PurePosixPath(info.filename)
        require(not p.is_absolute() and '..' not in p.parts and '\\' not in info.filename,
                'Unsafe ZIP path')
        require(not stat.S_ISLNK(info.external_attr >> 16), 'ZIP contains a symlink')
    require(archive.testzip() is None, 'ZIP CRC failed')
    return {i.filename: i for i in infos if not i.is_dir()}


def report_source_maps(value):
    if isinstance(value, dict):
        for key, child in value.items():
            if key == 'sourceSha256':
                require(isinstance(child, dict), 'Malformed source binding')
                yield child
            else:
                yield from report_source_maps(child)
    elif isinstance(value, list):
        for child in value:
            yield from report_source_maps(child)


def check_source_content(name, data, unchanged):
    p = PurePosixPath(name)
    require(not any(part.startswith('private') or part in
                    {'.tools', 'build-native', 'signing', 'dist'} for part in p.parts[:-1]),
            'Private/build directory found in source package')
    require(p.suffix.lower() not in SECRET_SUFFIXES | {'.apk'},
            'Signing material or APK found in source package')
    # Match actual PEM delimiters, not mentions of them inside test source.
    require(re.search(br'^-----BEGIN (?:RSA |EC |DSA |OPENSSH |ENCRYPTED )?PRIVATE KEY-----\r?$',
                      data, re.MULTILINE) is None, 'Private key content found in source package')
    if p.suffix.lower() == '.json':
        try:
            value = json.loads(data)
        except (ValueError, UnicodeDecodeError):
            value = None
        if isinstance(value, dict):
            require(not {'keystore', 'storePasswordFile', 'keyPasswordFile'} <= value.keys(),
                    'Private signing configuration found in source package')
    if not unchanged:
        require(p.suffix.lower() not in GAME_SUFFIXES, 'New game/user data found in source package')
        require(data[:4] not in (b'MPQ\x1a', b'MPQ\x1b', b'DDS '),
                'New raw game archive/texture found in source package')


def inspect_elf(data, machine):
    require(len(data) >= 64 and data[:6] == b'\x7fELF\x02\x01', 'Not little-endian ELF64')
    kind, actual_machine = struct.unpack_from('<HH', data, 16)
    require(kind == 3 and actual_machine == machine, 'Wrong ELF library kind/ABI')
    offset = struct.unpack_from('<Q', data, 32)[0]
    size, count = struct.unpack_from('<HH', data, 54)
    require(size >= 56 and offset + size * count <= len(data), 'Invalid ELF program headers')
    loads = 0
    for index in range(count):
        at = offset + index * size
        if struct.unpack_from('<I', data, at)[0] != 1:
            continue
        file_at, address, _, file_size, memory_size, alignment = struct.unpack_from('<QQQQQQ', data, at + 8)
        require(file_size <= memory_size and file_at + file_size <= len(data), 'Invalid ELF load bounds')
        require(alignment >= 16384 and alignment & (alignment - 1) == 0 and
                (address - file_at) % alignment == 0, 'ELF load segment lacks 16 KiB alignment')
        loads += 1
    require(loads > 0, 'ELF library has no load segments')
    return loads


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--source', type=Path, required=True)
    parser.add_argument('--apk', type=Path, required=True)
    parser.add_argument('--required-report', action='append', default=[])
    parser.add_argument('--output', type=Path, default=ROOT / 'validation/independent-review169.json')
    args = parser.parse_args()
    artifact_before = {str(p.resolve()): sha(p) for p in (args.baseline_source, args.source, args.apk)}
    require(sha(args.baseline_source) == BASE_SHA, 'Unexpected baseline source ZIP')
    bindings = {}
    expected_reports = MIN_REPORTS | set(args.required_report)
    with zipfile.ZipFile(args.baseline_source) as archive:
        old = {}
        for name in zip_entries(archive):
            require(name.startswith('StarDroid-1.8.26/'), 'Unexpected baseline prefix')
            old[name.removeprefix('StarDroid-1.8.26/')] = digest(archive.read(name))
    with zipfile.ZipFile(args.source) as source:
        source_entries = zip_entries(source)
        require(all(n.startswith(PREFIX) for n in source_entries), 'Unexpected source root')
        manifest_data = source.read(PREFIX + 'NATIVE-BUILD.json')
        manifest = json.loads(manifest_data)
        require(manifest['version'] == '1.8.27' and manifest['versionCode'] == 169 and
                manifest['baseSourceSha256'] == BASE_SHA, 'Wrong release source manifest')
        for key in ('nativeSimulationVersion', 'nearbyProtocolBuild', 'multiplayerProtocolBuild'):
            require(manifest[key] == 169, 'Wrong simulation/protocol release')
        require(manifest['saveSchema'] == 27, 'Unexpected save schema')
        hashes = manifest['sources']
        require(set(source_entries) == {PREFIX + n for n in hashes} | {PREFIX + 'NATIVE-BUILD.json'},
                'Source ZIP differs from its complete manifest')
        require(set(old) <= set(hashes) | {'NATIVE-BUILD.json'}, 'A baseline file was removed')
        changes = []
        for name, expected in hashes.items():
            data = source.read(PREFIX + name)
            actual = digest(data)
            require(actual == expected, 'Source ZIP hash mismatch: ' + name)
            require((ROOT / name).is_file() and sha(ROOT / name) == expected,
                    'Source ZIP differs from current workspace: ' + name)
            unchanged = actual == old.get(name)
            check_source_content(name, data, unchanged)
            if name in old and name.startswith(('tests/', 'validation/', 'patches/')):
                require(unchanged, 'Historical evidence/patch was changed: ' + name)
            if not unchanged:
                changes.append(name)
        require(sorted(changes) == manifest['changedFiles'], 'Changed-file inventory differs from baseline')
        manifest_reports = manifest['validation']
        require({'validation/' + n for n in expected_reports} <= set(manifest_reports),
                'Required current report missing from release manifest')
        for name, expected in manifest_reports.items():
            data = source.read(PREFIX + name)
            require(digest(data) == expected, 'Manifest report hash mismatch: ' + name)
            report = json.loads(data)
            require(report.get('passed', report.get('validationPassed')) is True, 'Report failed: ' + name)
            for sources in report_source_maps(report):
                for file, bound in sources.items():
                    path = Path(file)
                    path = path if path.is_absolute() else ROOT / path
                    require(path.is_file() and sha(path) == bound, 'Stale report source: ' + file)
                    bindings[str(path.resolve())] = bound
        native = json.loads(source.read(PREFIX + 'validation/android-build169.json'))
        package = json.loads(source.read(PREFIX + 'validation/android-package169.json'))
        signed = json.loads(source.read(PREFIX + 'validation/signed-package169.json'))
        reproduction = json.loads(source.read(PREFIX + 'validation/source-reproduction169.json'))
        require(native['sourceStableDuringBuild'] and package['inputsStableDuringPackaging'] and
                reproduction['sourcesUnchangedDuringReproduction'], 'Unstable build/preparation inputs')
        require(signed == manifest['apk'] and signed['payloadUnchanged'] and
                signed['apkSha256'] == sha(args.apk) and signed['apkBytes'] == args.apk.stat().st_size,
                'Actual APK differs from signed release manifest')
        require(native['libraries'] == manifest['nativeLibraries'], 'Native inventory disagreement')
        require(reproduction['preparedEngineSources'] == manifest['preparedEngineSources'],
                'Prepared engine manifest disagreement')
        for name, bound in reproduction['preparedEngineSources'].items():
            path = ROOT / 'native-engine' / name
            require(sha(path) == bound, 'Prepared engine changed since reproduction')
            bindings[str(path.resolve())] = bound
        for key in ('preparationInputSha256', 'generatedSources'):
            for name, bound in reproduction[key].items():
                require(hashes.get(name) == bound and sha(ROOT / name) == bound,
                        'Reproduction input missing or stale in source ZIP')
        require(sha(ROOT / 'validation/source-reproduction169.log') == reproduction['logSha256'],
                'Reproduction log changed')
        require('validation/independent-review169.json' not in hashes,
                'Final artifact receipt must not be embedded in the ZIP it binds')

    bt = ROOT / '.tools/android-15'
    java = ROOT / '.tools/jdk-17.0.21+9'
    env = dict(os.environ, JAVA_HOME=str(java), PATH=str(java / 'bin') + os.pathsep + os.environ['PATH'])
    result = subprocess.run([str(bt / 'apksigner'), 'verify', '--verbose', '--print-certs', str(args.apk)],
                            env=env, check=True, capture_output=True, text=True)
    signatures = result.stdout
    require(re.findall(r'^Signer #\d+ certificate SHA-256 digest: (\w+)$', signatures, re.MULTILINE) == [CERT],
            'APK signer certificate mismatch')
    for scheme in (2, 3):
        require(f'Verified using v{scheme} scheme (APK Signature Scheme v{scheme}): true' in signatures,
                'APK signature scheme did not verify')
    subprocess.run([str(bt / 'zipalign'), '-c', '-P', '16', '4', str(args.apk)],
                   check=True, capture_output=True)
    badging = subprocess.check_output([str(bt / 'aapt'), 'dump', 'badging', str(args.apk)], text=True)
    for expected in ("name='org.openbw.androidtest'", "versionCode='169'", "versionName='1.8.27'",
                     "sdkVersion:'26'", "targetSdkVersion:'35'"):
        require(expected in badging, 'Actual APK manifest mismatch')
    native_results = {}
    inherited_map_fixtures = []
    expected_libraries = {'lib/' + abi + '/' + name for abi in ('arm64-v8a', 'x86_64')
                          for name in ('libopenbw.so', 'libsmacker.so', 'libstardroid_archive.so')}
    with zipfile.ZipFile(args.apk) as archive, args.apk.open('rb') as raw:
        entries = zip_entries(archive)
        require(set(entries) == set(package['unsignedPayload']), 'APK payload inventory changed during signing')
        require({n for n in entries if n.startswith('lib/')} == expected_libraries, 'Unexpected APK library inventory')
        for name, info in entries.items():
            data = archive.read(name)
            expected = package['unsignedPayload'][name]
            require(len(data) == expected['bytes'] and digest(data) == expected['sha256'], 'APK payload changed')
            require(PurePosixPath(name).suffix.lower() not in SECRET_SUFFIXES,
                    'Signing material found in APK')
            if PurePosixPath(name).suffix.lower() in GAME_SUFFIXES:
                source_asset = 'app/src/main/' + name
                require(name.startswith('assets/') and old.get(source_asset) == digest(data),
                        'New raw game/user data found in APK')
                inherited_map_fixtures.append(name)
            if name in expected_libraries:
                require(info.compress_type == zipfile.ZIP_STORED, 'APK native library is compressed')
                raw.seek(info.header_offset)
                header = raw.read(30)
                require(header[:4] == b'PK\x03\x04', 'Invalid APK local entry header')
                name_len, extra_len = struct.unpack_from('<HH', header, 26)
                require((info.header_offset + 30 + name_len + extra_len) % 16384 == 0,
                        'APK native library file data is not 16 KiB aligned')
                local_name = 'native-libs/' + name.removeprefix('lib/')
                require(native['libraries'].get(local_name) == digest(data) and
                        hashes[local_name] == digest(data) and sha(ROOT / local_name) == digest(data),
                        'APK/native build/source ZIP libraries differ')
                machine = 183 if '/arm64-v8a/' in name else 62
                native_results[name] = {'sha256': digest(data), 'loadSegments': inspect_elf(data, machine),
                                        'stored': True, 'zipAligned16KiB': True, 'elfAligned16KiB': True}
    require(artifact_before == {p: sha(p) for p in artifact_before}, 'Release artifacts changed during review')
    require(all(sha(p) == h for p, h in bindings.items()), 'Bound source changed during artifact review')
    require(all(sha(ROOT / p) == h for p, h in hashes.items()), 'Packaged workspace changed during review')
    report = {'passed': True, 'build': 169, 'createdUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
              'baselineSourceSha256': BASE_SHA, 'sourceZipSha256': sha(args.source), 'apkSha256': sha(args.apk),
              'sourceManifestSha256': digest(manifest_data), 'sourceFiles': len(hashes) + 1,
              'baselineFilesPreserved': len(old), 'changedFiles': changes,
              'requiredReports': sorted(expected_reports), 'reports': manifest_reports,
              'validatedSourceBindings': len(bindings), 'recursiveReportBindingsVerified': True,
              'certificateSha256': CERT, 'apkV2Verified': True, 'apkV3Verified': True,
              'libraries': native_results, 'historicalEvidenceUnchanged': True,
              'noSigningConfigurationOrKeysPackaged': True, 'noNewRawGameOrUserDataPackaged': True,
              'unchangedBaselineGameFixtures': inherited_map_fixtures,
              'artifactsStableDuringReview': True,
              'sourceSha256': {n: sha(ROOT / n) for n in
                               ('tests/run_artifact_review169.py', 'scripts/sign_release169.py', 'scripts/seal_release169.py')},
              'physicalDeviceTested': False,
              'scope': 'Independent final-byte signature, manifest, payload, native ABI/alignment, source ZIP/baseline, historical evidence, report freshness and data-exclusion audit. No signing secrets read.'}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': True, 'sourceFiles': report['sourceFiles'], 'sourceBindings': len(bindings),
                      'nativeLibraries': len(native_results), 'sourceZipSha256': report['sourceZipSha256'],
                      'apkSha256': report['apkSha256']}))


if __name__ == '__main__':
    main()
