#!/usr/bin/env python3
"""Original CC0 fixtures for genuine build168 save/replay continuation."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import action, condition, trigger, chunk, mpq

def fixture(eud):
    sec = base('Build168 EUD compatibility' if eud else 'Build168 ordinary compatibility')
    sec['OWNR'] = bytes([6, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7])
    scripts = [trigger([condition(22)], [action(45, group=0, unit=125, value=1, modifier=8), action(3)])]
    if eud:
        # Genuine168 supports these order/session words. A candidate must not
        # accidentally revert the older168 capability while disabling169.
        scripts += [trigger([memory_condition(0x6d0f60, 0)],
                            [action(45, group=0, unit=126, value=1, modifier=8), action(3)]),
                    trigger([condition(22)], [memory(0x6658f0, 0), action(3)])]
        # Original168 cannot replace a live Marine's button set with37. This
        # later operation exposes accidental activation of169 when a genuine
        # old save continues beyond the recorded1600-frame replay window.
        scripts += [trigger([memory_condition(0x57f23c, 1700, comparison=0)],
                            [memory(0x59cca8 + 0x94, 37, mask=0xffff), action(3)])]
    sec['TRIG'] = b''.join(scripts)
    return mpq(b''.join(chunk(k, v) for k, v in sec.items()))

def main():
    parser = argparse.ArgumentParser(); parser.add_argument('output', type=Path)
    args = parser.parse_args(); args.output.mkdir(parents=True, exist_ok=True)
    rows = []
    for eud in (False, True):
        name = 'compatibility169-' + ('eud' if eud else 'ordinary') + '.scx'
        data = fixture(eud); (args.output / name).write_bytes(data)
        rows.append({'name': name, 'sha256': hashlib.sha256(data).hexdigest(), 'bytes': len(data), 'license': 'CC0-1.0'})
    (args.output / 'fixtures.json').write_text(json.dumps(rows, indent=2) + '\n')
    print(json.dumps(rows))

if __name__ == '__main__': main()
