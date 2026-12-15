"""Replay the decision, launch, speaker and AI timing fixtures from build 239."""
from pathlib import Path
import os
import sys
import subprocess
from concurrent.futures import ThreadPoolExecutor

root=Path(__file__).resolve().parent
env=dict(os.environ)
env.pop('SHORT',None)
env['PYTHONPATH']=str(root.parent/'compare236')+os.pathsep+env.get('PYTHONPATH','')

def require(ok,msg):
    if not ok:raise RuntimeError(msg)

def run(args,records=''):
    return subprocess.run(args,input=records,env=env,check=True,text=True,stdout=subprocess.PIPE).stdout

def groups():
    cases={}
    ids=set()
    for line in (root/'expected.txt').read_text().splitlines():
        info,before,retail=line.split('|')
        name,label,*v=info.split()
        key=tuple(map(int,v))
        old=tuple(map(int,before.split()))
        pc=tuple(map(int,retail.split()))
        group=cases.setdefault(name,{})
        require(key not in group,('duplicate',line))
        group[key]=pc
        if label!='-':
            require(old!=pc[:len(old)] and label not in ids,('invalid',line))
            ids.add(label)
    require(ids=={str(i) for i in range(1315,3982)}|{'S%04d'%i for i in range(1,6917)},'missing case IDs')
    require({n:len(g) for n,g in cases.items()}==dict(same=208,late=4466,speaker=385,solo=920,
            edge=1608,states=7392,pairs=7688,bonus=25400),'missing control scenes')
    return cases

def verify(name,group,raw,pc):
    cast=name in ('same','late')
    speaker=name=='speaker'
    mode='speaker' if speaker else 'cast' if cast else 'states'
    tag='l ' if cast else 's '
    lines=raw.splitlines()
    rows=[tuple(map(int,(l if speaker else l[2:]).split())) for l in lines
          if l and (l[0].isdigit() if speaker else l.startswith(tag))]
    require(len(rows)==len(group),(name,len(rows),len(group)))
    after=[tuple(map(int,l[2:].split())) for l in lines if l.startswith('q ')]
    require(len(after)==(len(rows) if name=='same' else 0),'missing follow-up')
    for j,((key,expected),r) in enumerate(zip(group.items(),rows)):
        n=2 if speaker else 7 if cast else 5
        require(key[:n]==r[:n],('scene',name,key,r[:n]))
        if speaker:
            require(r[12]==3350,'duration')
            got=r[13:17]
        elif cast:
            got=r[-5:-2] if name=='late' else r[-5:]+after[j]
        else:
            got=(0 if r[5]==2 else r[5],r[6])
        require(got==expected,('native',name,key,got,expected))
    if pc:
        output=run([sys.executable,root/(mode+'_pc.py'),pc],raw)
        results=[tuple(map(int,l.split()))for l in output.splitlines()]
        require(len(results)==len(group),('PC coverage',name))
        for (key,expected),row,z in zip(group.items(),rows,results):
            if speaker:
                require(z[:17]==row,key)
                got=z[17:]
            elif cast:
                require(z[:12]==row[:7]+row[-5:],key)
                got=z[12:15]+z[17:]
            else:
                require(z[:7]==row[:7],key)
                got=z[7:]
                expected=expected*4
            require(got==expected,('PC',name,key,got,expected))
    print('PASS',name,len(group),flush=True)

def clock(raw,pc):
    results=[l for l in raw.splitlines() if l.startswith('t ')]
    require(len(results)==800 and 'PASS old rules' in raw,'timer')
    reference=(run([sys.executable,root/'timer_pc.py',pc]) if pc else (root/'timer.txt').read_text())
    require(reference.splitlines()==results==(root/'timer.txt').read_text().splitlines(),'AI update clock')
    print('PASS timer 800 snapshots, continuation and rule guards',flush=True)

def main():
    binary,core,out=(Path(v).resolve()for v in sys.argv[1:4])
    pc=Path(sys.argv[4]).resolve() if len(sys.argv)>4 else None
    env['STARDROID_CHECK236']=str(out)
    (out/'dat').mkdir(exist_ok=True)
    run([binary,core,out/'dat','dat'])
    clock(run([binary,core,'timer']),pc)
    cases=groups()
    def exercise(item):
        name,group=item
        mode='speaker' if name=='speaker' else 'cast' if name in ('same','late') else 'states'
        records=''.join(' '.join(map(str,k))+'\n' for k in group)
        verify(name,group,run([binary,core,mode],records),pc)
    jobs=max(1,min(4,int(os.environ.get('STARDROID_TEST_JOBS240',2))))
    with ThreadPoolExecutor(jobs) as pool:
        list(pool.map(exercise,sorted(cases.items(),key=lambda item:-len(item[1]))))
    print('PASS 9583 indexed cases in',sum(map(len,cases.values())),'scenes', 'with live PC checks' if pc else 'with recorded expectations')

if __name__=='__main__':main()

