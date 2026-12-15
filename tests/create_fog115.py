#!/usr/bin/env python3
"""CC0 empty explored arena for native fog rendering tests."""
from pathlib import Path
import argparse,struct
from create_ums_fixtures89 import chunk,strings,unit,mpq
p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
fields={'VER ':struct.pack('<H',205),'TYPE':b'RAWB','DIM ':struct.pack('<HH',64,64),'ERA ':struct.pack('<H',5),'OWNR':bytes([6,5]+[0]*9+[7]),'SIDE':bytes([1]*11+[7]),'STR ':strings(['Fog115','Original CC0 regression fixture.']),'SPRP':struct.pack('<HH',1,2),'FORC':bytes(20),'VCOD':bytes(1040),'MTXM':struct.pack('<H',58)*(64*64),'THG2':b'','MASK':bytes([0])*(64*64),'COLR':bytes(range(8)),'MRGN':bytes(5100),'TRIG':b'','UPRP':bytes(1280),'PUNI':bytes([1])*5700,'UNIx':bytes([1])*228+bytes(4168-228),'UPGx':bytes([1])*61+bytes(733),'TECx':bytes([1])*44+bytes(352),'PUPx':bytes(12*61*2)+bytes([3])*61+bytes(61)+bytes([1])*(12*61),'PTEx':bytes([1])*(44*38),'UNIT':unit(7,0,128,128,1)}
(a.output_dir/'fog115.scx').write_bytes(mpq(b''.join(chunk(k,v)for k,v in fields.items())))
