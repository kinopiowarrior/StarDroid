"""Verify the recorded campaign measurements, source manifest and signed package without game data."""
import gzip, json, sys, zipfile
from pathlib import Path
from record import sha, summarize, root

def load(path):return json.loads(path.read_bytes())
def check(apk):
    if not __debug__:raise RuntimeError('Run with Python assertions enabled')
    v=root/'validation'
    results=load(v/'campaign253.json')
    archive=(v/'observations253.json.gz').read_bytes()
    assert results.pop('observationsSha256')==sha(archive)
    assert results==summarize(json.loads(gzip.decompress(archive)))
    p=load(v/'android-default253.json')
    prev=load(v/'android-default252.json')
    assert p['versionCode']==253 and p['version']=='1.9.72' and p['variant']=='default'
    assert p['applicationId']==prev['applicationId']=='org.openbw.androidtest'
    assert p['certificateSha256']==prev['certificateSha256']
    assert p['v2'] and p['v3'] and p['alignment16KiB']
    assert p['apkBytes']==apk.stat().st_size and p['apkSha256']==sha(apk.read_bytes())
    native=v/'android-native253.json'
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
    assert manifest['label']=='StarDroid-1.9.72'
    for name,digest in manifest['files'].items():
        assert sha((root/name).read_bytes())==digest,name
    print('PASS',len(manifest['files']),'archived files and',len(libs),'signed APK libraries')
    print('PASS',results['routes'],'routes,',results['dispatch'],'dispatch cases,',results['omegaSweep'],
          'scheduled releases and',results['waits'],'interpreter waits')
    print('PASS',len(results['restoredScripts']),'restored waits,',results['skirmishCheckpoints'],'skirmish checkpoints')
    for k,m in results['runs'].items():
        print(k,m['entries'],'entries,',m['frames'],'frames,',m['missionsOver3000'],'entries over 3,000 ticks')
if __name__=='__main__':check(Path(sys.argv[1]))
