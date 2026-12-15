#!/usr/bin/env python3
"""Original CC0 fixtures for bounded build168 order fields and lobby metadata."""
from pathlib import Path
import argparse
import hashlib
import json
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import chunk, condition, action, trigger, mpq, unit


def scenario(kind):
    sec = base('Orders168 ' + kind)
    sec['UNIT'] += (unit(12, 0, 768, 768, 3) + unit(3, 1, 976, 768, 4)
                    + unit(9, 0, 768, 1152, 5) + unit(63, 0, 768, 1536, 6)
                    + unit(54, 0, 256, 512, 7))
    noop = trigger([memory_condition(0x58a364, 0, mask=0)], [action(3)])
    if kind == 'ordinary':
        triggers = [trigger([condition(22)], [action(26, group=0, value=1, modifier=8), action(3)])]
    elif kind == 'fields':
        triggers = [noop]
    elif kind == 'readonly':
        triggers = [trigger([condition(22)], [memory(0x6d0f60, 1)])]
    elif kind == 'authored':
        # The exact six DAT changes observed in Poker Defense's startup.
        edits = [memory(0x665770, 0x100, modifier=8),
                 memory(0x6658f0, 0xfffffd00, modifier=8),
                 memory(0x664e70, 0x2400, modifier=8),
                 memory(0x664e78, 0x2a0000, modifier=8),
                 memory(0x664eb8, 0xd0000, modifier=8),
                 memory(0x664db0, 0xfffffe00, modifier=8)]
        # This ORIGINAL test scene explicitly allows the three command orders.
        # It does not copy or override Poker's different authored requirements.
        edits += [memory(0x514cf8, 0xffff0000, mask=0xffff0000),
                  memory(0x665660, 0x00010000, mask=0xffff0000),
                  memory(0x665674, 1, mask=0x0000ffff),
                  memory(0x6656f4, 1, mask=0x0000ffff)]
        triggers = [trigger([condition(22)], edits),
                    trigger([memory_condition(0x6d0f60, 0),
                             memory_condition(0x6658f0, 27 << 8, mask=0xff00),
                             memory_condition(0x664e70, 44 << 8, mask=0xff00),
                             memory_condition(0x664db0, 5 << 8, mask=0xff00)],
                            [action(26, group=0, value=1, modifier=8), action(3)])]
    else:
        raise ValueError(kind)
    sec['TRIG'] = b''.join(triggers)
    return b''.join(chunk(k, v) for k, v in sec.items())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output-dir', type=Path, required=True)
    args = parser.parse_args()
    args.output_dir.mkdir(parents=True, exist_ok=True)
    rows = []
    for kind in ('ordinary', 'fields', 'readonly', 'authored'):
        chk = scenario(kind)
        archive = mpq(chk)
        name = 'orders168-' + kind + '.scx'
        (args.output_dir / name).write_bytes(archive)
        rows.append(dict(file=name, sha256=hashlib.sha256(archive).hexdigest(),
                         license='CC0-1.0', original=True))
    (args.output_dir / 'fixtures.json').write_text(json.dumps(rows, indent=2) + '\n')
    print(json.dumps(rows))


if __name__ == '__main__':
    main()
