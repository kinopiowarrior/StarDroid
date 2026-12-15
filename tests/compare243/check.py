"""Run original 242, old-rule continuations, EUD and current 243 comparisons."""
from hashlib import sha256
from pathlib import Path
import argparse
import gzip
import json
import os
import subprocess
import sys

HERE = Path(__file__).resolve().parent
TAGS = {'K':4, 'T':6, 'A':8, 'L':5, 'F':6, 'B':6, 'R':5, 'V':5, 'D':4, 'S':9}
parser = argparse.ArgumentParser(description=__doc__)
for key in ('probe','data','work'):
    parser.add_argument(key,type=Path)
parser.add_argument('--pc-exe',type=Path)
parser.add_argument('--previous-probe',type=Path)
args = parser.parse_args()
probe, data, out = args.probe.resolve(), args.data.resolve(), args.work.resolve()/'243'
out.mkdir(parents=True,exist_ok=True)
baseline = json.loads((HERE/'baseline.json').read_text())

def run(command, stdin='', env=None):
    return subprocess.run(command, input=stdin, env=env, stdout=subprocess.PIPE, text=True, check=True).stdout

def check_equal(left, right, context):
    if left == right:
        return
    for i,(x,y) in enumerate(zip(left.splitlines(),right.splitlines()),1):
        if x!=y:
            raise ValueError(f'{context}, row {i}\n{x}\n{y}')
    raise ValueError(f'{context}, unequal file lengths')

def measure(executable, family, mode):
    rows=run([executable,data,family,mode]).splitlines()
    text=''.join(row+'\n' for row in rows if row[:1] in TAGS and row[1:2]==' ')
    if len(text.splitlines())!=baseline[family]['rows']:
        raise ValueError('Incomplete fixture for '+family+' '+mode)
    return text

if args.pc_exe:
    dat=out/'dat'
    dat.mkdir(exist_ok=True)
    run([probe,data,'dat',dat])
    env=os.environ.copy()
    env['STARDROID_CHECK236']=str(out)
    env['PYTHONPATH']=os.pathsep.join([str(HERE.parent/'compare236'),env.get('PYTHONPATH','')])

total=changed=0
with (out/'changes.tsv').open('w') as changes:
    changes.write('family\trow\tinputs\tbuild242\tbuild243\tpc\n')
    for family,spec in baseline.items():
        reference=gzip.decompress((HERE/(family+'.txt.gz')).read_bytes()).decode('ascii')
        before=measure(probe,family,'prior')
        if sha256(before.encode()).hexdigest()!=spec['legacy_sha256']:
            raise ValueError('Incorrect build 242 behavior for '+family)
        for mode in ('eud','eud242'):
            check_equal(measure(probe,family,mode),before,family+' '+mode)
        if args.previous_probe:
            for mode in ('prior','eud242'):
                check_equal(measure(args.previous_probe.resolve(),family,mode),before,
                            family+' original 242 '+mode)
        current=measure(probe,family,'current')
        (out/(family+'.txt')).write_text(current)
        if args.pc_exe:
            live=run([sys.executable,HERE/(family+'.py'),args.pc_exe.resolve()],current,env)
            check_equal(live,reference,family+' live reference')
        check_equal(current,reference,family+' new Android engine')
        count=0
        for n,(x,y,z) in enumerate(zip(before.splitlines(),current.splitlines(),reference.splitlines(),strict=True),1):
            total+=1
            if x==y:continue
            offset=TAGS[x[0]]
            a,b,c=(v.split() for v in (x,y,z))
            if a[:offset]!=b[:offset] or a[:offset]!=c[:offset]:
                raise ValueError('Inconsistent input at '+family+' '+str(n))
            changes.write('\t'.join([family,str(n),' '.join(a[:offset]),
                                     *(' '.join(v[offset:]) for v in (a,b,c))])+'\n')
            count+=1
        if count!=spec['changed']:
            raise ValueError('Unexpected number of changes for '+family)
        changed+=count
        print(f'{family}: {spec["rows"]} rows, {count} corrected')
print(run([probe,data,'flows','current']).strip())
print(f'PASS {total} rows, {changed} corrected, 0 different from PC in this matrix. '
      +('Live' if args.pc_exe else 'Recorded')+' PC, old rules and EUD verified.'
      +(' Separate 242 compilation verified.' if args.previous_probe else ''))
