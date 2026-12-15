#!/usr/bin/env python3
"""Original CC0 fixtures for passive extended-owner admission; no game assets."""
from pathlib import Path
import argparse,struct,sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from create_ums_fixtures89 import scenario,chunk,unit,mpq
from scan_ums_corpus90 import sections

def create(destination):
    destination.mkdir(parents=True,exist_ok=True)
    sec={k:v[-1] for k,v in sections(scenario('settings-human-only')).items()}
    sec['DIM ']=struct.pack('<HH',128,128);sec['MTXM']=struct.pack('<H',58)*128*128;sec['MASK']=bytes([255])*128*128
    sec['OWNR']=bytes([6]+[0]*10+[7]);sec['SIDE']=bytes([1]*11+[7]);sec['FORC']=bytes(20);sec['TRIG']=b''
    loc=bytearray(255*20);struct.pack_into('<4I',loc,0,0,0,4096,4096);sec['MRGN']=bytes(loc)
    def u(typ,owner,x,y,invincible=True):
        b=bytearray(unit(typ,owner,x,y,owner+1))
        if invincible:struct.pack_into('<H',b,12,16);struct.pack_into('<H',b,26,16)
        return bytes(b)
    placed=b''.join(u(215,owner,192+(owner%16)*192,192+(owner//16)*192) for owner in range(12,256))
    placed+=u(215,11,64,64)+u(214,0,64,64,False)
    placed+=b''.join(u(214,owner,2000,2000,False) for owner in range(8,256))
    sec['UNIT']=placed
    def save(name,values):
        chk=b''.join(chunk(k,v) for k,v in values.items());(destination/(name+'.scx')).write_bytes(mpq(chk));(destination/(name+'.chk')).write_bytes(chk)
    save('owners-passive',sec)
    simple=dict(sec);simple['UNIT']=u(215,11,64,64)+u(214,0,64,64,False);save('owners-legacy',simple)
    disabled=dict(simple);disabled['THG2']=struct.pack('<HHHBBH',116,3000,3000,12,0,0x8000)+struct.pack('<HHHBBH',116,3500,3000,11,0,0x8000);save('owners-disabled',disabled)
    for typ,owner,invincible,hp,name in [(0,199,True,100,'armed'),(106,132,False,0,'memory'),(215,199,False,100,'live-powerup'),(215,199,True,0,'dying')]:
        bad=dict(simple);obj=bytearray(u(typ,owner,500,500,invincible));obj[17]=hp;bad['UNIT']+=obj;save('owners-reject-'+name,bad)
    temporary=dict(simple);obj=bytearray(u(215,199,500,500));struct.pack_into('<H',obj,12,24);struct.pack_into('<H',obj,26,24);temporary['UNIT']+=obj;save('owners-reject-hallucinated',temporary)
    pure=dict(simple);pure['THG2']=b''.join(struct.pack('<HHHBBH',0,192+(o%16)*192,192+(o//16)*192,o,0,0x1000) for o in range(12,256));save('owners-pure-sprites',pure)
    print(destination)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('destination',type=Path);create(p.parse_args().destination)
