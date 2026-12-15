#!/usr/bin/env python3
"""Seal the full 1.9.33 source against its public predecessor and signed APK."""
import argparse
import hashlib
import json
import stat
import zipfile
from pathlib import Path

from build_test214 import native_inputs, native_libraries, payload
from distribution_notices import check_apk_notices, check_source_archive

ROOT = Path(__file__).resolve().parents[1]
LABEL = 'StarDroid-1.9.33'
BASE = 'StarDroid-1.9.27'
BASE_HASH = '627fc1195e3a6dd046d1f4a596b0387df58c14ca9c00f306369dec199cb8ddcb'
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


def seal(base, apk, output):
    if file_hash(base) != BASE_HASH:
        raise ValueError('Provide the public 1.9.27 source ZIP.')
    with zipfile.ZipFile(base) as z:
        base_snapshot = z.read(f'{BASE}/{SNAPSHOT}')
        previous = json.loads(base_snapshot)['files']
    additions = (ROOT / 'scripts/source-additions1933.txt').read_text().splitlines()
    if len(set(additions)) != len(additions) or set(additions) & previous.keys():
        raise ValueError('The source additions must be unique and new to this release.')
    paths = previous.keys() | set(additions)
    for name in paths:
        path = ROOT / name
        if path.resolve() != path or not path.is_file() or not path.is_relative_to(ROOT):
            raise ValueError(f'Missing or unexpected source file: {name}')
    file_hashes = {name: file_hash(ROOT / name) for name in sorted(paths) if name != NATIVE}
    package = read_json('validation/android-default214.json')
    native = read_json('validation/android-native214.json')
    with zipfile.ZipFile(apk) as z:
        check_apk_notices(z)
        contents = payload(z)
    if (package['version'], package['versionCode'], package['apkSha256']) != ('1.9.33', 214, file_hash(apk)):
        raise ValueError('Signed APK does not match its receipt.')
    if package['unsignedPayload'] != contents:
        raise ValueError('APK payload changed after signing.')
    app_inputs = {k: v for k, v in file_hashes.items() if k.startswith('app/')}
    if app_inputs != package['androidInputs']:
        raise ValueError('Compiled Android inputs and source archive differ.')
    if package['nativeReceiptSha256'] != file_hashes['validation/android-native214.json']:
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
    current = {k: v for k, v in file_hashes.items() if k.startswith('validation/') and k.endswith('214.json')}
    save_json(NATIVE, {
        'projectName': 'StarDroid', 'version': '1.9.33', 'versionCode': 214,
        'baseSourceSha256': BASE_HASH, 'previousVersionCode': 208, 'nativeSimulationVersion': 207,
        'nearbyProtocolBuild': 207, 'multiplayerProtocolBuild': 207, 'saveSchema': 34,
        'readableSaveSchemas': {'minimum': 1, 'maximum': 34},
        'apk': {k: v for k, v in package.items()
                    if k not in ('androidInputs', 'unsignedPayload', 'libraries')},
        'nativeLibraries': native['libraries'], 'nativeInputs': 'validation/android-native214.json',
        'androidInputs': 'validation/android-default214.json', 'validation': current,
    })
    file_hashes[NATIVE] = file_hash(ROOT / NATIVE)
    save_json(SNAPSHOT, {
        'format': 2, 'label': LABEL, 'baseLabel': BASE, 'baseArchiveSha256': BASE_HASH,
        'baseSnapshotSha256': digest(base_snapshot),
        'workingTreeChanges': sorted(k for k,v in file_hashes.items() if v != previous.get(k)),
        'workingTreeRemovals': [], 'files': dict(sorted(file_hashes.items())),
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
                info = zipfile.ZipInfo(f'{LABEL}/{name}', (1980, 1, 1, 0, 0, 0))
                mode = 0o755 if path.stat().st_mode & 0o100 else 0o644
                info.external_attr = (stat.S_IFREG | mode) << 16
                z.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=6)
        with zipfile.ZipFile(temporary) as z:
            check_source_archive(z, LABEL)
            if len(z.infolist()) != len(file_hashes):
                raise ValueError('Unexpected file count in source ZIP.')
            for name, sha in file_hashes.items():
                if digest(z.read(f'{LABEL}/{name}')) != sha:
                    raise ValueError(f'Archived file failed verification: {name}')
        temporary.replace(output)
    finally:
        temporary.unlink(missing_ok=True)
    print(f'{output}: {len(file_hashes)} files, SHA-256 {file_hash(output)}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base', type=Path, required=True)
    parser.add_argument('--apk', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    seal(args.base, args.apk, args.output)
