"""Check coverage, paired hashes, saved examples, legacy inputs and APK."""
import zipfile,events,replays
from collect import *
from spell_samples import cases as spell_examples

def verify(apk,results=validation):
    if not __debug__:raise RuntimeError('Enable Python assertions')
    package=load(validation/'android-default251.json')
    assert package['certificateSha256']==load(validation/'android-default250.json')['certificateSha256']
    assert package['versionCode']==251 and package['version']=='1.9.70'
    assert package['v2'] and package['v3'] and package['alignment16KiB']
    assert sha(apk.read_bytes())==package['apkSha256']
    assert apk.stat().st_size==package['apkBytes']
    with zipfile.ZipFile(apk)as z:
        assert z.testzip() is None
        libs={s for s in z.namelist() if s.endswith('.so')}
        assert set(package['libraries'])==libs and len(libs)==6
        for s in libs:
            assert z.read(s)==(validation.parent/'native-libs'/s[4:]).read_bytes()
            assert sha(z.read(s))==package['libraries'][s]
    path=results/'observations251.json.gz'
    checks=load(results/'checks251.json')
    doc=load(path)
    previous=load(validation/'observations250.json.gz')
    assert sha(path.read_bytes())==checks.pop('archiveSha256')
    assert doc['exe']==previous['exe']==load(validation/'layers249.json')['exe']
    assert doc['build']==251 and summarize(doc,previous)==checks
    assert checks['total']['cases']==22884 and checks['total']['frames']==4957332
    oldBlocks=previous['blocks']
    byname=doc['blocks']
    assert tuple(byname)==blocks
    combined=[q for v in byname.values() for q in v]
    index={r['case']:r for r in combined}
    assert len(index)==len(combined)
    for old,new in [(previous['stress'],byname['edge']),(oldBlocks['terrain'],byname['lanes']),
                    ([r for k,b in oldBlocks.items() if k!='terrain'for r in b],byname['base'])]:
        for r,x in zip(old,new,strict=True):
            assert all(r[k]==x[k] for k in ('case','suite','frames','extended','linked','start')),r['case']
    assert checks['original']['different']==2570 and checks['stress']['different']==37
    assert checks['known']==dict(cases=5808,remaining=0)
    assert {q['case'] for q in doc['prior']}=={r['case'] for k in paired_groups for r in byname[k]}
    for q in doc['prior']:
        current=index[q['case']]
        assert current['start']==q['start'] and current['pc']==q['pc']
        assert current['layers']['pc']==q['layers']['pc']
        for key in ('effects','flights','web'):
            if key in q['audit']:assert current['audit'][key]['hashes'][1]==q['audit'][key]['hashes'][1]
    for q in combined:
        a=q['audit']
        assert not flags(q),(q['case'],flags(q))
        assert q['native']==q['pc'] and q['layers']['native']==q['layers']['pc']
        assert q['frames']==int(q['case'].split()[2])==a['effects']['frames']
        assert a['actors']==a['pathChecks'] and a['actors']>=q['frames']
        assert a['paths'][0]==a['paths'][1]
        if a['rawPrimary']:
            assert not q['extended'] and 'parameters' in a,q['case']
        if 'web' in a:
            assert a['web']['first'] is None and a['web']['hashes'][0]==a['web']['hashes'][1]
            assert a['web']['ticks'][0]==a['web']['ticks'][1]
        for k in ['flights','effects']+(['parameters']if 'parameters'in a else []):
            fields=a[k]
            assert not fields['first'] and fields['hashes'][0]==fields['hashes'][1],(q['case'],k)
    for r in doc['smallPool']:
        assert '58'in r['case'].split()[4:6] and flags(r)
        assert index[r['case']]['audit']['hostRows']==r['audit']['hostRows']
    # A wider effect pass changes the contents of some retired primary
    # slots on PC. Check all of them against a repeat of the previous engine.
    historic={q['case']:q for block in [*oldBlocks.values(),previous['stress']] for q in block}
    revisited={r['case']:r for r in doc['revisited']}
    assert len(revisited)==len(doc['revisited'])==356
    assert set(revisited)=={k for k,q in historic.items()if q['pc']!=index[k]['pc']}
    for name,q in revisited.items():
        now=index[name]
        assert flags(q) and flags(historic[name]) and not flags(now)
        assert q['start']==now['start'] and q['pc']==now['pc'],name
        assert q['layers']['pc']==now['layers']['pc']
        assert q['audit']['paths'][1]==now['audit']['paths'][1]
        for section in ('effects','flights'):
            assert q['audit'][section]['hashes'][1]==now['audit'][section]['hashes'][1]
    for item,expected in zip(doc['examples'],spell_examples+examples,strict=True):
        assert [item[k]for k in ('key','case','metric','actor','frame')]==list(expected)
        assert all(v==ref for t,old,v,ref in item['rows'])
        assert any(t==item['frame']and old!=ref for t,old,v,ref in item['rows'])
        assert item['case']in index
    assert len({q['case']for q in doc['guards']})==12
    assert all(q['case']not in index and q['hostEqualsNoCall']for q in doc['guards'])
    for k in ('249','250','251','step'):assert checks['checks'][k].startswith('PASS')
    assert len(checks['checks']['network'])==4
    refs=load(validation/'parity249.json')['replays']
    assert replays.validate(doc['replays'],refs)==420
    assert checks['replay']==dict(games=422,partial=10,frames=12921557,extra=126227,
        diverged=['r11e440bc6','r7a46d8dfd'])
    events.verify(doc['events'])
    assert [x['id'] for x in doc['events']]==checks['replay']['diverged']
    schedules={r['id']:r['sampleSchedule'] for r in load(validation/'parity247.json')['replays'] if 'captureName' in r}
    assert len(schedules)==len(doc['recordings'])==66
    assert not set(schedules)&set(checks['replay']['diverged'])
    for record in doc['recordings']:
        assert schedules.pop(record['id'])==record['schedule']
        result=record['result']
        assert result['matched']==result['samples'] and result['first'] is None
        assert all(x['tested']==result['samples'] and x['split']==0 for x in result['groups'].values())
    assert checks['captures']==dict(count=66,samples=225118,matched=225118)
    print('PASS',len(index),'controlled PC cases, 420 simulator matches, 2 confirmed local spell changes, 66 captured games and APK')
if __name__=='__main__':verify(Path(sys.argv[1]),Path(sys.argv[2])if len(sys.argv)>2 else validation)
