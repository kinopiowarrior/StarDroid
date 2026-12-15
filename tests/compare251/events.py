"""Test the first two replay changes against linked casts in 1.16.1.

Read replay state only from the native simulations. The independent PC test
checks the observed aim and last position locally, not a complete game.
"""
from pathlib import Path
import json,os,sys,subprocess,tempfile,hashlib
here=Path(__file__).resolve().parent
sha=lambda d:hashlib.sha256(d).hexdigest()
def trace(exe,core,rep,dir,frame,code):
    key=dir/exe.name
    env={k:v for k,v in os.environ.items() if not k.startswith('SD_')}
    env['SD_EXTRA_TRACE']=str(key)+'.deep'
    subprocess.run([exe,core,rep,key,str(frame+1),str(frame-10)],check=True,env=env,
                   stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
    main=[];impacts=[];aim=[]
    for line in Path(str(key)+'.cross').read_bytes().splitlines():
        cells=line.split()
        if not cells: continue
        if cells[0].isdigit():
            assert int(cells[0])==len(main)
            main.append(line)
        if cells[0]==b'B' and int(cells[2])==code:
            aim.append(list(map(int,cells[1:9])))
        if len(cells)<4 or cells[0] not in (b'D',b'S') or int(cells[1])!=frame: continue
        if code==101 and cells[0]==b'D' and cells[3]==b'105' and int(cells[12]) in (3088,2924):
            impacts.append(list(map(int,cells[4:6])))
        if code==60 and cells[0]==b'S' and int(cells[3])==75:
            impacts.append(int(cells[2]))
    detail=Path(str(key)+'.deep').read_bytes()
    assert len(main)==frame+2 and len(detail)==len(main)*48
    return (main,[detail[k:k+48]for k in range(0,len(detail),48)],sorted(impacts),aim)
def test_pc(exe,core,bin,probe,code):
    case={101:'1161 50 2 60 39 965 504 1117 504 340002 3',60:'1300 72 1 46 0 1040 1540 1240 1540 3503154 3'}[code]
    with tempfile.TemporaryDirectory()as td:
        geo=td+'/geo'
        env={k:v for k,v in os.environ.items() if not k.startswith('SD_')}
        env.update(SD_TERRAIN=geo,SD_GEOMETRY=str(bin/'geometry.tsv'),SD_EXTRA249='1',
            SD_LINKS249='1',SD_LAYERS='1',SD_POSES='1',STARDROID_CHECK236=str(bin))
        raw=subprocess.check_output([probe,core,'weave',geo],input=(case+'\n').encode(),env=env)
        return [json.loads(subprocess.check_output([sys.executable,here/'unlink.py',exe,str(code),str(control),str(part)],
                    input=raw,env=env))for control in (0,1) for part in range(1 if code==101 else 2)]
def verify(events):
    assert len(events)==2
    specs=[('r11e440bc6',30128,30128,101,[1117,504],[1140,504]),('r7a46d8dfd',31807,31808,60,[1229,1504],[1224,1507])]
    for obs,(ident,first,detail,code,aim,last) in zip(events,specs,strict=True):
        assert (obs['id'],obs['first'],obs['detail'],obs['spell'])==(ident,first,detail,code)
        assert obs['old']!=obs['new'] and len(obs['pc'])==(2 if code==101 else 4)
        for ctrl,side in enumerate(['new','old']):
            trials=[x for x in obs['pc']if x['control']==ctrl]
            center=aim if ctrl else last
            assert trials and all(x['unlinked']==[center]*x['linked'] and x['last']==center and x['aim']==aim for x in trials)
            if code==101:
                assert trials[0]['fields']==obs[side]==[center,center]
            else:
                assert sorted(set().union(*(x['affected'] for x in trials)))==obs[side]
                assert all(sorted(set(obs[side])&set(x['tested']))==x['affected'] for x in trials)
        assert obs['hashes'][0]!=obs['hashes'][1]
if __name__=='__main__':
    core,exe,replays,bin,old,new,web,area,dest=[Path(x).resolve()for x in sys.argv[1:]]
    v=here.parents[1]/'validation'
    assert sha(exe.read_bytes())==json.loads((v/'layers249.json').read_bytes())['exe']
    known={q['id']:q for q in json.loads((v/'parity249.json').read_bytes())['replays']}
    rows=[]
    for ident,frame,code in [('r11e440bc6',30128,101),('r7a46d8dfd',31807,60)]:
        rep=replays/(ident+'.rep')
        assert sha(rep.read_bytes())==known[ident]['sha']
        with tempfile.TemporaryDirectory()as td:
            a,b=[trace(probe,core,rep,Path(td),frame,code)for probe in (old,new)]
        def first(index):return next(j for j,(x,y)in enumerate(zip(a[index],b[index],strict=True))if x!=y)
        changes=[first(0),first(1)]
        obs=dict(id=ident,first=changes[0],detail=changes[1],spell=code,old=a[2],new=b[2],
            hashes=[sha(s[0][frame])for s in (a,b)],prefix=sha(b'\n'.join(a[0][:frame])),
            pc=test_pc(exe,core,bin,web if code==101 else area,code))
        for idx,q in enumerate((a,b)):
            assert any(not entry[5] and entry[3:5]==obs['pc'][0]['aim' if idx==0 else 'last']for entry in q[3])
        rows.append(obs)
        print(ident,changes,a[2],b[2],flush=True)
    verify(rows)
    (dest/'events.json').write_text(json.dumps(rows,separators=(',',':'))+'\n')
