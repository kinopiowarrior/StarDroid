#!/usr/bin/env python3
"""Original CC0 text-table, classic operand-width and real PCM regression maps."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory_condition
from create_ums_fixtures89 import chunk,strings,condition,action,trigger
from create_eud_archive101 import pack_files
from create_audio_flow102 import pcm

def wide(values):
    head=4*(len(values)+1);offsets=[];body=b''
    for value in values:offsets.append(head+len(body));body+=value.encode()+b'\0'
    return struct.pack('<I',len(values))+b''.join(struct.pack('<I',x)for x in offsets)+body

def main(out):
    out.mkdir(parents=True,exist_ok=True)
    classic=strings(['Text106','\x03Visible classic text','staredit\\wav\\tone-a.wav'])
    replacement=strings(['Replacement','\x04Replacement text','staredit\\wav\\tone-a.wav'])
    wx=wide(['Wide106','Wide low text','staredit\\wav\\tone-a.wav']);large=['']*65538;large[0]='Wide high106';large[1]='Wide low text';large[65537]='Wide actual high text'
    cases={
      'classic-short':(205,[('STR ',classic),('STR ',b''),('STR ',b'X')]),
      'classic-valid':(205,[('STR ',classic)]),
      'classic-replace':(205,[('STR ',classic),('STR ',replacement)]),
      'classic-zero':(205,[('STR ',classic),('STR ',b'\0\0')]),
      'classic-truncated':(205,[('STR ',classic),('STR ',struct.pack('<HH',400,4)+b'New\0')]),
      'classic-invalid':(205,[('STR ',classic),('STR ',struct.pack('<HH',1,65000))]),
      'legacy-prevents-wide':(205,[('STR ',b'X'),('STRx',wx)]),
      'absent-legacy-wide':(205,[('STRx',wx)]),
      'modern-wide-short':(206,[('STR ',classic),('STRx',wx)]+[('STRx',b'X'*n)for n in range(4)]),
      'modern-wide-zero':(206,[('STR ',classic),('STRx',wx),('STRx',bytes(4))]),
      'modern-wide-invalid':(206,[('STR ',classic),('STRx',wx),('STRx',struct.pack('<II',1,0x7fffffff))]),
      'modern-short-fallback':(206,[('STR ',classic),('STRx',b'XYZ')]),
      'wide-high':(206,[('STRx',wide(large))]),
      'classic-actions':(205,[('STR ',classic),('STR ',b'X')]),
    }
    for name,(version,tables)in cases.items():
      sec=base('Text106');sec.pop('STR ',None);sec['VER ']=struct.pack('<H',version)
      rows=[trigger([memory_condition(0x58a364,0,mask=0)],[action(3)],owners=(0,1))]
      if name=='classic-actions':
        rows+=[trigger([condition(22)],[action(12,text=0xffff0002),action(9,text=0x80000002),action(8,sound=0xffff0003),action(7,location=1,text=0x12340002,sound=0x80000003,time=200,value=5000,unit=0,modifier=7)],owners=(0,1))]
      sec['TRIG']=b''.join(rows)
      chk=b''.join(chunk(k,v)for k,v in sec.items())+b''.join(chunk(k,v)for k,v in tables)
      (out/(name+'.scx')).write_bytes(pack_files({'staredit\\scenario.chk':chk,'staredit\\wav\\tone-a.wav':pcm()}))
    (out/'fixtures106.json').write_text(json.dumps(dict(license='CC0-1.0',files={p.name:hashlib.sha256(p.read_bytes()).hexdigest()for p in sorted(out.glob('*.scx'))}),indent=2)+'\n')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);main(p.parse_args().output_dir)
