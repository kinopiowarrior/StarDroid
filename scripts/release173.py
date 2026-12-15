#!/usr/bin/env python3
"""Shared validation for the Java-only 1.8.30 release."""
from pathlib import Path, PurePosixPath
import hashlib, json, re, zipfile

ROOT = Path(__file__).resolve().parents[1]
VERSION = '1.8.30'
CODE = 173
PREFIX = 'StarDroid-' + VERSION + '/'
BASE_PREFIX = 'StarDroid-1.8.29/'
BASE_SOURCE_SHA = 'caa9ddfdab4a70ba956d85d0392eda002806ac67dae8888f8afb7c21d0a08d0c'
BASE_APK_SHA = '9cbd4ff2296eeaaadd44ca42cd85a970c15f351f3bf0adfbe3a771efc50052a4'
CERT = '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
COMPAT = {'nativeSimulationVersion': 171, 'nearbyProtocolBuild': 171,
          'multiplayerProtocolBuild': 171, 'saveSchema': 28}
PACKAGE_INPUTS = {'scripts/package_android_offline.py', 'scripts/package_release173.py',
                  'vendor/libsmacker/COPYING', 'vendor/libsmacker/NOTICE.txt'}
NATIVE_RECIPES = {'UPSTREAM.json', 'CAMPAIGN-BUILD.json', 'scripts/prepare_native.py',
                  'scripts/prepare_presentation.py', 'scripts/prepare_feedback.py',
                  'scripts/build_native_engine.py', 'scripts/build_vpx.py',
                  'scripts/build_unrar.py', 'scripts/build_native171.py'}
ALLOWED_CHANGES = {'app/build.gradle', 'app/src/main/AndroidManifest.xml',
                   'app/src/main/java/org/openbw/androidtest/NativeSurface.java',
                   'README.md', 'VALIDATION.md', 'NATIVE-BUILD.json'}

def digest(data):
    return hashlib.sha256(data).hexdigest()

def sha(path):
    return digest(Path(path).read_bytes())

def safe(name):
    p = PurePosixPath(name)
    assert name and not p.is_absolute() and '..' not in p.parts and '\\' not in name
    return p

def archive_inventory(archive, prefix=''):
    names = archive.namelist()
    assert len(names) == len(set(names)) and archive.testzip() is None
    result = {}
    for name in names:
        assert name.startswith(prefix)
        relative = name[len(prefix):]
        if name.endswith('/'):
            continue
        safe(relative)
        assert archive.getinfo(name).external_attr >> 16 & 0o170000 != 0o120000
        data = archive.read(name)
        result[relative] = {'bytes': len(data), 'sha256': digest(data)}
    return result

def baseline(path):
    assert sha(path) == BASE_SOURCE_SHA, 'Wrong baseline source archive'
    with zipfile.ZipFile(path) as z:
        old = archive_inventory(z, BASE_PREFIX)
        manifest = json.loads(z.read(BASE_PREFIX + 'NATIVE-BUILD.json'))
    assert (manifest['version'], manifest['versionCode']) == ('1.8.29', 171)
    return old, manifest

def production_native(name):
    return name.startswith(('native/', 'native-libs/', 'vendor/', 'third_party/', 'patches/')) or name in NATIVE_RECIPES

def package_inputs(files):
    return {n: v['sha256'] for n, v in files.items()
            if n.startswith(('app/', 'native-libs/')) or n in PACKAGE_INPUTS}

def compatibility(read):
    result = {}
    for key, name, pattern in (
        ('nativeSimulationVersion', 'native/replay.h', r'ENGINE\s*=\s*(\d+)'),
        ('nearbyProtocolBuild', 'app/src/main/java/org/openbw/androidtest/NearbyProtocol.java', r'BUILD\s*=\s*(\d+)'),
        ('multiplayerProtocolBuild', 'app/src/main/java/org/openbw/androidtest/RoomProtocol.java', r'BUILD\s*=\s*(\d+)'),
        ('saveSchema', 'native/save_state.h', r'uint64_t\s+version\s*=\s*(\d+)')):
        result[key] = int(re.search(pattern, read(name).decode('utf-8'))[1])
    assert result == COMPAT, 'Unexpected simulation/protocol/schema change'
    return result

def check_changes(files, old):
    assert not set(old) - set(files), 'Baseline source file deleted'
    changed = sorted(n for n in files if n != 'NATIVE-BUILD.json' and files[n] != old.get(n))
    for name in changed:
        p = safe(name)
        if name in old:
            assert name in ALLOWED_CHANGES, 'Out-of-scope existing source change: ' + name
        else:
            assert name.startswith(('scripts/', 'tests/', 'validation/', 'docs/')) or name == 'BUILD-1.8.30.txt'
        assert not any(part.startswith('private') or part in ('.tools', 'build-native', 'signing', 'dist', '__pycache__') for part in p.parts[:-1])
        assert p.suffix.lower() not in ('.p12', '.pfx', '.pkcs12', '.jks', '.keystore', '.key', '.apk', '.pyc')
        assert p.suffix.lower() not in ('.mpq', '.scm', '.scx', '.dds', '.rep', '.sav', '.obwsave')
    assert {n: v for n, v in files.items() if production_native(n)} == {n: v for n, v in old.items() if production_native(n)}, 'Native input/library changed'
    return changed

def check_bindings(value, source_hashes, baseline_hashes):
    if isinstance(value, dict):
        for key, child in value.items():
            if key == 'baselineSourceSha256' and isinstance(child, dict):
                for name, expected in child.items():
                    safe(name)
                    assert baseline_hashes.get(name) == expected, 'Wrong baseline report input: ' + name
            elif key in ('sourceSha256', 'generatedSources', 'preparationInputSha256') and isinstance(child, dict):
                for name, expected in child.items():
                    safe(name)
                    assert source_hashes.get(name) == expected, 'Stale report input: ' + name
            else:
                check_bindings(child, source_hashes, baseline_hashes)
    elif isinstance(value, list):
        for child in value:
            check_bindings(child, source_hashes, baseline_hashes)

def source_files(old):
    names = set(old)
    for directory in ('app', 'native', 'native-libs', 'vendor', 'third_party', 'patches', 'scripts', 'tests', 'validation', 'docs'):
        names.update(p.relative_to(ROOT).as_posix() for p in (ROOT / directory).rglob('*')
                     if p.is_file() and '__pycache__' not in p.parts and p.suffix != '.pyc')
    names.add('BUILD-1.8.30.txt')
    files = {}
    for name in sorted(names):
        p = ROOT / name
        assert p.is_file() and not p.is_symlink() and p.resolve().is_relative_to(ROOT.resolve())
        files[name] = {'bytes': p.stat().st_size, 'sha256': sha(p)}
    return files
