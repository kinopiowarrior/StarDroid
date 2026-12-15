#!/usr/bin/env python3
"""Verify the assembled normal release and bind its focused runtime evidence.

The retail import log is from a real local-only CASC importer execution. Its
compiler inputs are verified against the exact unchanged normal baseline.
Caller game files remain outside the distributable source tree.
"""
import argparse
import hashlib
import json
import re
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FOCUSED = ('normal-baseline192.json', 'normal-i18n192.json',
           'normal-keyboard192.json', 'normal-controls192.json',
           'normal-wire192.json', 'normal-campaign192.json', 'normal-reimport192.json',
           'normal-review192.json')


def sha(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('baseline-source', 'generation', 'import-log',
                 'import-binary', 'compile-command'):
        p.add_argument('--' + name, type=Path, required=True)
    a = p.parse_args()
    assert not a.generation.resolve().is_relative_to(ROOT)
    tracked = [Path(__file__), ROOT/'app/build.gradle',
               ROOT/'app/src/main/AndroidManifest.xml',
               ROOT/'app/src/main/assets/native/ui-languages.tsv']
    tracked += sorted((ROOT/'app/src/main/java').rglob('*.java'))
    tracked += sorted(p for p in (ROOT/'third_party/casclib').rglob('*') if p.is_file())
    tracked += [ROOT/'native/remastered/casc_import.cpp',
                ROOT/'native/remastered/casc_import.h',
                ROOT/'tests/remastered_casc_import126.cpp']
    before = {str(f.relative_to(ROOT)): sha(f) for f in tracked}
    receipts = {}
    covered = set()
    for name in FOCUSED:
        path = ROOT/'validation'/name
        data = json.loads(path.read_text())
        assert data.get('passed') is True, name
        sources = data.get('sourceSha256')
        assert isinstance(sources, dict) and sources, name
        for file, digest in sources.items():
            assert sha(ROOT/file) == digest, (name, file, 'stale evidence')
        covered.update(sources)
        receipts[name] = sha(path)

    with zipfile.ZipFile(a.baseline_source) as archive:
        baseline = {n.removeprefix('StarDroid-1.9.1/'): hashlib.sha256(archive.read(n)).hexdigest()
                    for n in archive.namelist() if not n.endswith('/')}
    baseline_sha = sha(a.baseline_source)
    assert baseline_sha in {
        '14071a70dde3db5a972ee90dec846dd4646a38e91dbe341ba3327b56a3758d80',
        'd72dfd57aa4816edb7a1fbea5ba5b2037b87cc5ac2d0862515a9e4aa87bc05de'}
    gradle = (ROOT/'app/build.gradle').read_text()
    assert re.search(r'versionCode\s+178\b', gradle)
    assert re.search(r'versionName\s+[\"\x27]1\.9\.2[\"\x27]', gradle)
    covered.add('app/build.gradle')
    changed_app = sorted(n for n, h in before.items()
                         if n.startswith('app/') and baseline.get(n) != h)
    assert set(changed_app) <= covered, ('Uncovered production files', set(changed_app)-covered)
    unchanged_network = [f'app/src/main/java/org/openbw/androidtest/{name}.java'
                         for name in ('RoomMatch', 'RoomSnapshot', 'RoomProtocol',
                                      'NearbyProtocol', 'NativeNearby', 'LocalTransport')]
    for file in unchanged_network:
        assert sha(ROOT/file) == baseline[file], file

    command = json.loads(a.compile_command.read_text())
    assert command[0] == 'g++' and '-DSTARDROID_CASC_LOCAL_ONLY' in command
    compiled_sources = []
    for value in command:
        file = Path(value)
        if file.suffix in ('.cpp', '.c'):
            relative = str(file.resolve().relative_to(ROOT))
            assert sha(file) == baseline[relative], relative
            compiled_sources.append(relative)
    assert 'native/remastered/casc_import.cpp' in compiled_sources
    assert 'tests/remastered_casc_import126.cpp' in compiled_sources
    for file in tracked:
        relative = str(file.relative_to(ROOT))
        if relative.startswith(('third_party/casclib/', 'native/remastered/')):
            assert sha(file) == baseline[relative], relative
    log = a.import_log.read_text()
    match = re.search(r'success=1 cancelled=0 files=(\d+) sprites=(\d+) bytes=(\d+) callbacks=(\d+) ordered=1 error=\s*$', log)
    assert match, 'Actual retail native import did not finish successfully'
    files, sprites, total_bytes, callbacks = map(int, match.groups())
    manifest = a.generation/'locale-info149.json'
    locale_info = json.loads(manifest.read_text())
    assert locale_info['schema'] == 149
    outputs = sorted(f for f in a.generation.rglob('*') if f.is_file())
    assert len(outputs) == files + 1
    assert sum(f.stat().st_size for f in outputs) == total_bytes + manifest.stat().st_size
    assert sprites == len(list(a.generation.glob('main_*.anim')))
    assert 'enus' in locale_info['campaignLocales']
    # Essential real source assets used by the focused rendering/title checks.
    assets = ['locale-info149.json',
              'classic/rez/estp01x.txt', 'classic/rez/estt01.txt',
              'classic/campaign/expprotoss/protoss01/staredit/scenario.chk']
    assets += [f'hd2/{style}unit/wirefram/{kind}.dds.grp'
               for style in ('', 'carbot/')
               for kind in ('wirefram', 'grpwire', 'tranwire')]
    asset_hashes = {name: sha(a.generation/name) for name in assets}
    stable = before == {str(f.relative_to(ROOT)): sha(f) for f in tracked}
    assert stable, 'Production source changed during verification'
    report = {
        'passed': True, 'version': '1.9.2', 'build': 178,
        'baselineSourceSha256': baseline_sha,
        'sourceSha256': before, 'sourceUnchangedDuringRun': stable,
        'focusedReceipts': receipts, 'changedProductionCovered': changed_app,
        'existingLocalNetworkUnchanged': unchanged_network,
        'retailNativeImport': {
            'passed': True, 'files': files, 'sprites': sprites, 'bytes': total_bytes,
            'callbacks': callbacks, 'progressOrdered': True,
            'executableSha256': sha(a.import_binary), 'logSha256': sha(a.import_log),
            'compileCommandSha256': sha(a.compile_command),
            'compiledSources': compiled_sources,
            'compiledSourceMatchesBaseline': True,
            'ownedAssetSha256': asset_hashes,
            'declaredCampaignLocales': locale_info['campaignLocales']},
        'physicalDeviceTested': False,
        'scope': 'Assembled source coverage and freshness of focused runtime gates, '
                 'unchanged local network, and a real host-compiled native CASC import '
                 'of the caller-owned installation. Focused wireframe/title tests consume '
                 'these imported assets; no original artwork is distributed.',
        'limits': ['This integration gate binds independent executed checks; it is not an Android emulator run.',
                   'The full campaign installed in the owned retail fixture is English. Russian metadata/caption and encoding cases use clearly labelled fixtures.',
                   'No physical third-party IME, GPU, phone display or radio test was performed.']}
    (ROOT/'validation/normal-integration192.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed': True, 'changedProductionFiles': len(changed_app),
                      'focusedGates': len(receipts), 'retailImportFiles': files}))


if __name__ == '__main__':
    main()
