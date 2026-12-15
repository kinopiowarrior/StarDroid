#!/usr/bin/env python3
"""Original CC0 trigger-authored171 read-view continuation fixture."""
from pathlib import Path
import sys, hashlib, json
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import trigger, chunk, mpq

sec = base('Build171 player totals continuation')
sec['OWNR'] = bytes([6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7])
sec['TRIG'] = trigger(
    [memory_condition(0x57f23c, 32, comparison=0),
     memory_condition(0x581ea4, 0)],
    [memory(0x59cca8+0x94, 37, mask=0xffff),
     memory(0x59cca8+0x104, 77<<16, mask=0xff0000)])
data = mpq(b''.join(chunk(k, v) for k, v in sec.items()))
path = Path(sys.argv[1]) / 'capability171.scx'
path.parent.mkdir(parents=True, exist_ok=True)
path.write_bytes(data)
print(json.dumps({'file': path.name, 'bytes': len(data),
                  'sha256': hashlib.sha256(data).hexdigest(), 'license': 'CC0-1.0'}))
