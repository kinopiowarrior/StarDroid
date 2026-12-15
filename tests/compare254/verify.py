"""Verify the recorded campaign measurements, source manifest and signed package without game data."""
import gzip, json, sys, zipfile
from pathlib import Path
import hashlib
root=Path(__file__).resolve().parents[2]
def sha(data):return hashlib.sha256(data).hexdigest()

def load(path):return json.loads(path.read_bytes())
def check(apk):
    if not __debug__:raise RuntimeError('Run with Python assertions enabled')
    v=root/'validation'
    p=load(v/'android-default254.json')
    prev=load(v/'android-default253.json')
    assert p['versionCode']==254 and p['version']=='1.9.73' and p['variant']=='default'
    assert p['applicationId']==prev['applicationId']=='org.openbw.androidtest'
    assert p['certificateSha256']==prev['certificateSha256']
    assert p['v2'] and p['v3'] and p['alignment16KiB']
    assert p['apkBytes']==apk.stat().st_size and p['apkSha256']==sha(apk.read_bytes())
    native=v/'android-native254.json'
    assert p['nativeReceiptSha256']==sha(native.read_bytes())
    engine=load(native)
    for name,digest in {**p['androidInputs'],**engine['sources']}.items():
        if name.startswith('native-engine/') and not (root/'native-engine').exists():continue
        assert sha((root/name).read_bytes())==digest,name
    with zipfile.ZipFile(apk) as z:
        assert z.testzip() is None and len(set(z.namelist()))==len(z.namelist())
        assert {n:sha(z.read(n)) for n in z.namelist()}==p['unsignedPayload']
        libs={n for n in z.namelist() if n.endswith('.so')}
        assert len(libs)==6 and libs==set(p['libraries']) and p['libraries']==engine['libraries']
        for n in libs:assert z.read(n)==(root/'native-libs'/n[4:]).read_bytes()
    manifest=load(root/'SOURCE-SNAPSHOT.json')
    assert manifest['label']=='StarDroid-1.9.73'
    for name,digest in manifest['files'].items():
        assert sha((root/name).read_bytes())==digest,name
    print('PASS',len(manifest['files']),'archived files and',len(libs),'signed APK libraries')
    results=load(v/'campaign254.json')
    from metrics import summarize
    assert results==summarize(root/'tests/compare254/results')
    for name,record in results['batches'].items():
        assert record['entries']==64 and record['over3000']==0 and record['selectorDifferences']==0, name
        print('PASS', name,record['runs'],'runs',record['frames'],'frames',record['routes'],'route comparisons')
    assert results['skirmishCheckpoints']==1800
    assert results['saveFailures']==0
    print('PASS',results['saveChecks'],'continuations and',results['skirmishCheckpoints'],'skirmish checkpoints')
if __name__=='__main__':check(Path(sys.argv[1]))
