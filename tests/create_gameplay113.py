#!/usr/bin/env python3
"""Original CC0 fixtures for SCV contextual construction/repair and Lurker orders."""
from pathlib import Path
import argparse, hashlib, json, struct
from create_ums_fixtures89 import chunk, strings, unit, condition, action, trigger, mpq

def scenario(destroy,network=False):
    s={'VER ':struct.pack('<H',205),'TYPE':b'RAWB','DIM ':struct.pack('<HH',64,64),
       'ERA ':struct.pack('<H',5),'OWNR':bytes([6,6 if network else 5,0,0,0,0,0,0,0,0,0,7]),
       'SIDE':bytes([1,1,1,1,1,1,1,1,1,1,1,7]),
       'STR ':strings(['Contextual gameplay113','Original regression fixture. CC0-1.0.']),
       'SPRP':struct.pack('<HH',1,2),'FORC':bytes([0,1,2,2,2,2,2,2])+bytes(8)+bytes(4),
       'VCOD':bytes(1040),'MTXM':struct.pack('<H',58)*(64*64),'THG2':b'',
       'MASK':bytes([255])*(64*64),'COLR':bytes(range(8)),'UPRP':bytes(1280),
       'PUNI':bytes([1])*5700,'UNIx':bytes([1])*228+bytes(4168-228),
       'UPGx':bytes([1])*61+bytes(733),'TECx':bytes([1])*44+bytes(352),
       'PUPx':bytes(12*61*2)+bytes([3])*61+bytes(61)+bytes([1])*(12*61),
       'PTEx':bytes([1])*(44*38)}
    locations=bytearray(255*20)
    for index,bounds in [(0,(700,420,940,670)),(63,(0,0,2048,2048))]:
        struct.pack_into('<4IHH',locations,index*20,*bounds,0,0)
    s['MRGN']=bytes(locations)
    units=[(106,0,384,320,100),(7,0,704,512,100),(7,0,512,768,100),
           (8,0,1088,768,50),(0,0,1280,768,50),(2,0,1280,960,100),
           (103,0,1024,1024,100),(8,1,1760,1760,50),
           (106,1,1760,1440,100),(7,1,1600,1440,100)]
    s['UNIT']=b''.join(unit(t,o,x,y,i+1,hp=hp)for i,(t,o,x,y,hp)in enumerate(units))
    init=trigger([condition(22)],[action(26,group=0,value=2000,modifier=7),
            action(26,group=0,unit=1,value=2000,modifier=7)])
    kill=trigger([condition(12,count=12)],[action(23,location=1,group=0,unit=7,modifier=0)])
    s['TRIG']=init+(kill if destroy else b'')
    return b''.join(chunk(k,v)for k,v in s.items())
def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args()
    a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for destroy,network in ((False,False),(True,False),(False,True)):
        name='gameplay113-'+('network'if network else 'destroyed'if destroy else'stopped')+'.scx';b=mpq(scenario(destroy,network))
        (a.output_dir/name).write_bytes(b);rows.append(dict(file=name,sha256=hashlib.sha256(b).hexdigest(),license='CC0-1.0',regressionOnly=True))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
