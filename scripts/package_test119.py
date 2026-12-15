#!/usr/bin/env python3
"""Package the patch-detection update after its targeted119 gates pass.

Private references and signing material are excluded. Historical reports remain
unchanged, and current receipts bind the exact source and signed APK.
"""
from pathlib import Path
import argparse, datetime, hashlib, importlib.util, json, zipfile
ROOT = Path(__file__).resolve().parents[1]
LABEL = 'StarDroid-1.1.1-UMS-test119'
spec = importlib.util.spec_from_file_location('prior_packaging', ROOT/'scripts/package_test118.py')
prior = importlib.util.module_from_spec(spec); spec.loader.exec_module(prior)
sha = lambda b: hashlib.sha256(b).hexdigest()
file_sha = lambda p: sha(Path(p).read_bytes())
json_bytes = lambda o: (json.dumps(o, indent=2, ensure_ascii=False)+'\n').encode()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline', type=Path, required=True)
    args = parser.parse_args()
    original_zip = prior.archive_files(args.baseline)
    prefix = 'StarDroid-1.1.1-UMS-test118/'
    assert all(n.startswith(prefix) for n in original_zip)
    original = {n[len(prefix):]:b for n,b in original_zip.items()}
    old_snapshot = json.loads(original['SOURCE-SNAPSHOT.json'])
    for name, h in old_snapshot['files'].items(): assert sha(original[name]) == h, name
    gates = {}
    for name in ('native-patch-probe119', 'bnupdate-delta119', 'patch-version119', 'native-build119', 'android-build119'):
        path = ROOT/'validation'/(name+'.json'); report = json.loads(path.read_text())
        assert report['build'] == 119 and report['passed'], name
        for source, h in report['sourceSha256'].items():
            p = Path(source); p = p if p.is_absolute() else ROOT/p
            assert file_sha(p) == h, 'Stale gate: '+name+' / '+source
        gates[str(path.relative_to(ROOT))] = {'sha256':file_sha(path), 'passed':True}
    android = json.loads((ROOT/'validation/android-build119.json').read_text())
    apk = ROOT/'dist'/(LABEL+'.apk')
    assert file_sha(apk) == android['apkSha256'] and android['matchingTest118Signer']
    current = prior.source_files(original)
    assert not set(original) - set(current)
    for name, raw in original.items():
        if name.startswith(('validation/', 'tests/', 'patches/')):
            assert current[name] == raw, 'Historical evidence changed: '+name
    for required in ('docs/INDEPENDENT_REVIEW119.md','docs/PATCH_DETECTION119.md','BUILD119.txt'):
        assert required in current
    native = json.loads(original['NATIVE-BUILD.json'])
    for key in ('releaseReceipt','releaseReceiptSha256','nativeReconstructionReceipt','nativeReconstructionReceiptSha256'):
        if key in native: native['historical118'+key[0].upper()+key[1:]] = native.pop(key)
    libraries = {'native-libs/'+n.removeprefix('lib/'):h for n,h in android['nativeLibrarySha256'].items()}
    native.update(versionCode=119, nativeEngineVersion=LABEL, buildDate='2026-11-03',
        status='Patch archive and decoded-content identification with a historical reference catalog.',
        nativeEngineRebuilt=True, nativeLibraries=libraries,
        validation='docs/PATCH_DETECTION119.md',
        androidBuildReceipt='validation/android-build119.json',
        androidBuildReceiptSha256=file_sha(ROOT/'validation/android-build119.json'),
        nativeBuildReceipt='validation/native-build119.json',
        nativeBuildReceiptSha256=file_sha(ROOT/'validation/native-build119.json'),
        historicalValidation='All test118 and earlier reports retain their historical scope; only the named119 reports test this update.',
        validationScope={'kind':'targeted','description':'Patch detection, supplied-file regression, reference catalog, MPQ bounds/packing, App Options stale-result handling and localization, both Android ABI builds and signing. No new gameplay or physical Android tests.'},
        validationHashes={n:r['sha256'] for n,r in gates.items()},
        limits=['Identifies imported classic patch data, not the Windows executable version. Shared content is a version family.',
                'No universal claim for arbitrary custom archives, every localized interface, or Remastered CASC packages.',
                'Host reader/Java tests and Android build/signature checks passed. No physical Android test or new campaign/EUD playthrough.'])
    native['sources'] = {n:sha(b) for n,b in current.items() if n not in {'SOURCE-SNAPSHOT.json','NATIVE-BUILD.json'} and not n.startswith(('validation/','native-libs/'))}
    current['NATIVE-BUILD.json'] = json_bytes(native)
    hashes = {n:sha(b) for n,b in current.items() if n != 'SOURCE-SNAPSHOT.json'}
    changes = sorted(n for n,h in hashes.items() if n not in original or sha(original[n]) != h)
    current['SOURCE-SNAPSHOT.json'] = json_bytes(dict(format=2,label=LABEL,baseLabel=old_snapshot['label'],
        baseSnapshotSha256=sha(original['SOURCE-SNAPSHOT.json']),baseArchiveSha256=file_sha(args.baseline),
        baseCommit=old_snapshot.get('baseCommit'),workingTreeChanges=changes,workingTreeRemovals=[],files=hashes,
        excluded=old_snapshot['excluded']))
    for name in ('NATIVE-BUILD.json','SOURCE-SNAPSHOT.json'): (ROOT/name).write_bytes(current[name])
    dest = ROOT/'dist'/(LABEL+'-source.zip')
    prior.write_zip(dest, {LABEL+'/'+n:b for n,b in current.items()})
    receipt = dict(build=119,passed=True,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        baselineSourceSha256=file_sha(args.baseline),changedFiles=changes,sourceFiles=len(current),gates=gates,
        sourceArchiveSha256=file_sha(dest),sourceArchiveBytes=dest.stat().st_size,
        apkSha256=file_sha(apk),apkBytes=apk.stat().st_size,
        privateSigningMaterialExcluded=True,referenceGameDataExcluded=True)
    (ROOT/'dist/package119-receipt.json').write_bytes(json_bytes(receipt))
    print(json.dumps({k:receipt[k] for k in ('build','passed','sourceFiles','sourceArchiveSha256','sourceArchiveBytes','apkSha256','apkBytes')},indent=2))

if __name__ == '__main__': main()
