"""Rebuild the two simulator variants and verify both the old splits and the fix."""
from pathlib import Path
import os, hashlib, argparse, json, sys, subprocess, concurrent.futures, gzip

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
VALID=ROOT/'validation'
sys.path[:0]=[str(HERE.parent/'compare247'), str(HERE.parent/'compare251')]
from measure import measure
import events

def sha(data):
    return hashlib.sha256(data).hexdigest()

def load(p):
    return json.loads(p.read_bytes())

def checked(data, fingerprint):
    if sha(data)!=fingerprint:
        raise ValueError(f"Expected {fingerprint}, got {sha(data)}")
    return data

def executable(d, name):
    return d/(name+'.exe' if os.name=='nt' else name)

def java_source(repo, relative):
    path=repo/relative
    if not path.exists(): path=repo/path.name
    return path.read_bytes().replace(b'\r\n',b'\n')

def stages(a):
    # Preserve the old test-only adaptations to play classic archives headlessly.
    src=a.out/'src'
    src.mkdir()
    for path,edits in load(HERE.parent/'compare245/desktop-inputs.json')['edits'].items():
        path=Path(path.split('/',1)[1])
        lines=java_source(a.src,path).decode().splitlines(keepends=True)
        for i,j,block in reversed(edits['changes']):
            lines[i:j]=[block]
        data=checked(''.join(lines).encode(),edits['sha'])
        if path.name=='CascStorage.java':
            before=b'try{return archive.readFile(path);}catch(java.io.IOException ignored){}'
            after=b'byte[] data; try{data=archive.readFile(path);}catch(java.io.IOException missing){continue;}return TerrainInput.read(path,data);'
            assert data.count(before)==1
            data=data.replace(before,after)
        (src/path.name).write_bytes(data)
    file=Path('scr-game/src/main/java/org/fogofwarlabs/sc4j/scr/game/combat/ProjectilePhase.java')
    copy=a.out/'patched'
    phase=copy/file
    phase.parent.mkdir(parents=True)
    phase.write_bytes(checked(java_source(a.src,file),'b3798954f4e57a5e314e22daa74fed5bf844ad649c6381b6f35186f458c3a5b6'))
    patch=HERE/'sc4j-last-target.patch'
    # Apply inside the staging folder only, including when out lives in a Git tree.
    for args in (['--check'],[]):
        subprocess.run(['git','apply',*args,patch],cwd=copy,check=True,
                       env=dict(os.environ,GIT_CEILING_DIRECTORIES=str(a.out)))
    checked(phase.read_bytes().replace(b'\r\n',b'\n'),'4d0dab1f05ac19beed680efc39b79c593325342c015699a27be8d322504d4eb5')
    checked(a.jar.read_bytes(),'c68ac5f2bd10255a9ef6946f02bc47c50bca068aa8c1d46ed6b0033ef7743c20')
    checked((a.bin/'delta').read_bytes(),'8cad53086ddc13f36d87a72d4c49167fb899fecd8a287f5db4ab3468b6ccb5e9')
    lib=a.sc4j/'runtime/lib'
    cp=os.pathsep.join(map(str,[a.jar,*sorted(lib.glob('*.jar'))]))
    javac=executable(a.jdk/'bin','javac')
    if os.name=='nt':
        # Use a single-use Java compiler process so locked ZIP file systems on a
        # Windows VM don't prevent the compiler from returning its actual result.
        subprocess.run([javac,'-d',a.out,HERE/'BuildProbe.java'],check=True)
        compiler=[executable(a.jdk/'bin','java'),'-cp',a.out,'BuildProbe',cp]
    else:
        compiler=[javac,'-proc:none','-encoding','UTF-8','-cp',cp,'-d']
    subprocess.run([*compiler,a.out/'base',*sorted(src.glob('*.java')),
                    HERE.parent/'compare247/TerrainInput.java',HERE.parent/'compare246/ReplayCross.java'],check=True)
    subprocess.run([*compiler,a.out/'fixed',phase],check=True)
    return dict(sources=sha(phase.read_bytes().replace(b'\r\n',b'\n')),patch=sha(patch.read_bytes()),
                tables=sha((a.bin/'delta').read_bytes()),runtime={p.name:sha(p.read_bytes())
                for p in sorted(lib.glob('sc4j-*.jar'))},scrJar=sha(a.jar.read_bytes()))

