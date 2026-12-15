#!/usr/bin/env python3
"""Bundle the sealed release's current validation and write artifact checksums."""
import argparse, json, zipfile
from pathlib import Path
from release173 import *

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--directory', type=Path, required=True)
    parser.add_argument('--verification', type=Path, required=True)
    args = parser.parse_args()
    directory = args.directory.resolve()
    source = directory / ('StarDroid-' + VERSION + '-source.zip')
    apk = directory / ('StarDroid-' + VERSION + '.apk')
    report = json.loads(args.verification.read_text())
    assert report['passed'] and report['build'] == CODE
    assert report['sourceSha256'] == sha(source) and report['apkSha256'] == sha(apk)
    validation = directory / ('StarDroid-' + VERSION + '-validation.zip')
    with zipfile.ZipFile(source) as archive, zipfile.ZipFile(validation, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as out:
        manifest = json.loads(archive.read(PREFIX + 'NATIVE-BUILD.json'))
        names = set(manifest['validation']) | {'NATIVE-BUILD.json', 'VALIDATION.md', 'BUILD-1.8.30.txt', 'docs/CHANGES-1.8.30.md', 'validation/hero-recipes173.json'}
        names.update(n for n in manifest['sources'] if n.startswith(('validation/hero-repeat173/', 'validation/hero-pages173/')))
        for name in sorted(names):
            data = archive.read(PREFIX + name)
            if name in manifest['validation']:
                assert digest(data) == manifest['validation'][name]
            out.writestr('StarDroid-1.8.30-validation/' + name, data)
        out.writestr('StarDroid-1.8.30-validation/final-artifacts173.json', args.verification.read_bytes())
    with zipfile.ZipFile(validation) as archive:
        assert archive.testzip() is None
    artifacts = (apk, source, validation)
    checksum = directory / ('StarDroid-' + VERSION + '-SHA256SUMS.txt')
    checksum.write_text(''.join(sha(p) + '  ' + p.name + '\n' for p in artifacts))
    print(json.dumps({'passed': True, 'files': [{'name': p.name, 'bytes': p.stat().st_size, 'sha256': sha(p)} for p in (*artifacts, checksum)]}))

if __name__ == '__main__':
    main()
