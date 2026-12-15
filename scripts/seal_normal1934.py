#!/usr/bin/env python3
"""Seal the normal Android source against its predecessor archive and signed APK."""
import argparse
import hashlib
import json
import stat
import zipfile
from pathlib import Path

from build_test215 import native_inputs, native_libraries, payload
from distribution_notices import check_apk_notices, check_source_archive

ROOT = Path(__file__).resolve().parents[1]
BASE_HASH = 'fd6ffe6f8356e580ab135cb143ef0d290d1e80ff01475a427b48e36f8aa9d2e9'
NATIVE = 'NATIVE-BUILD.json'
SNAPSHOT = 'SOURCE-SNAPSHOT.json'


def digest(data):
    return hashlib.sha256(data).hexdigest()


def file_hash(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def save_json(name, obj):
    (ROOT / name).write_text(json.dumps(obj, indent=2) + '\n')


def read_json(name):
    return json.loads((ROOT / name).read_bytes())


def seal(base, apk, output, version='1.9.34', build=215, previous_version='1.9.33',
         previous_build=214, base_hash=BASE_HASH, additions_tag='1934',
         engine_build=207, room_build=207, nearby_build=207, save_schema=34):
    label = f'StarDroid-{version}'
    base_label = f'StarDroid-{previous_version}'
    if file_hash(base) != base_hash:
        raise ValueError(f'Provide the verified {base_label} source ZIP.')
    with zipfile.ZipFile(base) as z:
        base_snapshot = z.read(f'{base_label}/{SNAPSHOT}')
        previous = json.loads(base_snapshot)['files']
    additions = (ROOT / f'scripts/source-additions{additions_tag}.txt').read_text().splitlines()
    if len(set(additions)) != len(additions) or set(additions) & previous.keys():
        raise ValueError('The source additions must be unique and new to this release.')
    removals = (ROOT / f'scripts/source-removals{additions_tag}.txt').read_text().splitlines()
    if len(set(removals)) != len(removals) or not set(removals) <= previous.keys():
        raise ValueError('The source removals must be unique entries from the previous release.')
    paths = (previous.keys() - set(removals)) | set(additions)
    for name in paths:
        path = ROOT / name
        if path.resolve() != path or not path.is_file() or not path.is_relative_to(ROOT):
            raise ValueError(f'Missing or unexpected source file: {name}')
    file_hashes = {name: file_hash(ROOT / name) for name in sorted(paths) if name != NATIVE}
    package = read_json(f'validation/android-default{build}.json')
    native = read_json(f'validation/android-native{build}.json')
    with zipfile.ZipFile(apk) as z:
        check_apk_notices(z)
        contents = payload(z)
    if (package['version'], package['versionCode'], package['apkSha256']) != (version, build, file_hash(apk)):
        raise ValueError('Signed APK does not match its receipt.')
    if package['unsignedPayload'] != contents:
        raise ValueError('APK payload changed after signing.')
    app_inputs = {k: v for k, v in file_hashes.items() if k.startswith('app/')}
    if app_inputs != package['androidInputs']:
        raise ValueError('Compiled Android inputs and source archive differ.')
    if package['nativeReceiptSha256'] != file_hashes[f'validation/android-native{build}.json']:
        raise ValueError('Native receipt changed after packaging.')
    if native_inputs() != native['sources'] or native_libraries() != native['libraries']:
        raise ValueError('Native sources or libraries changed after compilation.')
    for name, sha in native['sources'].items():
        if not name.startswith('native-engine/') and file_hashes.get(name) != sha:
            raise ValueError(f'Native source is missing from the archive: {name}')
    for name, sha in native['libraries'].items():
        source_name = 'native-libs/' + name.removeprefix('lib/')
        if sha != contents.get(name) or sha != file_hashes.get(source_name):
            raise ValueError(f'Packaged library and archived library differ: {name}')
    current = {k: v for k, v in file_hashes.items() if k.startswith('validation/') and k.endswith(f'{build}.json')}
    save_json(NATIVE, {
        'projectName': 'StarDroid', 'version': version, 'versionCode': build,
        'baseSourceSha256': base_hash, 'previousVersionCode': previous_build, 'nativeSimulationVersion': engine_build,
        'nearbyProtocolBuild': nearby_build, 'multiplayerProtocolBuild': room_build, 'saveSchema': save_schema,
        'readableSaveSchemas': {'minimum': 1, 'maximum': save_schema},
        'apk': {k: v for k, v in package.items()
                    if k not in ('androidInputs', 'unsignedPayload', 'libraries')},
        'nativeLibraries': native['libraries'], 'nativeInputs': f'validation/android-native{build}.json',
        'androidInputs': f'validation/android-default{build}.json', 'validation': current,
    })
    file_hashes[NATIVE] = file_hash(ROOT / NATIVE)
    save_json(SNAPSHOT, {
        'format': 2, 'label': label, 'baseLabel': base_label, 'baseArchiveSha256': base_hash,
        'baseSnapshotSha256': digest(base_snapshot),
        'workingTreeChanges': sorted(k for k,v in file_hashes.items() if v != previous.get(k)),
        'workingTreeRemovals': sorted(removals), 'files': dict(sorted(file_hashes.items())),
    })
    file_hashes[SNAPSHOT] = file_hash(ROOT / SNAPSHOT)
    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = output.with_suffix('.partial')
    try:
        with zipfile.ZipFile(temporary, 'w') as z:
            for name in sorted(file_hashes):
                path = ROOT/name
                data = path.read_bytes()
                if digest(data) != file_hashes[name]:
                    raise ValueError(f'File changed during assembly: {name}')
                info = zipfile.ZipInfo(f'{label}/{name}', (1980, 1, 1, 0, 0, 0))
                mode = 0o755 if path.stat().st_mode & 0o100 else 0o644
                info.external_attr = (stat.S_IFREG | mode) << 16
                z.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=6)
        with zipfile.ZipFile(temporary) as z:
            check_source_archive(z, label)
            if len(z.infolist()) != len(file_hashes):
                raise ValueError('Unexpected file count in source ZIP.')
            for name, sha in file_hashes.items():
                if digest(z.read(f'{label}/{name}')) != sha:
                    raise ValueError(f'Archived file failed verification: {name}')
        temporary.replace(output)
    finally:
        temporary.unlink(missing_ok=True)
    print(f'{output}: {len(file_hashes)} files, SHA-256 {file_hash(output)}')


def main(**release):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base', type=Path, required=True)
    parser.add_argument('--apk', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    seal(args.base, args.apk, args.output, **release)


if __name__ == '__main__':
    main()
