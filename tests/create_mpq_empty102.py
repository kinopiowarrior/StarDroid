#!/usr/bin/env python3
"""CC0 fixtures for bounded zero-length MPQ sectors, including a playable CHK."""
from pathlib import Path
import argparse, struct, zlib
from create_ums_fixtures89 import cipher, hash_name
from create_eud_save95 import make
from create_mpq_zlib100 import implode_literals

NAME='staredit\\scenario.chk'
def sparse_archive(data,empty=None,encrypted=False,crc=False,sector=512,mixed=False,offset=176,fix_key=False,protected_size=False,bad=None):
 key=hash_name('scenario.chk',3)
 if fix_key:key=((key+offset)^len(data))&0xffffffff
 parts=[]
 for index,at in enumerate(range(0,len(data),sector)):
  raw=data[at:at+sector]
  zero=(not any(raw)) if empty is None else index in empty
  if zero:
   if any(raw):raise ValueError('Sparse sector would discard authored bytes')
   packed=b''
  else:
   compressed=zlib.compress(raw,9)
   packed=b'\x0a'+implode_literals(compressed) if mixed and index%2 else b'\x02'+compressed
   if len(packed)>=len(raw):packed=raw
  if encrypted:
   n=len(packed)&~3;packed=cipher(packed[:n],(key+index)&0xffffffff,True)+packed[n:]
  parts.append(packed)
 offsets=[4*(len(parts)+1+bool(crc))]
 for part in parts:offsets.append(offsets[-1]+len(part))
 checksums=bytes(4*len(parts)) if crc else b''
 if crc:offsets.append(offsets[-1]+len(checksums))
 if bad=='descending':offsets[2]=offsets[1]-1
 if bad=='overlap':offsets[0]-=1
 if bad=='outside':offsets[-1]=0xffffffff
 if bad=='checksum-end':offsets[-1]=offsets[-2]-1
 table=struct.pack('<'+'I'*len(offsets),*offsets)
 if encrypted:table=cipher(table,(key-1)&0xffffffff,True)
 wire=table+b''.join(parts)+checksums
 flags=0x80000200|(0x10000 if encrypted else 0)|(0x20000 if fix_key else 0)|(0x4000000 if crc else 0)
 hashes=bytearray(b'\xff'*128);struct.pack_into('<IIHHI',hashes,hash_name(NAME,0)%8*16,hash_name(NAME,1),hash_name(NAME,2),0,0,0)
 block=struct.pack('<4I',offset,0xffffffff if protected_size else len(wire),len(data),flags)
 shift=(sector//512).bit_length()-1
 prefix=struct.pack('<4sIIHHIIII',b'MPQ\x1a',32,offset+len(wire),0,shift,32,160,8,1)+cipher(hashes,hash_name('(hash table)',3),True)+cipher(block,hash_name('(block table)',3),True)
 if offset<len(prefix):raise ValueError('File data overlaps archive metadata')
 return prefix+bytes(offset-len(prefix))+wire

def scenario():
 base=make();padding=bytes(8192)
 return base+b'JUNK'+struct.pack('<I',len(padding))+padding
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=Path);a=p.parse_args();a.output.parent.mkdir(parents=True,exist_ok=True)
 a.output.write_bytes(sparse_archive(scenario(),encrypted=True,crc=True,mixed=True));print(a.output)
