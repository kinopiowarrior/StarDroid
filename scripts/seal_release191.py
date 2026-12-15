#!/usr/bin/env python3
"""Verify the Java-only 1.9.1 release and package complete matching source."""
from pathlib import Path, PurePosixPath
import argparse, datetime, hashlib, json, re, zipfile

ROOT = Path(__file__).resolve().parents[1]
VERSION, CODE = '1.9.1', 176
BASE_SHA = 'dee7ef6e8fcc33f78f55000eabd077877a31e4df4aa47d4c3ee25b9bfa970c50'
CERT = '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
REQUIRED = ('import-storage191.json', 'archive-imports191.json', 'cancel191.json', 'reimport191.json',
            'source-reproduction191.json', 'android-package191.json', 'signed-package191.json')

def digest(data): return hashlib.sha256(data).hexdigest()
def sha(path): return digest(Path(path).read_bytes())
def load(name): return json.loads((ROOT / name).read_text())

def inventory(archive, prefix=''):
    names = archive.namelist()
    assert len(names) == len(set(names)) and archive.testzip() is None
    out = {}
    for full in names:
        assert full.startswith(prefix)
        name = full[len(prefix):]
        if not name or name.endswith('/'): continue
        p = PurePosixPath(name)
        assert not p.is_absolute() and '..' not in p.parts and '\\' not in name
        out[name] = digest(archive.read(full))
    return out

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--directory', type=Path, required=True)
    a = parser.parse_args(); out = a.directory.resolve(); out.mkdir(parents=True, exist_ok=True)
    assert sha(a.baseline_source) == BASE_SHA
    with zipfile.ZipFile(a.baseline_source) as z:
        old = inventory(z, 'StarDroid-1.9/')
        original_manifest = json.loads(z.read('StarDroid-1.9/NATIVE-BUILD.json'))
    for name, pattern, expected in (
        ('native/replay.h', r'ENGINE\s*=\s*(\d+)', 174),
        ('native/save_state.h', r'uint64_t\s+version\s*=\s*(\d+)', 28),
        ('app/src/main/java/org/openbw/androidtest/NearbyProtocol.java', r'BUILD\s*=\s*(\d+)', 174),
        ('app/src/main/java/org/openbw/androidtest/RoomProtocol.java', r'BUILD\s*=\s*(\d+)', 174)):
        assert int(re.search(pattern, (ROOT / name).read_text())[1]) == expected
    reports = {name: load('validation/' + name) for name in REQUIRED}
    for name, r in reports.items():
        assert r.get('passed') is True, 'Missing/failed gate: ' + name
        for path, expected in r.get('sourceSha256', {}).items():
            assert sha(ROOT / path) == expected, 'Changed validation input: ' + path
    package, signed = reports['android-package191.json'], reports['signed-package191.json']
    assert package['inputsStableDuringPackaging'] and package['nativeLibrariesByteIdenticalTo19']
    assert package['nativeSourcesUnchanged'] and package['baselineSourceSha256'] == BASE_SHA
    assert signed['payloadUnchanged'] and signed['v2'] and signed['v3']
    assert signed['alignment16KiB'] and signed['elfLoadSegmentAlignment16KiB']
    assert (signed['version'], signed['versionCode'], signed['certificateSha256']) == (VERSION, CODE, CERT)
    apk = out / ('StarDroid-' + VERSION + '.apk')
    assert sha(apk) == signed['apkSha256'] and apk.stat().st_size == signed['apkBytes']
    assert package['nativeBuildReceiptSha256'] == sha(ROOT / 'validation/android-build174.json')
    assert reports['source-reproduction191.json']['preparedEngineSources'] == original_manifest['preparedEngineSources']
    assert reports['source-reproduction191.json']['baselineSourceSha256'] == BASE_SHA
    assert package['unsignedApkSha256'] == signed['unsignedApkSha256']
    with zipfile.ZipFile(apk) as z: payload = inventory(z)
    assert payload == {n: v['sha256'] for n, v in package['unsignedPayload'].items()}
    assert {n for n in payload if n.lower().endswith(('.scm', '.scx'))} == {'assets/native/weave.scx'}
    for name, expected in package['nativeLibraries'].items():
        assert sha(ROOT / name) == expected == old[name] == payload['lib/' + name.removeprefix('native-libs/')]
    names = set(old)
    for directory in ('app', 'native', 'native-libs', 'vendor', 'third_party', 'patches', 'scripts', 'tests', 'validation', 'docs'):
        names.update(p.relative_to(ROOT).as_posix() for p in (ROOT / directory).rglob('*')
                     if p.is_file() and '__pycache__' not in p.parts and p.suffix != '.pyc')
    names.add('BUILD-1.9.1.txt'); names.discard('NATIVE-BUILD.json')
    files = {}
    for name in sorted(names):
        p = ROOT / name
        assert p.is_file() and not p.is_symlink()
        assert not any(part.startswith('private') or part in ('.tools', 'build-native', 'signing', 'dist') for part in PurePosixPath(name).parts[:-1])
        assert p.suffix.lower() not in ('.jks', '.keystore', '.p12', '.pem', '.key', '.apk', '.sav', '.rep')
        if p.suffix.lower() == '.mpq':
            assert name.startswith('tests/fixtures/content128/') and old.get(name) == sha(p)
        files[name] = sha(p)
    changed = sorted(n for n, h in files.items() if old.get(n) != h)
    allowed = {'README.md', 'VALIDATION.md', 'app/build.gradle', 'app/src/main/AndroidManifest.xml',
        'app/src/main/java/org/openbw/androidtest/NativeHud.java',
        'app/src/main/java/org/openbw/androidtest/NativeSurface.java',
        'app/src/main/java/org/openbw/androidtest/CommandHover.java',
        'app/src/main/java/org/openbw/androidtest/MapImportTask.java'}
    for name in changed:
        assert name not in old or name in allowed, 'Unrelated existing source edit: ' + name
    removed = sorted(set(old) - set(files) - {'NATIVE-BUILD.json'})
    assert not removed
    inherited = {n: h for n, h in old.items() if n.startswith('validation/')}
    assert all(sha(ROOT / n) == h for n, h in inherited.items()), 'Historical validation changed'
    manifest = dict(projectName='StarDroid', version=VERSION, versionCode=CODE,
        buildDate=datetime.datetime.now(datetime.timezone.utc).isoformat(), baseSourceSha256=BASE_SHA,
        nativeSimulationVersion=174, nearbyProtocolBuild=174, multiplayerProtocolBuild=174,
        saveSchema=28, readableSaveSchemas={'minimum': 1, 'maximum': 28},
        apk=signed, nativeLibraries=package['nativeLibraries'],
        nativeLibraryMethod='Byte-identical reuse of the six signed 1.9 libraries; no native change or rebuild.',
        validation={'validation/' + n: sha(ROOT / 'validation' / n) for n in REQUIRED},
        inheritedValidation=inherited,
        preparedEngineSources=original_manifest['preparedEngineSources'],
        changedFiles=changed, removedFiles=removed, sources=files,
        limitations=['No physical Android or real storage-provider import test.',
                     'Native rendering and broad gameplay validation are inherited for unchanged 1.9 binaries; current targeted Cancel tests are separately recorded.',
                     'Android lint not run.'])
    (ROOT / 'NATIVE-BUILD.json').write_text(json.dumps(manifest, indent=2) + '\n')
    files['NATIVE-BUILD.json'] = sha(ROOT / 'NATIVE-BUILD.json')
    source = out / ('StarDroid-' + VERSION + '-source.zip')
    with zipfile.ZipFile(source, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for name in sorted(files): z.write(ROOT / name, 'StarDroid-' + VERSION + '/' + name)
    with zipfile.ZipFile(source) as z: assert inventory(z, 'StarDroid-' + VERSION + '/') == files
    report = dict(passed=True, version=VERSION, build=CODE, apkSha256=sha(apk), sourceSha256=sha(source),
        certificateSha256=CERT, sourceFiles=len(files), changedFiles=changed, removedFiles=removed,
        validation=manifest['validation'], inheritedValidation=inherited,
        nativeLibrariesByteIdenticalTo19=True, limitations=manifest['limitations'])
    result = out / ('StarDroid-' + VERSION + '-validation.json')
    result.write_text(json.dumps(report, indent=2) + '\n')
    checksums = out / 'StarDroid-1.9.1-SHA256SUMS.txt'
    checksums.write_text(''.join(sha(p) + '  ' + p.name + '\n' for p in (apk, source, result)))
    print(json.dumps({'passed': True, 'sourceFiles': len(files), 'changedFiles': changed,
                      'artifacts': [{'name': p.name, 'sha256': sha(p), 'bytes': p.stat().st_size}
                                    for p in (apk, source, result, checksums)]}))

if __name__ == '__main__': main()
