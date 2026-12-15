#!/usr/bin/env python3
"""Generate original map fixtures for all eight CASC terrain formats."""
from pathlib import Path
import argparse, struct, subprocess, sys
from create_eud_vm95 import base, memory_condition
from create_ums_fixtures89 import action, chunk, mpq, trigger
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--output-dir',type=Path,required=True)
a=p.parse_args();out=a.output_dir.resolve();out.mkdir(parents=True,exist_ok=True)
for generator in ['create_terrain110.py','create_eud_terrain99.py']:
    subprocess.run([sys.executable,str(Path(__file__).with_name(generator)),
                    '--output-dir',str(out)],check=True)
for era in range(8):
    sections=base('VX4EX terrain 140 regression')
    sections['ERA ']=struct.pack('<H',era)
    sections['TRIG']=trigger([memory_condition(0x58a364,0,mask=0)],[action(3)],owners=(0,))
    (out/f'vx4ex140-{era}.scx').write_bytes(mpq(b''.join(chunk(k,v) for k,v in sections.items())))
