"""Reproduce 242 permission tables and check stock, pre-242 and EUD behavior."""
from collections import Counter
from hashlib import sha256
from pathlib import Path
import argparse
import os
import subprocess
import sys

root = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description=__doc__)
for key in ('probe','data','work'):
    parser.add_argument(key,type=Path)
parser.add_argument('--pc-exe',type=Path)
parser.add_argument('--previous-probe',type=Path)
args = parser.parse_args()
probe, data, work = args.probe.resolve(), args.data.resolve(), args.work.resolve()
pc = args.pc_exe.resolve() if args.pc_exe else None
work = work/'242'
work.mkdir(parents=True,exist_ok=True)
products = (root/'products.txt').read_text()
reference = (root/'pc-answers.txt').read_text().splitlines()
# Native profile independently compiled with the unmodified 241 source.
BASE = 'f70335e44624509ad43ce4d57b6b17c177047e3df2c2fbe3cc6cd807f1bdaed7'
CURRENT = '58d910f9c5d2dd703424b3495cb5167657ade3b4ee93a3ee1d9b4811d1651d83'

def run(args, stdin='', env=None):
    return subprocess.run(args, input=stdin, env=env, stdout=subprocess.PIPE, text=True, check=True).stdout

def read_mode(mode, digest, binary=probe):
    output=run([binary,data,mode],products)
    rows=[row for row in output.splitlines() if row[:2] in ('O ','C ','P ')]
    text='\n'.join(rows)+'\n'
    (work/(mode+'.txt')).write_text(text)
    if len(rows)!=111839 or sha256(text.encode()).hexdigest()!=digest:
        raise ValueError('Unexpected '+mode+' output. Inspect '+str(work/(mode+'.txt')))
    return rows

prior=read_mode('prior',BASE)
current=read_mode('current',CURRENT)
eud=read_mode('eud',BASE)
if read_mode('eud241',BASE)!=eud:
    raise ValueError('EUD behavior changed')
if args.previous_probe:
    old=args.previous_probe.resolve()
    if prior!=read_mode('prior',BASE,old) or eud!=read_mode('eud241',BASE,old):
        raise ValueError('Independent 1.9.60 results disagree with the legacy and EUD profiles')
    print('PASS independently compiled 1.9.60 profiles match legacy and EUD results')
if pc:
    dat=work/'dat'
    dat.mkdir(exist_ok=True)
    run([probe,data,'dat',dat])
    env=dict(os.environ, STARDROID_CHECK236=str(work), PYTHONDONTWRITEBYTECODE='1')
    env['PYTHONPATH']=str(root.parent/'compare236')+os.pathsep+env.get('PYTHONPATH','')
    direct=run([sys.executable,root/'pc.py',pc],'\n'.join(current)+'\n',env).splitlines()
    if direct!=reference:
        raise ValueError('The PC result differs from the reference file')
totals=Counter()
diffs=Counter()
with (work/'changes.tsv').open('w') as f:
    f.write('row\tfixture\torder_or_mode\tbuild241\tbuild242\tpc\n')
    for n,(before,after,want) in enumerate(zip(prior,current,reference,strict=True),1):
        key,old=before.rsplit(' ',1)
        k,new=after.rsplit(' ',1)
        if key!=k or new!=want:
            raise ValueError((n,k,old,new,want))
        tag=k[0]
        if tag=='O':
            values=enumerate(zip(old,new,want,strict=True))
        else:
            mode=int(k.split()[1 if tag=='C' else 6])
            values=[(mode,(old,new,want))]
        for i,(a,b,c) in values:
            totals[tag]+=1
            if a!=b:
                diffs[tag]+=1
                print(n,k,i,a,b,c,sep='\t',file=f)
assert totals=={'O':148554,'C':108666,'P':2387}, totals
assert diffs=={'O':487,'C':396,'P':216}, diffs
print(run([probe,data,'flows']).strip().splitlines()[-1])
print('PASS 259607 decisions, 1099 results changed (487 order permissions, 396 context clicks, 216 production checks), 0 remaining in this set. Legacy and EUD match 241. '+('Live PC comparison.' if pc else 'Recorded PC comparison.'))
