#!/usr/bin/env python3
"""Index actual final test103 receipts; never turn known map failures into passes."""
from pathlib import Path
import importlib.util,json,hashlib,datetime
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('package103',ROOT/'scripts/package_test103.py')
seal=importlib.util.module_from_spec(spec);spec.loader.exec_module(seal)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()

def main():
    names=['eud-memory103','eud-damage103','eud-damage_integration103',
           'eud-graphics103','eud-sight103','eud-vision103','eud-redraw103',
           'code-review103']
    reports={};corpora={}
    for name in names:
        path=ROOT/'validation'/f'{name}.json'
        raw,data=seal.validate_report(path)
        reports[str(path.relative_to(ROOT))]={'sha256':sha(path),'passed':True}
    for name in ('eud-corpus103','eud-corpus-modern103'):
        path=ROOT/'validation'/f'{name}.json'
        raw,data=seal.validate_report(path,allow_corpus=True)
        assert data['complete'] and data['boundedAcceptancePassed']
        assert not data['baselineModeRegressions'] and not data['baselineRegressionMaps']
        assert data['sourcesUnchangedDuringRuns'] and data['originalInputsUnchangedDuringRuns']
        reports[str(path.relative_to(ROOT))]={'sha256':sha(path),'passed':data['passed'],
            'status':'Complete bounded matrix; known failed maps retained as failures.'}
        corpora[data['timingProfile']]={'counts':data['counts'],
            'newlyPassingMaps':data['newlyPassingMaps'],'priorPassingModesRegressed':0}
    for name in ('android-build103','source-reproduction103'):
        path=ROOT/'validation'/f'{name}.json';data=json.loads(path.read_text())
        assert data['passed']
        reports[str(path.relative_to(ROOT))]={'sha256':sha(path),'passed':True}
    android=json.loads((ROOT/'validation/android-build103.json').read_text())
    assert android['sourceUnchangedDuringBuild'] and android['matchingTest102Signer']
    for name,digest in android['sourceSha256'].items():seal.check_hash(name,digest)
    apk=ROOT/'dist/StarDroid-1.1.1-UMS-test103.apk'
    assert sha(apk)==android['apkSha256']
    baseline=ROOT/'validation/eud-migration-export103.json'
    assert json.loads(baseline.read_text())['baselineSourceMatchesUploadedArchive']
    reports[str(baseline.relative_to(ROOT))]={'sha256':sha(baseline),
        'status':'Genuine unmodified test102 exporter evidence; candidate migration is checked by eud-graphics103.'}
    limits=[
        'EUD support is partial; failed original maps are not counted as compatible.',
        'Bounded gameplay, save continuation and exact replay checks are not winning/full map playthroughs.',
        'Binggeul smoke/solo reached authored defeat at frame1888; six viewers each cover1200 frames.',
        'God Tower passes sight and hallucination barriers but its authored controls remain unverified.',
        'No physical Android device, two-phone radio test, or Android lint was run.',
        'Genuine test102/schema15 migration was rerun; older readers remain, but older independent baselines were not rerun.',
        'Replays require matching engine103; all multiplayer devices need build103.',
        'Arbitrary Windows machine code, DLLs, native callbacks and complete newer-client layouts remain unsupported.'
    ]
    report={'build':103,'version':'1.1.1','saveSchema':16,'complete':True,
        'integrationPassed':True,'allEudMapsSupported':False,
        'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'artifacts':{'apk':{'path':str(apk.relative_to(ROOT)),'sha256':sha(apk),'bytes':apk.stat().st_size}},
        'reports':reports,'corpora':corpora,'limits':limits}
    path=ROOT/'validation/ums-release103.json';path.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps({'complete':True,'integrationPassed':True,'corpora':corpora},ensure_ascii=False))

if __name__=='__main__':main()
