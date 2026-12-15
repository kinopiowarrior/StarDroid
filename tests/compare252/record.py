"""Collect paired renderer observations, real PCM output and host/PC measurements."""
import base64, gzip, json, re, struct, sys
from pathlib import Path
from cases import groups
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'compare251'))
from collect import read, load, stats, flags, sha, validation
from replays import validate

def dense(value):
    return json.dumps(value,separators=(',',':')).encode()

def line(lines,tag):
    found=[s for s in lines if s.startswith(tag+' ')]
    assert len(found)==1,tag
    return found[0][len(tag)+1:]

def numbers(lines,tag):
    return list(map(int,re.findall(r'-?\d+',line(lines,tag))))

def render_summary(lines,tag):
    scene=lines['scene'+tag]
    review=lines['review'+tag]
    frames,pixels,errors,draws=numbers(scene,'RESULT')
    assert (frames,pixels)==(186,50572080) and draws>0 and numbers(scene,'STOCK')==[1]
    different=[s.split() for s in scene if s.startswith('DIFF ')]
    assert len(different)==errors and all(s[5]=='0' for s in different)
    result=json.loads(line(review,'RESULT'))
    assert result['passed'] and result['realGLES'] and result['comparedFrames']==51 and result['classicDraws']>0
    assert len([s for s in review if s.startswith('CASE ') and s.endswith('changed=0 max=0')])==51
    hd=lines['hd'+('251' if tag=='prior' else '252')]
    n,total,channels,failed=numbers(hd,'RESULT')
    assert (n,total,failed)==(111,2723485,0)
    changed={s.split()[1]:int(s.split()[3].split('=')[1]) for s in hd if s.startswith('CASE ')}
    assert len(changed)==n and sum(changed.values())==channels
    return dict(driver=scene[0],frames=frames,pixels=pixels,draws=draws,
        failedFrames=errors,diffs={s[1]:int(s[3]) for s in different},review=result,
        hdCases=n,hdPixels=total,channels=channels,changed={k:v for k,v in changed.items()if v})

def mix_summary(doc,version):
    lines=doc['logs']['mix'+version]
    rates,pcm,seams,active,cursor,blocks=numbers(lines,'RATES')
    total,failures=numbers(lines,'RESULT')
    assert (rates,pcm,total)==(576,1629024,2318)
    raw=base64.b64decode(doc['tones'][version],validate=True)
    samples=struct.unpack('<28800h',raw)
    return dict(clips=rates,samples=pcm,seams=seams,active=active,cursor=cursor,
        blocks=blocks,checks=total,failures=failures,released=numbers(lines,'RELEASED')[0],
        wrap=numbers(lines,'LOOP'),fade=numbers(lines,'FADE'),toneSha256=sha(raw),
        peaks=[max(map(abs,samples[i:i+960]))for i in range(0,len(samples),960)])

