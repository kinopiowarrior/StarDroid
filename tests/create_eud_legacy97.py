#!/usr/bin/env python3
"""Original CC0 classic/BW maps exercising real legacy-memory triggers."""
from pathlib import Path
import argparse, hashlib, json, struct
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import action, condition, trigger, chunk, mpq

def make(classic):
    sec = base('EUD 97 legacy scratch ' + ('classic' if classic else 'BW'))
    if classic:
        sec['VER '] = struct.pack('<H', 59)
        sec['TYPE'] = b'RAWS'
        sec['ERA '] = struct.pack('<H', 0)
        sec['MTXM'] = struct.pack('<H', 58) * (64 * 64)
        for key in ('UNIx', 'UPGx', 'TECx', 'PUPx', 'PTEx'):
            del sec[key]
        sec.update(UNIS=bytes([1])*228+bytes(4048-228),
                   UPGS=bytes([1])*46+bytes(46*12),
                   TECS=bytes([1])*24+bytes(24*8),
                   UPGR=bytes(12*46*2)+bytes([3])*46+bytes(46)+bytes([1])*(12*46),
                   PTEC=bytes([1])*(12*24)+bytes(12*24)+bytes([1])*24+bytes(24)+bytes([1])*(12*24))
        sec['MRGN'] = sec['MRGN'][:64*20]
    sec['TRIG'] = b''.join([
        trigger([condition(22)], [memory(0x58d740, 0x514178), memory(0x58d900, 0xffffffff),
                                     memory(0x58dc3c, 0x12345678)]),
        trigger([condition(22)], [memory(0x58d744, 1, modifier=8), action(3)]),
        trigger([memory_condition(0x58d744, 3, comparison=0)],
                [action(44, location=1, group=0, unit=0, modifier=1), memory(0x58d900, 7)])
    ])
    return mpq(b''.join(chunk(k, v) for k, v in sec.items()))

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output-dir', type=Path, required=True)
    a = p.parse_args(); a.output_dir.mkdir(parents=True, exist_ok=True)
    rows = []
    for classic in (True, False):
        name = 'eud97-legacy-classic.scm' if classic else 'eud97-legacy-bw.scx'
        data = make(classic); (a.output_dir/name).write_bytes(data)
        rows.append(dict(file=name, sha256=hashlib.sha256(data).hexdigest(), license='CC0-1.0'))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows, indent=2)+'\n')
    print(json.dumps(rows))