def trace(a,q,mode):
    rep=a.replays/q['file']
    if not rep.exists():rep=a.replays/(q['id']+'.rep')
    checked(rep.read_bytes(),q['sha'])
    prefix=a.out/(mode+'_'+q['id'])
    env={k:v for k,v in os.environ.items() if not k.startswith('SD_')}
    env['SD_EXTRA_TRACE']=str(prefix)+'.deep'
    if mode=='native':
        cmd=[executable(a.bin,'match'),a.data,rep,prefix,str(q['frames'])]
    else:
        entries=[a.out/'base',a.jar,a.sc4j/'runtime/lib/*']
        if mode=='fixed':entries.insert(0,a.out/'fixed')
        if mode!='raw':env['SD_TERRAIN_TABLES']=str(a.bin/'delta')
        cmd=[executable(a.sc4j/'java/bin','java'),'-Xmx700m','-XX:ActiveProcessorCount=2',
             '-cp',os.pathsep.join(map(str,entries)),'ReplayCross',a.data,rep,str(q['frames'])]
    with prefix.with_suffix('.log').open('wb') as err:
        if mode=='native':
            subprocess.run(cmd,env=env,cwd=ROOT,stdout=err,stderr=err,check=True)
        else:
            with prefix.with_suffix('.cross').open('wb') as out:
                subprocess.run(cmd,env=env,cwd=ROOT,stdout=out,stderr=err,check=True)
    main=prefix.with_suffix('.cross')
    data=main.read_bytes().replace(b'\r\n',b'\n')
    main.write_bytes(data)
    assert data.count(b'\n')==q['frames']+1
    assert prefix.with_suffix('.deep').stat().st_size==48*(q['frames']+1)
    return prefix

def compare(x,y,frames):
    r=measure(x,y,frames)
    return {k:r[k] for k in ('initial','split','counts','first','traces')}

def check_replay(a,q,old):
    ident=q['id']
    assert q['frames']==q['total']
    result={k:q[k] for k in ('id','file','sha','map','frames','peerTerrainDelta')}
    result['tablesUsed']=True
    host=trace(a,q,'native')
    expected=old[ident]['observed'] if ident in old else q['ref']
    assert [sha(host.with_suffix(s).read_bytes()) for s in ('.cross','.deep')]==expected
    if ident in old:
        for label in ('raw','terrain'):
            result[label]=compare(trace(a,q,label),host,q['frames'])
        old_run=result['terrain']
        assert old_run['split']>0
        assert [old_run['traces'][k][0] for k in ('main','detail')]==q['ref']==old[ident]['simulator']
        assert min(i for i in old_run['first'] if i is not None)=={'r11e440bc6':30128,'r7a46d8dfd':31807}[ident]
    fixed=trace(a,q,'fixed')
    result['fixed']=compare(fixed,host,q['frames'])
    for suffix in ('.cross','.deep'):
        assert fixed.with_suffix(suffix).read_bytes()==host.with_suffix(suffix).read_bytes(),ident
    print('PASS',ident,q['frames'],flush=True)
    return result

def main():
    if not __debug__:raise RuntimeError('Assertions required')
    parser=argparse.ArgumentParser(description=__doc__)
    for option in ('src','sc4j','jar','jdk','replays','data','bin','out'):
        parser.add_argument('--'+option,required=True,type=lambda s:Path(s).resolve())
    parser.add_argument('--jobs',type=int,default=2)
    a=parser.parse_args()
    a.out.mkdir(parents=True,exist_ok=False)
    result=stages(a)
    pc=a.data/'StarCraft.exe'
    archive=json.loads(gzip.decompress((VALID/'observations251.json.gz').read_bytes()))
    result['exe']=sha(pc.read_bytes())
    assert result['exe']==archive['exe']
    cases=archive['events']
    for case in cases:
        spell=case['spell']
        case['pc']=events.test_pc(pc,a.data,a.bin,executable(a.bin,'web' if spell==101 else 'area'),spell)
    events.verify(cases)
    result['pcTests']=[{k:case[k] for k in ('id','spell','old','new','pc')} for case in cases]
    old=load(VALID/'replay-differences251.json')
    meta=load(VALID/'parity249.json')
    refs={q['id']:q for q in meta['replays']}
    ids=['r11e440bc6','r7a46d8dfd','r7a310ff05','rfac1fd778','r43de273cd','r087d0866c']
    assert set(old)==set(ids[:2])
    with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:
        result['replays']=list(pool.map(lambda i:check_replay(a,refs[i],old),ids))
    result['frames']=sum(r['frames'] for r in result['replays'])
    result['channels']=meta['channels']
    (a.out/'replays.json').write_bytes((json.dumps(result,indent=2)+'\n').encode())
    print(result['frames'],'frames across six replays. Both streams identical.')
if __name__=='__main__':main()