def summarize(doc):
    if not __debug__:raise ValueError('Enable Python assertions')
    assert doc['exe']==load(validation/'layers249.json')['exe'] and doc['build']==252
    lines=doc['logs']
    old=render_summary(lines,'prior')
    new=render_summary(lines,'final')
    assert old['diffs']=={'8-0-630-371':21,'8-1-630-371':29} and not new['diffs']
    assert old['changed']=={'terrain-dynamic-light':988,'material-team-color-light':943}
    assert not new['channels'] and old['driver']==new['driver']
    control=json.loads(line(lines['classic'],'RESULT'))
    assert control==dict(passed=True,cases=27,checks=765447)
    a=mix_summary(doc,'251')
    b=mix_summary(doc,'252')
    assert (a['seams'],a['active'],a['cursor'],a['blocks'],a['released'])==(208,288,576,0,0)
    assert a['failures']==1076 and not any(a['peaks']) and not any(a['fade'])
    assert not any(b[k]for k in ('seams','active','cursor','blocks','failures')) and b['released']==64
    assert b['peaks']==[0,129,205,325,515,817,1295,2052,3253]+[4095]*21
    assert b['wrap']==[-16383,0,16383,0]*2 and a['wrap']==[-16383,0,16383,16383]*2
    assert b['fade']==[0,259,410,650,1031,1634,2590,4105,6506,8191,8191]
    assert lines['sanmix']==lines['mix252']
    assert lines['check151'][0].startswith('PASS 200 randomized sample-exact')
    assert [s.split()[1]for s in lines['reg']if s.startswith('PASS ')]==['12','menu','28','85']
    assert 'replay frame=95 sound=11 duration=0ms nonzeroPCM=0' in lines['reg']
    ogg=json.loads(line(lines['ogg'],'RESULT'))
    assert ogg['passed'] and ogg['files']==22 and ogg['comparedMixerSamples']==270336
    inventory={(int(t[2][5:]), int(t[3][9:])) for s in lines['ogg']if (t:=s.split())[0]=='AUDIO'}
    assert inventory=={(hz,c)for hz in (8000,11025,12000,16000,22050,24000,32000,44100,48000,88200,96000) for c in (1,2)}
    bank=lines['bankfinal']
    assert numbers(bank,'INDEX')==[144,830]
    listed,unique,missing,invalid,loaded,frames,failed=numbers(bank,'RESULT')
    assert (listed,unique,missing,invalid,loaded,frames,failed)==(1143,1127,4,0,1123,102087353,0)
    absent=[s.split() for s in bank if s.startswith('MISSING ')]
    assert [int(s[1])for s in absent]==[86,104,105,1066]
    assert all(s[2:6]==['script','0','response','0'] for s in absent)
    rows=doc['cases']
    assert sha(dense(rows))==doc['openingDigest']
    for q,expected in zip(rows,groups(),strict=True):
        assert all(q[k]==v for k,v in expected.items()) and not flags(q)
        assert q['native']==q['pc'] and q['layers']['native']==q['layers']['pc']
        v=q['audit']
        assert q['frames']==int(q['case'].split()[2])==v['effects']['frames']
        assert v['actors']==v['pathChecks'] and v['paths'][0]==v['paths'][1]
        for k in ('effects','flights','web'):
            assert v[k]['hashes'][0]==v[k]['hashes'][1] and not v[k]['first']
    total=stats(rows)
    assert len({q['case']for q in rows})==total['cases']==1518 and total['frames']==227970
    cohorts={s:stats([q for q in rows if q['suite']==s])for s in ('duel','spells','boarding','depletion')}
    games=doc['replays']
    before=load(validation/'observations251.json.gz')
    assert games==before['replays'] and doc['exe']==before['exe']
    refs=load(validation/'parity249.json')['replays']
    matched=validate(games,refs)
    known=[q['id'] for q,r in zip(games,refs,strict=True) if q['hashes']!=r['ref']]
    assert matched==420 and known==['r11e440bc6','r7a46d8dfd']
    replay=dict(count=len(games),matches=matched,diverged=known,frames=sum(q['frames']for q in games),
        partial=sum('continued'in q for q in refs),unchanged=sum(x==y for x,y in zip(games,before['replays'],strict=True)))
    assert replay['frames']==12921557 and replay['partial']==10
    return dict(version='1.9.71',build=252,graphics=dict(old=old,new=new,control=control),
        mixer=dict(old=a,new=b),ogg=ogg,bank=dict(unique=unique,loaded=loaded,frames=frames,missing=[int(s[1])for s in absent]),
        total=total,cohorts=cohorts,replays=replay)

def record(work,output):
    if not __debug__:raise ValueError('Enable Python assertions')
    logs={}
    for name in ('sceneprior','scenefinal','reviewprior','reviewfinal','classic','hd251','hd252',
                 'mix251','mix252','sanmix','check151','reg','bankfinal','ogg'):
        logs[name]=[s for s in (work/'log'/name).read_text().splitlines()if not s.startswith(('BENCH ','Build '))]
    tones={v:base64.b64encode((work/'log'/('tone'+v+'.pcm')).read_bytes()).decode()for v in ('251','252')}
    initial=read(work/'prior/cases')
    final=read(work/'final/cases')
    assert initial==final and len(initial)==len(groups())
    rows=[final[q['case']]for q in groups()]
    refs=load(validation/'parity249.json')['replays']
    games=[load(work/'replays'/(q['id']+'.json'))for q in refs]
    doc=dict(build=252,exe=load(validation/'layers249.json')['exe'],logs=logs,tones=tones,
        cases=rows,openingDigest=sha(dense([initial[q['case']]for q in groups()])),replays=games)
    summary=summarize(doc)
    output.mkdir(parents=True,exist_ok=True)
    raw=gzip.compress(dense(doc),compresslevel=9,mtime=0)
    (output/'observations252.json.gz').write_bytes(raw)
    summary['archiveSha256']=sha(raw)
    (output/'checks252.json').write_text(json.dumps(summary,indent=2)+'\n')
    print('Recorded',len(rows),'paired cases,',len(games),'replay outputs, renderer and PCM comparisons')
if __name__=='__main__':record(Path(sys.argv[1]),Path(sys.argv[2]))
