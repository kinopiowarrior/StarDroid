#!/usr/bin/env python3
"""Original CC0 AI defense scenarios; no game asset is embedded."""
from pathlib import Path
import argparse,struct,json,hashlib
from create_eud_vm95 import base,memory,STR
from create_ums_fixtures89 import unit,chunk,action,condition,trigger,mpq,defaults

def scenario(combat):
    sec=base('AI defense97 '+('combat' if combat else 'logic'))
    sec['DIM ']=struct.pack('<HH',64,64)
    sec['ERA ']=struct.pack('<H',5)
    sec['MTXM']=struct.pack('<H',58)*4096
    sec['MASK']=bytes([255])*4096
    sec['OWNR']=bytes([6,5,0,0,0,0,0,0,0,0,0,7])
    sec['SIDE']=bytes([1,1,1,1,1,1,1,1,1,1,1,7])
    sec['FORC']=bytes([0,1,2,2,2,2,2,2])+bytes(12)
    sec.update(defaults());sec['PUNI']=bytes([1])*5700
    locations=bytearray(255*20)
    for n,bounds in [(0,(768,768,1280,1280)),(1,(1408,928,1472,992)),(63,(0,0,2048,2048))]:struct.pack_into('<4IHH',locations,n*20,*bounds,0,0)
    sec['MRGN']=bytes(locations)
    placed=[(106,1,896,896),(109,1,1216,1024),(111,1,960,1152),(113,1,800,1152),(0,0,1856,1856)]
    sec['UNIT']=b''.join(unit(*u,i+1) for i,u in enumerate(placed))
    # Native custom bytecode: start town, disable implicit farms, use Marines,
    # build one Marine plus two Vultures per GG batch, then stop the thread.
    code=bytes([3,23,1,0,0,19,1,0,0,19,2,2,0,36])
    ground=4+len(code)
    # A separate bounded groundmap_jump script: wait4, branch, seed false/true, stop.
    code+=bytes([2,4,0,60])+struct.pack('<H',ground+12)+bytes([105])+struct.pack('<I',0x11223344)+bytes([36,105])+struct.pack('<I',0x55667788)+bytes([36])
    resource=4+len(code)
    code+=bytes([84])+struct.pack('<3H',500,300,resource+13)+bytes([105])+struct.pack('<I',0x11223344)+bytes([36,105])+struct.pack('<I',0x55667788)+bytes([36])
    race=4+len(code)
    code+=bytes([57])+struct.pack('<3H',race+13,race+19,race+25)
    for value in (0x99999999,0x11111111,0x22222222,0x33333333):code+=bytes([105])+struct.pack('<I',value)+bytes([36])
    panic=4+len(code)
    code+=bytes([68])+struct.pack('<H',panic+9)+bytes([105])+struct.pack('<I',0x44332211)+bytes([36,3,6,1,106,0,100,36])
    guard=4+len(code)
    code+=bytes([63,37,0,36])
    data=bytearray(struct.pack('<I',4+len(code))+code)
    data+=struct.pack('<4sIII',b'D97A',4,0,0)+struct.pack('<4sIII',b'G97A',ground,0,0)+struct.pack('<4sIII',b'R97A',resource,0,0)+struct.pack('<4sIII',b'T97A',race,0,0)+struct.pack('<4sIII',b'P97A',panic,0,0)+struct.pack('<4sIII',b'Q97A',guard,0,0)+bytes(16)
    raw=bytearray(sec['STR ']);raw+=bytes(512-len(raw));raw+=data;sec['STR ']=bytes(raw)
    actions=[memory(0x68c104,STR+512),action(26,value=5000,modifier=7),action(26,unit=1,value=5000,modifier=7),action(16,location=1,value=int.from_bytes(b'D97A','little'))]
    sec['TRIG']=trigger([condition(22)],actions,owners=(1,))
    if combat:
        sec['TRIG']+=trigger([condition(12,count=2)],[action(44,location=2,group=0,unit=0,modifier=4),action(46,location=2,group=0,unit=0,value=1,modifier=0)])
    return mpq(b''.join(chunk(k,v) for k,v in sec.items()))

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    rows=[]
    for combat in (False,True):
        name='ai97-'+('combat' if combat else 'logic')+'.scx';data=scenario(combat);(a.output_dir/name).write_bytes(data)
        rows.append(dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True))
    print(json.dumps(rows,indent=2))
if __name__=='__main__':main()
