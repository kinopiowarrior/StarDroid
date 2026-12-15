"""Compare compiled native behavior with the measured reference and optionally rerun PC code."""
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

def integers(s):
    return tuple(map(int, s.split()))

def run(command, data=''):
    return subprocess.run(command, check=True, text=True, input=data, stdout=subprocess.PIPE).stdout

def rows(text, tag):
    return [integers(line[len(tag):]) for line in text.splitlines() if line.startswith(tag)]

def check(ok, problem):
    if not ok:
        raise RuntimeError(problem)

def reference(file, text):
    return run([sys.executable, here/file, pc], text)

labels = [s.split() for s in (here/'expected.txt').read_text().splitlines()]
tests = {tuple(map(int,r[1:7])): (r[0],tuple(map(int,r[7:]))) for r in labels}
check(len(tests)==366,'Duplicate or missing cases')
spells = run([binary,'spells',core], ''.join(' '.join(r[1:7])+'\n' for r in labels))
voice = run([binary,'voices',core], (here/'speakers.txt').read_text())
faces = run([binary,'faces',core,dat])
actual = rows(spells,'p ')
check(len(actual)==len(tests) and {r[:6] for r in actual}==set(tests),'Incomplete spell probe')
for r in actual:
    label,expected = tests[r[:6]]
    check((0 if r[13]==2 else r[13],r[14])==expected and r[19:21]==(r[4],0),
          f'{label} unexpected native decision {r}')
    if r[14]:
        check(r[21:23]==((96,64) if r[14]==3 else (r[4],0)),f'{label} wrong aim')
vref = {v[:4]: v[4:] for v in map(integers,(here/'responses.txt').read_text().splitlines())}
vs = [v for v in rows(voice,'f ') if v[0] not in (4,6,18,24,26,31)]
check(len(vs)==len(vref)==475 and set(vref)=={v[:4] for v in vs},'Missing response checks')
for v in vs:
    check(v[4:8]==vref[v[:4]] and v[8:10]==(1,-1),f'Voice or portrait differed {v}')
mref = {v[:2]:v[2] for v in map(integers,(here/'advisor.txt').read_text().splitlines())}
mr = rows(faces,'a ')
check(len(mr)==len(mref)==190 and {v[:2] for v in mr}==set(mref),'Advisor coverage changed')
for v in mr:
    check(v[3]==v[4]==mref[v[:2]],f'Wrong advisor {v}')
if pc:
    current = [integers(s) for s in reference('confirm.py',spells).splitlines()]
    check(len(current)==len(actual),'Missing PC results')
    for v,r in zip(current,actual):
        check(v[:25]==r and v[25:]==tests[r[:6]][1]*16,f'PC changed {v}')
    results = reference('faces.py',voice+'\n'+faces).splitlines()
    check(len(results)==665,'PC skipped a response')
    for line in results:
        if line.startswith('mission '):
            v=integers(line[8:])
            check(v[3]==v[4]==v[7],f'PC advisor {v}')
        else:
            v=integers(line)
            check(v[4:8]==v[11:15],f'PC cue {v}')
    print('PC spell dispatcher, 16 profiles per case, voice and portrait calls verified')
print('PASS 181 mobile orders, 101 building orders, 84 hero controls, 475 responses and 190 advisor lookups')
