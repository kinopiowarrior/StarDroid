"""Exercise the previous, current and non-designated decisions on matching scenes."""
from pathlib import Path
import os
import sys
import subprocess

d = Path(__file__).resolve().parent
binary,core,out = (Path(v).resolve() for v in sys.argv[1:4])
pc = Path(sys.argv[4]).resolve() if len(sys.argv)>4 else None
env = dict(os.environ, STARDROID_CHECK236=str(out))
for flag in ('LEGACY239','ORDINARY239'):env.pop(flag,None)
def check(ok,why):
    if not ok:raise RuntimeError(why)
def run(args,records='',**opts):
    return subprocess.run(args,input=records,env={**env,**opts},check=True,
                          text=True,stdout=subprocess.PIPE).stdout

def compare(label, r, expected, role):
    got = tuple(r)
    check(got==expected,(label,role,'expected',expected,'observed',got))

(out/'dat').mkdir(exist_ok=True)
run([binary,core,out/'dat','dat'])
print(run([binary,core,'roles']).strip())
ids = set()
profile_count=0
cases={}
for line in (d/'expected.txt').read_text().splitlines():
    ident,name,*values=line.split()
    v=tuple(map(int,values))
    key=v[:4]
    group=cases.setdefault(name,{})
    check(key not in group and len(v)==10,('malformed',line))
    group[key]=(v[4:6],v[6:8],v[8:10])
    if ident!='-':
        check(ident not in ids and v[4:6]!=v[6:8],line)
        ids.add(ident)
check(ids=={str(i) for i in range(1133,1315)}|{'X%03d'%i for i in range(1,82)},'case coverage')
check({k:len(v)for k,v in cases.items()}=={'area':580,'medic':154,'disabled':137},'controls')
for name,group in cases.items():
    area=name=='area'
    tag='p ' if area else 'q '
    off=7 if area else 14
    records=''.join(' '.join(map(str,k))+'\n' for k in group)
    for role,flags in enumerate([{},dict(LEGACY239='1')]+([] if area else [dict(ORDINARY239='1')])):
        raw=run([binary,core,name],records,**flags)
        rows=[tuple(map(int,l[2:].split())) for l in raw.splitlines() if l.startswith(tag)]
        compare(name,[r[:4] for r in rows],tuple(group),role)
        for r in rows:
            compare(r[:4],(0 if r[off]==2 else r[off],r[off+1]),group[r[:4]][role],role)
        if pc and not role:
            text=run([sys.executable,d/('area_pc.py' if area else 'medic_pc.py'),pc],raw)
            results=[tuple(map(int,l.split())) for l in text.splitlines()]
            check(len(results)==len(rows),'PC coverage')
            for r,z in zip(rows,results):
                n=len(r)
                check(z[:n]==r,'PC row mismatch')
                profiles=(8 if r[0]==45 else 16) if area else 24
                check(len(z)==n+profiles*2,'PC profile count')
                for j in range(profiles):
                    wanted=group[r[:4]][0 if area or j<8 else 2]
                    compare(r[:4],z[n+j*2:n+2+j*2],wanted,('PC',j))
                profile_count+=profiles
    print('PASS',name,len(group),'scenes')
print('PASS 182 numbered, 81 supplemental, 608 control rows and 291 ordinary Medic comparisons.',profile_count,'live PC dispatches.')
