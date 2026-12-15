"""Compare uninterrupted 1.16.1 and StarDroid engine sequences."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
import json
import os
import shlex
from pathlib import Path
import subprocess
import sys
from trace244 import CASES, HERE, digest, offsets, read, samples, width


def generate(probe, data, out, previous=False, pc=None):
    args = [probe, data]
    if not previous:
        args.append(out/'dat')
    jobs = ''.join(key+'\n' for cat,key in CASES).encode()
    target = out/('previous.trace' if previous else 'native.trace')
    # Only initial state enters the PC process. The x86 unit and projectile
    # passes run on their own state from then on, without correction.
    with ExitStack() as stack:
        trace = stack.enter_context(target.open('wb'))
        if pc:
            raw = stack.enter_context((out/'pc.trace').open('wb'))
            env = dict(os.environ, STARDROID_CHECK236=str(out))
            sim = None
        host = stack.enter_context(subprocess.Popen(args,stdin=subprocess.PIPE,stdout=subprocess.PIPE))
        with ThreadPoolExecutor(max_workers=1) as pool:
            def feed():
                with host.stdin:
                    host.stdin.write(jobs)
            writing = pool.submit(feed)
            try:
                for row in host.stdout:
                    trace.write(row)
                    if pc and row.startswith((b'! ', b'+ ', b'@ 0 ')):
                        if sim is None:
                            sim = stack.enter_context(subprocess.Popen([sys.executable,HERE/'pc.py',pc],
                                                                       stdin=subprocess.PIPE,stdout=raw,env=env))
                        sim.stdin.write(row)
            except BaseException:
                host.kill()
                raise
            writing.result()
        if host.wait():
            raise RuntimeError(f'{probe} failed at {target}')
        if pc:
            if sim is None:
                raise RuntimeError('Empty trace')
            sim.stdin.close()
            if sim.wait():
                raise RuntimeError('PC simulation failed')


def delta(a,b):
    mismatches = [i for i,(x,y) in enumerate(zip(a,b,strict=True),1) if x!=y]
    return [len(mismatches),mismatches[0] if mismatches else 0]


def compare(out, live, previous):
    reference_file = HERE/'expected.json'
    expected = json.loads(reference_file.read_text()) if reference_file.is_file() else {}
    if not live and not expected:
        raise ValueError('A recorded reference or the PC executable is required')
    streams = {'native':read(out/'native.trace')}
    if live:
        streams['pc'] = read(out/'pc.trace')
    if previous:
        streams['previous'] = read(out/'previous.trace')
    result = {}
    errors = []
    changes = ['category\tcase\tframes\tpreviousDifferent\tpreviousFirst\tcurrentDifferent\tcurrentFirst']
    for cat,key in CASES:
        a,_,limit,_,_,_,b,_ = map(int,key.split())
        spans = [offsets(a)] + ([offsets(b)] if width(key)==2 else [])
        values = {}
        for tag,it in streams.items():
            k,sequence = next(it)
            if k!=key:
                raise ValueError(f'{tag} expected {key}, found {k}')
            if tag == 'native':
                initial = sequence[0]
            elif tag=='previous' and sequence[0]!=initial:
                raise ValueError(f'Native starting state changed in {key}')
            values[tag] = list(samples(sequence,spans,limit))
        ref = expected.get(key,{})
        now = digest(values['native'])
        if live:
            pc = digest(values['pc'])
            if ref and pc!=ref['pc']:
                errors.append(f'Changed PC baseline in {key}')
            after = delta(values['native'],values['pc'])
        else:
            pc,after = ref['pc'],ref['after']
        if previous:
            old = digest(values['previous'])
            if ref and old!=ref['old']:
                errors.append(f'Changed previous baseline in {key}')
            before = delta(values['previous'],values['pc']) if live else ref['before']
        else:
            old,before = ref.get('old'),ref.get('before',[None,None])
        if now!=pc:
            errors.append(f'{key} differs from PC at frame {after[1]}' if live else f'{key} digest differs from PC')
        result[key] = dict(pc=pc,old=old,before=before,after=after)
        changes.append('\t'.join(map(str,[cat,key,limit,*before,*after])))
    for tag,it in streams.items():
        if next(it,None) is not None:
            raise ValueError(f'Trailing scene in {tag}')
    if len(result)!=len(CASES):
        raise ValueError('Duplicate input rows')
    (out/'observed.json').write_text(json.dumps(result,indent=1)+'\n')
    (out/'changes.tsv').write_text('\n'.join(changes)+'\n')
    if errors:
        raise AssertionError(f'{len(errors)} mismatches\n'+'\n'.join(errors[:12]))
    total = sum(int(k.split()[2]) for k in result)
    old_count = sum(bool(r['before'][0]) for r in result.values())
    print(f'PASS {len(result)} sequences, {total} frames, {old_count} previously divergent, '
          f'PC {"live" if live else "recorded"}, previous {"live" if previous else "recorded"}')


def main():
    parser = argparse.ArgumentParser()
    for key in ('probe','data','out'):
        parser.add_argument(key,type=Path)
    parser.add_argument('--pc-exe',type=Path)
    parser.add_argument('--previous-probe',type=Path)
    a = parser.parse_args()
    out = a.out.resolve()/'244'
    (out/'dat').mkdir(parents=True,exist_ok=True)
    if a.pc_exe:
        compiler = shlex.split(os.environ.get("CXX","g++"))
        subprocess.run([*compiler,"-std=c++17","-O0","-w","-I",HERE.parents[1]/"native-engine",
                        HERE/"overlays.cpp","-o",out/"overlays"],check=True)
        with (out/'dat/damage.tsv').open('wb') as f:
            subprocess.run([out/"overlays",a.data/"patch_rt.mpq",a.data/"BrooDat.mpq",a.data/"StarDat.mpq"],
                           stdout=f,check=True)
    with ThreadPoolExecutor(max_workers=2) as pool:
        tasks = [pool.submit(generate,a.probe.resolve(),a.data,out,pc=a.pc_exe)]
        if a.previous_probe:
            tasks.append(pool.submit(generate,a.previous_probe.resolve(),a.data,out,previous=True))
        for task in tasks:
            task.result()
    compare(out,bool(a.pc_exe),bool(a.previous_probe))


if __name__ == '__main__':
    main()
