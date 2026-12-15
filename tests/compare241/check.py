"""Check recorded expectations. With a supported PC executable, also run the x86 comparisons."""
from collections import Counter
import os
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parent
probe, data, dest = map(Path, sys.argv[1:4])
dest = dest.resolve() / '241'
dat = dest / 'dat'
dat.mkdir(parents=True, exist_ok=True)
pc = sys.argv[4] if len(sys.argv) == 5 else None
env = os.environ.copy()
env.pop('SHORT', None)
env['PYTHONPATH'] = str(root.parent / 'compare236') + os.pathsep + env.get('PYTHONPATH', '')
env['STARDROID_CHECK236'] = str(dest)
env['PYTHONDONTWRITEBYTECODE'] = '1'


def run(args, stdin=''):
    return subprocess.run(args, input=stdin, text=True, stdout=subprocess.PIPE,
                          env=env, check=True).stdout


def rows(text, marker=''):
    return [tuple(map(int, line[len(marker):].split())) for line in text.splitlines()
            if line and line.startswith(marker)]


def fixture(name, count, width):
    table = rows((root / (name + '.txt')).read_text())
    assert len(table) == count and all(len(row) == width for row in table), name
    return table


def lines(table, width):
    return ''.join(' '.join(map(str, row[:width])) + '\n' for row in table)


def equal(label, actual, expected):
    assert len(actual) == len(expected), (label, len(actual), len(expected))
    for i, (a, b) in enumerate(zip(actual, expected), 1):
        if a != b:
            raise AssertionError((label, i, a, b))


def x86(script, text):
    return rows(run([sys.executable, root / (script + '_pc.py'), pc], text))


def choice(row):
    # PlayerGuard with no target means the selector issued no order.
    return (0, 0) if row[5:7] == (2, 0) else row[5:7]


def targeting():
    cases = fixture('targets', 3648, 15)
    inputs = lines(cases, 11)
    for mode in ('legacy', 'states'):
        text = run([probe, data, mode], inputs)
        native = rows(text, 's ')
        observed = [r[:5] + choice(r) for r in native]
        # Mind Control deliberately rejects buildings. Freeze the exact
        # previous legal / no-target decision for these cases.
        expected = [r[:5] + (r[11:13] if mode == 'legacy' or r[0] == 63 else r[13:]) for r in cases]
        equal(mode, observed, expected)
    diffs = Counter(r[0] for r in cases if r[11:13] != r[13:])
    assert diffs == {34: 380, 46: 172, 63: 688}, diffs
    if pc:
        equal('PC decisions', x86('choices', text),
              [s[:7] + r[13:] * 4 for r, s in zip(cases, native)])
        checks = [r[:3] + (who, slot, int(slot == 1)) for r in cases if r[4] == 120
                  for who in (0, 1) for slot in (1, 2)]
        assert len(checks) == 1344
        equal('Mind Control eligibility', x86('preflight', text), checks)
    print('3648 targeting scenes. 380 Medic and 172 Defiler differences resolved. '
          '688 intentional Mind Control differences retained.', flush=True)


def timing_and_actions():
    for name, old, marker, size, key, width in (
            ('alerts', 'prior', 'w ', 546, 6, 4), ('actions', 'old-actions', 'a ', 2192, 5, 2)):
        cases = fixture(name, size, key + width * 2)
        inputs = lines(cases, key)
        for mode, offset in ((old, key), (name, key + width)):
            text = run([probe, data, mode], inputs)
            native = rows(text, marker)
            observed = [s[:key] + s[-width:] for s in native]
            expected = [r[:key] + r[offset:offset + width] for r in cases]
            equal(mode, observed, expected)
        if pc:
            equal('PC ' + name, x86(name, inputs if name == 'alerts' else text), expected)
        changed = [r for r in cases if r[key:key + width] != r[-width:]]
        if name == 'alerts':
            assert len(changed) == 173 and sum(r[9] != r[13] for r in cases) == 154
        else:
            assert Counter(r[0] for r in changed) == {42: 72, 43: 312, 48: 208, 52: 56, 53: 32}
        print(name, size, 'cases,', len(changed), 'changes', flush=True)


def release():
    cases = fixture('release', 5412, 6)
    spawns = list(dict.fromkeys(r[:2] for r in cases))
    assert len(spawns) == 123
    text = run([probe, data, 'release'], lines(spawns, 2))
    expected = [r[:5] + tuple((r[5] >> i) & 1 for i in range(21)) for r in cases]
    equal('release', [r[:5] + r[29:] for r in rows(text, 'r ')], expected)
    if pc:
        equal('PC spell release', x86('release', text), [r + r[5:] for r in expected])
    print('123 extra target types, 5412 states, 113652 spell validity checks', flush=True)


def eud_controls():
    # Compare the same map setup in EUD mode with the new rule bit on
    # and off. EUD maps need not match stock decisions.
    total = 0
    for name, old, fixture_name, marker, key, group in (
            ('states', 'legacy', 'targets', 's ', 11, (0, 3, 4)),
            ('actions', 'old-actions', 'actions', 'a ', 5, (0, 2, 3, 4)),
            ('alerts', 'prior', 'alerts', 'w ', 6, (1, 2))):
        cases = rows((root / (fixture_name + '.txt')).read_text())
        samples = {}
        for r in cases:
            split = (len(r) + key) // 2
            changed = r[key:split] != r[split:]
            samples.setdefault(tuple(r[i] for i in group) + (changed,), r)
        inputs = lines(samples.values(), key)
        def observe(mode):
            records = rows(run([probe, data, mode, 'eud'], inputs), marker)
            assert len(records) == len(samples)
            return records
        equal('EUD ' + name, observe(name), observe(old))
        total += len(samples)
    print(total, 'EUD mode pairs unchanged', flush=True)


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('Run without -O so fixture assertions are active')
    if pc:
        run([probe, data, dat, 'dat'])
    timing_and_actions()
    targeting()
    release()
    eud_controls()
    print('Passed 241 with', 'live PC routine comparisons' if pc else 'recorded PC expectations')

