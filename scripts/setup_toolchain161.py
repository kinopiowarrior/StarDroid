#!/usr/bin/env python3
"""Restore the pinned Android/JDK tools without building or signing the app."""
from pathlib import Path
import concurrent.futures, hashlib, json, os, shutil, stat, tarfile, urllib.request, zipfile

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / '.tools'
PACKAGES = [
    ('platform-35_r02.zip', 'https://dl.google.com/android/repository/platform-35_r02.zip', 'sha1', '0bb560a90a7a2cbd0dd8348224d518b638fe7949'),
    ('build-tools_r35_linux.zip', 'https://dl.google.com/android/repository/build-tools_r35_linux.zip', 'sha1', '2cfaa0bbb2336e9ec18ed3ecea84fa2e2af607bc'),
    ('android-ndk-r27d-linux.zip', 'https://dl.google.com/android/repository/android-ndk-r27d-linux.zip', 'sha1', '22105e410cf29afcf163760cc95522b9fb981121'),
    ('OpenJDK17U-jdk_x64_linux_hotspot_17.0.21_9.tar.gz', 'https://github.com/adoptium/temurin17-binaries/releases/download/jdk-17.0.21%2B9/OpenJDK17U-jdk_x64_linux_hotspot_17.0.21_9.tar.gz', 'sha256', '8b9b611d917e3dfd8419d3566b5949226f69b052fed7e109c1368add1dfe8711'),
]

def digest(path, algorithm='sha256'):
    h = hashlib.new(algorithm)
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()

def restore(item):
    name, url, algorithm, expected = item
    target = TOOLS / name
    if not target.exists():
        partial = target.with_name(name + '.partial')
        with urllib.request.urlopen(url, timeout=60) as response, partial.open('wb') as out:
            shutil.copyfileobj(response, out, 1024 * 1024)
        partial.replace(target)
    if digest(target, algorithm) != expected:
        raise RuntimeError('Pinned tool checksum mismatch: ' + name)
    if name.endswith('.zip'):
        with zipfile.ZipFile(target) as archive:
            for item in archive.infolist():
                path = TOOLS / item.filename
                if Path(item.filename).is_absolute() or '..' in Path(item.filename).parts:
                    raise RuntimeError('Unsafe archive path')
                mode = item.external_attr >> 16
                if stat.S_ISLNK(mode):
                    link = archive.read(item).decode()
                    if not (path.parent / link).resolve().is_relative_to(TOOLS.resolve()):
                        raise RuntimeError('Unsafe tool symlink')
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.unlink(missing_ok=True)
                    path.symlink_to(link)
                else:
                    archive.extract(item, TOOLS)
                    if mode:
                        path.chmod(mode & 0o777)
    else:
        with tarfile.open(target) as archive:
            archive.extractall(TOOLS, filter='data')
    result = {'file': name, 'url': url, 'algorithm': algorithm, 'pin': expected,
              'sha256': digest(target), 'bytes': target.stat().st_size}
    print(json.dumps({'restored': name, 'bytes': result['bytes']}), flush=True)
    return result

def main():
    TOOLS.mkdir(exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        records = list(pool.map(restore, PACKAGES))
    jar = ROOT / 'build-native/test-deps/json.jar'
    jar.parent.mkdir(parents=True, exist_ok=True)
    url = 'https://repo.maven.apache.org/maven2/org/json/json/20240303/json-20240303.jar'
    if not jar.exists():
        urllib.request.urlretrieve(url, jar)
    # This Maven artifact publishes SHA-1; record SHA-256 locally as well.
    with urllib.request.urlopen(url + '.sha1', timeout=60) as response:
        expected = response.read().decode().strip().split()[0]
    if digest(jar, 'sha1') != expected:
        raise RuntimeError('JSON artifact checksum mismatch')
    for relative in ('build-native/json-20240303.jar', 'build-native/audio151/json-20240303.jar'):
        path = ROOT / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(jar, path)
    report = {'passed': True, 'toolArchives': records,
              'jsonJar': {'url': url, 'sha1': expected, 'sha256': digest(jar), 'bytes': jar.stat().st_size}}
    out = ROOT / 'build-native/toolchain161.json'
    out.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': True, 'receipt': str(out)}), flush=True)

if __name__ == '__main__':
    main()
