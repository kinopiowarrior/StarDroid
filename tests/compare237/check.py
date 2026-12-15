"""Verify the stock spell decisions and the separate EMP preflight."""
import os
from pathlib import Path
import subprocess
import sys

here = Path(__file__).resolve().parent
binary, core, work = [Path(s).resolve() for s in sys.argv[1:4]]
pc = Path(sys.argv[4]).resolve() if len(sys.argv)>4 else None
os.environ['STARDROID_CHECK236'] = str(work)
dat = work/'dat'
dat.mkdir(parents=True, exist_ok=True)

def ensure(ok, message):
    if not ok:
        raise RuntimeError(message)

def run(command, data, legacy=False):
    env = os.environ.copy()
    env.pop('STARDROID_237_TEST_LEGACY',None)
    if legacy:
        env['STARDROID_237_TEST_LEGACY']='1'
    return subprocess.run(command, check=True, text=True, input=data, env=env, stdout=subprocess.PIPE).stdout

def rows(text, tag):
    return [tuple(map(int,line[len(tag):].split())) for line in text.splitlines() if line.startswith(tag)]

def request(items):
    return ''.join(' '.join(row[1:7])+'\n' for row in items)

def decision(r):
    return (0 if r[13]==2 else r[13],r[14])

labels = [s.split() for s in (here/'expected.txt').read_text().splitlines()]
tests = {tuple(map(int,r[1:7])): (r[0],tuple(map(int,r[7:]))) for r in labels}
ensure(len(tests)==2029,'Missing decisions')
ensure(sorted(int(r[0]) for r in labels if r[0].isdigit())==list(range(719,890)),'Missing case numbers')
ensure(sum(r[0].startswith('R') for r in labels)==103,'Missing related examples')
native = run([binary,core,dat], request(labels))
actual = rows(native,'p ')
late = rows(native,'valid ')
ensure(len(actual)==len(late)==len(tests) and set(tests)=={r[:6] for r in actual},'Incomplete probe')
for r,valid in zip(actual,late):
    label,expected = tests[r[:6]]
    ensure(decision(r)==expected and r[19:21]==(r[4],0),f'{label} wrong order or target {r}')
    if r[14]:
        ensure(r[21:23]==((96,64) if r[14]==3 else (r[4],0)),f'{label} wrong aim {r}')
    if r[3]==82:
        ensure(valid==(0,),f'{label} wrong late validity {r}')
legacy = [r for r in labels if r[0]!='-']
old = rows(run([binary,core,dat],request(legacy),True),'p ')
ensure(len(old)==len(legacy),'Legacy cases missing')
for r,case in zip(old,legacy):
    ensure(r[:6]==tuple(map(int,case[1:7])) and decision(r)==((143,1) if r[3]==70 else (0,0)),f'236 rule mismatch {r}')
if pc:
    live = [tuple(map(int,s.split())) for s in run([sys.executable,here/'live.py',pc],native).splitlines()]
    ensure(len(live)==len(actual),'PC probe coverage')
    for v,r,valid in zip(live,actual,late):
        ensure(v[:25]==r and v[25:57]==decision(r)*16 and v[57:]==valid*16,f'PC mismatch {v}')
    print('PC dispatcher checked in 16 profiles per case, with separate EMP validation')
print('PASS 171 cases, 103 related examples, 2029 stable decisions, 274 legacy controls')
