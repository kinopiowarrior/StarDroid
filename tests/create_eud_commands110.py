#!/usr/bin/env python3
"""Original CC0 standard gameplay command fixtures, with no third-party inputs."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,condition,trigger,unit,mpq,strings
from create_eud_commands108 import scene as production108
from create_eud_commands105 import scene as commands105

def classic(index):return 0x800 | (1 if index==0 else 1701-index)
def select(index):return bytes([9,1])+struct.pack('<H',classic(index))
def scene(authored):
    sec=base('EUD110 standard gameplay commands')
    sec['STR ']=strings(['EUD110 standard gameplay commands','CC0-1.0. Right-click trains fighters, stimulates, burrows, cloaks and upgrades. Left-click reverses modes and cancels upgrade.'])
    sec['PUNI']=bytes([1])*5700
    defaults=bytearray(sec['UNIx']);defaults[:228]=bytes([1])*228;sec['UNIx']=bytes(defaults)
    tech=bytearray([1]*(12*44)+[0]*(12*44)+[1]*44+[0]*44+[0]*(12*44))
    for owner in range(12):
        for t in (0,5,9,10,11,32):tech[12*44+owner*44+t]=1
    sec['PTEx']=bytes(tech)
    sec['PUPx']=bytes([3]*(12*61)+[0]*(12*61)+[3]*61+[0]*61+[0]*(12*61))
    units=[]
    for owner in range(2):
        dx=owner*1024
        for typ,x,y in ((83,128,192),(72,320,192),(0,512,192),(38,704,192),(8,128,448),(122,384,448),(156,768,448)):
            units.append(unit(typ,owner,x+dx,y,len(units)+1))
    sec['UNIT']=b''.join(units)
    scripts=[trigger([memory_condition(0x57f23c,0,comparison=0)],[memory(0x6509a0,0),action(3)])]
    scripts.append(trigger([condition(22)],[action(26,value=10000,unit=0,modifier=7),action(26,value=10000,unit=1,modifier=7)],owners=(0,1)))
    if authored:
        for owner in range(2):
            o=owner*7
            batches=[(8,select(o)+b'\x27'+select(o+1)+b'\x27'+select(o+2)+b'\x36'+select(o+3)+b'\x2c\0'+select(o+4)+b'\x21\0'+select(o+5)+b'\x32\0'+b'\x0d'+struct.pack('<H',1<<(1-owner))+b'\x0e'+struct.pack('<I',0x00ffffff)),
                     (2,select(o+3)+b'\x2d\0'+select(o+4)+b'\x22\0'+select(o+5)+b'\x33'+select(o)+b'\x1c'+select(o+1)+b'\x1b')]
            for flag,packet in batches:
                writes=[]
                for at in range(0,len(packet),4):
                    part=packet[at:at+4];writes.append(memory(0x654880+at,int.from_bytes(part,'little'),mask=(1<<(8*len(part)))-1))
                scripts.append(trigger([memory_condition(0x6cddc0,flag,mask=0x2b)],writes+[memory(0x654aa0,len(packet))],owners=(owner,)))
    sec['TRIG']=b''.join(scripts)
    return b''.join(chunk(tag,data)for tag,data in sec.items())
def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    cases=[('eud110-gameplay-inert.scx',scene(False),False),('eud110-gameplay-authored.scx',scene(True),True),('eud108-production-inert.scx',production108(False),False),('eud108-production-authored.scx',production108(True),False)]
    cases += [(f'eud105-commands-{n}.scx',commands105(v,r),False)for n,v,r in [('inert',False,False),('authored',True,False),('resume',True,True)]]
    for name,chk,deliver in cases:
        raw=mpq(chk);(a.output_dir/name).write_bytes(raw);rows.append(dict(file=name,sha256=hashlib.sha256(raw).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True,deliver=deliver))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
