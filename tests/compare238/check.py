"""Check the build 238 stock cases, their controls and the previous rules."""
import os
from collections import Counter
from pathlib import Path
import subprocess
import sys

d=Path(__file__).resolve().parent
binary,core,out=map(lambda v:Path(v).resolve(),sys.argv[1:4])
pc=Path(sys.argv[4]).resolve() if len(sys.argv)>4 else None
env=dict(os.environ,STARDROID_CHECK236=str(out))
for k in ('SEED238','LEGACY_AI238','SPECIAL238'):env.pop(k,None)
def require(ok,err):
    if not ok:raise RuntimeError(err)
def run(args,records='',**opts):
    return subprocess.run(args,input=records,env={**env,**opts},text=True,stdout=subprocess.PIPE,check=True).stdout

def lines(text,tag):
    return [tuple(map(int,l[len(tag):].split())) for l in text.splitlines() if l.startswith(tag)]
def requests(rows):
    return ''.join(' '.join(map(str,z))+'\n' for z in rows)
def choice(v):
    return (0 if v[14]==2 else v[14],v[15],0 if v[19]==2 else v[19],v[20])
def no_op(t):
    return (0 if t[0]==2 else t[0],t[1],0 if t[2]==2 else t[2],t[3])

(out/'dat').mkdir(exist_ok=True)
run([binary,core,out/'dat','dat'])
tests={}
labels=set()
for l in (d/'spells.txt').read_text().splitlines():
    ident,*vals=l.split()
    row=tuple(map(int,vals))
    tests[row[:4]]=ident,row[4:8],no_op(row[8:])
    if ident!='-':labels.add(ident)
require(len(tests)==1760 and len(labels)==640,'spell test inventory')
def check_spells(tests,legacy=False,seed=0):
    args={ 'SEED238':str(seed) }
    if legacy:args['LEGACY_AI238']='1'
    raw=run([binary,core,'duo'],requests(tests),**args)
    rows=lines(raw,'q ')
    require([r[:4] for r in rows]==list(tests),'incomplete spell input')
    mismatches=[]
    for z in rows:
        ident,after,before=tests[z[:4]]
        expected=before if legacy else after
        if choice(z)!=expected:mismatches.append((ident,z[:4],choice(z),expected))
    require(not mismatches,f'{len(mismatches)} mismatches with {args}. First five {mismatches[:5]}')
    if pc and not legacy:
        flags={'SPECIAL238':'1'} if seed==292 else {}
        matched=lines(run([sys.executable,d/'decide.py',pc],raw,**flags),'')
        require(len(matched)==len(rows),'missing PC decisions')
        for v,z in zip(matched,rows):
            n=(4 if seed==292 else 8) if z[3]>=50 else 16
            require(len(v)==22+n*5 and v[:22]==z and all(v[i:i+4]==choice(z) for i in range(22,len(v),5)),f'PC mismatch {z[:4]}')
check_spells(tests)
check_spells(tests,legacy=True)
seeded={r[:4]:('-',r[4:],()) for r in lines((d/'seeds.txt').read_text(),'')}
require(len(seeded)==385,'missing rare Queen rolls')
check_spells(seeded,seed=292)
check_spells({k:v for k,v in tests.items()if k[0]==45},seed=0x739ad25b)
print('PASS 640 AI cases, 1120 controls, previous rules and 385 special Queen decisions')
voices={}
for l in (d/'voices.txt').read_text().splitlines():
    ident,*vals=l.split()
    labels.add(ident)
    r=tuple(map(int,vals))
    voices[r[:3]]=r[3:7],r[7:]
require(len(voices)==4470 and labels==({str(i)for i in range(890,1133)}|{'S%03d'%i for i in range(1,479)}),'wrong voice or full case inventory')
ids=sorted({i for i,m,no in voices})
for legacy in (False,True):
    raw=run([binary,core,'voices'],requests([(i,) for i in ids]),**({'LEGACY_AI238':'1'} if legacy else {}))
    native=lines(raw,'s ')
    require(len(voices)==len(native) and set(voices)=={z[:3]for z in native},'missing voice trials')
    for z in native:
        expected=voices[z[:3]][int(legacy)]
        require(z[8:12]==expected,f'voice sequence {z[:3]} {z[8:12]} vs {expected}')
    if pc and not legacy:
        reference=lines(run([sys.executable,d/'boundary_pc.py',pc],raw),'')
        require(len(reference)==len(voices),'missing PC audio trials')
        for row,z in zip(reference,native):
            require(row[:13]==z and z[8:12]==row[13:17],f'PC sound {row}')
print('PASS all 4470 voice events across 81 types and forms, plus previous rules')
if (core/'BroodWar.mpq').is_file():
    levels=lines(run([binary,core,'countdown']),'countdown ')
    expected={(308,600,player,unit,en,int(unit!=64),121 if unit!=64 else 2,int(unit!=64))for player in (4,5)for unit in (64,65,66)for en in (175,250)}
    require(len(levels)==12 and set(levels)==expected,f'Countdown orders {levels}')
    print('PASS Countdown checks for two enemy players')
print('PASS 243 numbered and 478 supplemental cases'+(' with live PC comparisons' if pc else ' with recorded results'))
