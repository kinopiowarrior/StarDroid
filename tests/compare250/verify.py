"""Offline consistency checks for the archived measurements and signed APK."""
from collect import *
import zipfile

def verify(apk,results=validation):
    assert __debug__,'Assertions must be enabled'
    manifest=load(validation/'android-default250.json')
    assert manifest['certificateSha256']==load(validation/'android-default249.json')['certificateSha256']
    assert manifest['v2'] and manifest['v3'] and manifest['alignment16KiB']
    assert manifest['apkSha256']==hashlib.sha256(apk.read_bytes()).hexdigest()
    assert manifest['apkBytes']==apk.stat().st_size
    with zipfile.ZipFile(apk)as z:
        assert z.testzip() is None
        libs={s for s in z.namelist() if s.endswith('.so')}
        assert set(manifest['libraries'])==libs and len(libs)==6
        for s in libs:
            assert z.read(s)==(validation.parent/'native-libs'/s[4:]).read_bytes()
            assert hashlib.sha256(z.read(s)).hexdigest()==manifest['libraries'][s]
    checks=load(results/'checks250.json')
    blob=(results/'observations250.json.gz').read_bytes()
    assert checks['archiveSha256']==hashlib.sha256(blob).hexdigest()
    doc=json.loads(gzip.decompress(blob))
    old=load(validation/'layers249.json')
    assert old['exe']==doc['exe'] and doc['build']==checks['build']==250
    rows=[q for block in doc['blocks'].values()for q in block]
    assert len({q['case']for q in rows})==len(rows)==16790
    assert stats(rows)==checks['field']
    assert checks['field']['frames']==3705638
    assert not any(checks['field'][k] for k in ['active','sync','liveImages','otherPath'])
    assert all(v.startswith('PASS') for v in checks['checks'].values())
    assert len(doc['priorStep'])==6
    corrected={r['case']:r for r in doc['blocks']['clusters']}
    for prior in doc['priorStep']:
        new=corrected[prior['case']]
        assert 'retained' in prior['audit']['pathCounts'] and 'retained' not in new['audit']['pathCounts']
        assert prior['pc']==new['pc'] and prior['audit']['paths'][1]==new['audit']['paths'][1]
    events=[q for events in doc['reused'].values() for q in events]
    assert len(doc['reused'])==17 and len(events)==22
    assert Counter(tuple(q['live'])for q in events)=={(59,3):13,(59,41):7,(58,45):2}
    for event in events:
        assert event['host']==1 and event['pc']==0 and event['sameReference']
        assert event['previousOutsideTick']+1==event['tick']
    before={q['case']:q for q in old['cases']}
    assert [r['case']for r in doc['blocks']['existing']]==list(before)
    for k,v in doc['blocks'].items():assert stats(v)==checks['byBlock'][k]
    for r in rows:
        layers=r['layers']
        a=r['audit']
        assert r['frames']==int(r['case'].split()[2])
        assert a['actors']==a['pathChecks']==len(r['start'])*r['frames']
        assert (r['pc']==r['native'])== (r['different']==0)
        assert (layers['pc']==layers['native'])== (layers['different']==0)
        assert (a['paths'][0]==a['paths'][1])== (not a['pathCounts'])
        if r['case']in before and 'baseline'not in before[r['case']]:
            b=before[r['case']]
            for name in ['native','pc']:
                assert r[name]==b[name] and layers[name]==b['layers'][name]
        if not state(r) and r['different']:assert a['role'] and layers['detached']
        if set(a['pathFirst'])=={'regions'}:
            _,_,host,pc=a['pathFirst']['regions']
            host,pc=bytes.fromhex(host),bytes.fromhex(pc)
            assert host[:-2]==pc[:-2] and host[18:23]==bytes([1,1,0,1,0])
    for name,refs in doc['priorCard'].items():
        current={q['case']:q for q in doc['blocks'][name]}
        assert len(refs)==checks['card'][name]=={'timers':32,'casts':24}[name]
        for prior in refs:
            assert state_keys(prior)==['0x94'] and not state(current[prior['case']])
            assert prior['first']['0x94'][2 if name=='casts' else 3]==228
            if name=='casts':
                new=current[prior['case']]
                assert prior['pc']==new['pc'] and new['layers']['pc']==prior['layers']['pc']
    assert set(doc['controls'])=={'0','1','4','16','64'}
    empty={r['case']:r for r in doc['controls']['0']}
    assert set(empty)=={k for k,q in before.items()if 'baseline' in q}
    for key,run in doc['controls'].items():
        assert len(run)==105 and stats(run)==checks['controls'][key]
        for row in run:
            k=row['case']
            assert row['audit']['hostRows']==empty[k]['audit']['hostRows']
            assert row['audit']['paths'][0]==empty[k]['audit']['paths'][0]
            if key=='0':
                for code in ['pc','native']:
                    assert row[code]==before[k][code] and row['layers'][code]==before[k]['layers'][code]
                assert state(row)
            else:assert not state(row) and not row['audit']['pathCounts']
    for order,groups in doc['delayed'].items():
        cold={q['case']:q for q in groups['0']}
        assert set(cold)==set(empty) and len(groups['4'])==105
        assert sum(v['audit']['hostRows']!=empty[k]['audit']['hostRows']for k,v in cold.items())==92
        for q in groups['4']:
            assert q['audit']['hostRows']==cold[q['case']]['audit']['hostRows']
        for w in ('0','4'):
            actual=stats(groups[w])
            assert actual==checks['delayed'][order][w]
            assert (actual['active'],actual['health'])==((67,21)if w=='0'else(0,0))
    tracks={r['id']:r for r in doc['tracks']['tracks']}
    for r in tracks.values():
        assert all(x[0]==y[0]==y[1] for x,y in zip(r['0'],r['4'],strict=True))
    assert [x[5] for x in tracks['scv']['0'][-1]]==[130*256,142*256]
    assert len(doc['stress'])==284 and stats(doc['stress'])==checks['stress']
    assert Counter(r['case'].split()[1]for r in doc['stress']if state(r))=={'78':12,'91':2}
    assert stats(doc['logical'])==checks['logical'] and len(doc['logical'])==20
    assert not any(state(q) for q in doc['logical'])
    raw={r['case']:r for r in doc['stress']}
    for q in doc['logical']:assert raw[q['case']]['audit']['hostRows']==q['audit']['hostRows']
    peer=load(validation/'parity249.json')
    assert len(doc['replays'])==422 and sum(q['frames'] for q in doc['replays'])==12921557
    assert sum('resumed'in r for r in doc['replays'])==10
    for q,ref in zip(doc['replays'],peer['replays'],strict=True):
        for k in ('id','sha','frames'):assert q[k]==ref[k]
        assert q['hashes']==ref['ref']
        if 'continued'in ref:
            assert q['resumed']==[ref['continued']['traces'][k][0] for k in ('main','detail')]
        if q['id']=='r3f5d3ad4a':
            assert ref['first'][0]==ref['first'][4]==6004 and q['hashes']!=ref['hashes']
    if results.resolve()!=validation:
        release=json.loads(gzip.decompress((validation/'observations250.json.gz').read_bytes()))
        for section in ('blocks','replays','tracks','stress','reused'):
            assert release[section]==doc[section],('Changed results',section)
    print('Verified APK, stored controls, diagnostics, per-case digests and desktop reference comparisons.')
    print(checks['field'])
if __name__=='__main__':verify(Path(sys.argv[1]),Path(sys.argv[2]) if len(sys.argv)>2 else validation)
