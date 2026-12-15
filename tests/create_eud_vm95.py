#!/usr/bin/env python3
"""Create original CC0 EUD VM fixtures; no downloaded map/game data is read."""
from pathlib import Path
import argparse, hashlib, json, struct
from create_ums_fixtures89 import chunk, strings, unit, condition, action, trigger, mpq, defaults

ROOT=Path(__file__).resolve().parents[1]
DEATH=0x58a364; CP=0x6509b0; TRIG=0x10000000; STR=0x191943c8; STR_NODE=256
def epd(address):return ((address-DEATH)//4)&0xffffffff
def memory(address,value,modifier=7,mask=None,disabled=False):
    a=bytearray(action(45,group=epd(address),value=value,modifier=modifier,flags=2 if disabled else 0))
    if mask is not None:struct.pack_into('<I',a,0,mask);struct.pack_into('<H',a,30,0x4353)
    return bytes(a)
def memory_condition(address,value=0,comparison=10,mask=None,disabled=False):
    c=bytearray(condition(15,group=epd(address),count=value,comparison=comparison))
    if mask is not None:struct.pack_into('<I',c,0,mask);struct.pack_into('<H',c,18,0x4353)
    if disabled:c[17]|=2
    return bytes(c)
def with_flags(t,flags):
    t=bytearray(t);struct.pack_into('<I',t,2368,flags);return bytes(t)
def base(name):
    sec={'VER ':struct.pack('<H',205),'TYPE':b'RAWB','DIM ':struct.pack('<HH',64,64),
        'ERA ':struct.pack('<H',5),'OWNR':bytes([6,6,0,0,0,0,0,0,0,0,0,7]),
        'SIDE':bytes([1,1,1,1,1,1,1,1,1,1,1,7]),'STR ':strings([name,'Original EUD regression. CC0-1.0.']),
        'SPRP':struct.pack('<HH',1,2),'FORC':bytes(8)+bytes(8)+bytes([2|4|8,0,0,0]),
        'VCOD':bytes(1040),'MTXM':struct.pack('<H',58)*(64*64),'THG2':b'',
        'MASK':bytes([255])*(64*64),'COLR':bytes(range(8)),'UPRP':bytes(1280)}
    sec.update(defaults());locations=bytearray(255*20);struct.pack_into('<4IHH',locations,0,0,0,2048,2048,0,0)
    sec['MRGN']=bytes(locations);sec['UNIT']=unit(0,0,256,256,1)+unit(0,1,512,256,2)
    return sec
def scenario(kind):
    sec=base('EUD VM '+kind)
    noop=trigger([memory_condition(DEATH,0,mask=0)],[action(3)],owners=(0,1))
    if kind=='arithmetic':triggers=[trigger([memory_condition(DEATH,0,mask=0)],
        [memory(DEATH,0,mask=0),action(3)],owners=(0,1))]
    elif kind=='ordinary':
        triggers=[trigger([condition(22)],[action(26,value=1234,modifier=7),action(45,unit=50,value=7,modifier=7),action(3)],owners=(0,1))]
    elif kind=='ordinary-eud':
        triggers=[noop,trigger([condition(22)],[action(26,value=1234,modifier=7),action(45,unit=50,value=7,modifier=7),action(3)],owners=(0,1))]
    elif kind in('detect-disabled-zero','detect-zero-stop'):
        zero=bytearray(32)
        if kind=='detect-disabled-zero':zero[28]=2
        triggers=[trigger([condition(22)],[bytes(zero),memory(DEATH+48*127,777)])]
    elif kind=='players':
        triggers=[trigger([memory_condition(DEATH,0,mask=0)],
            [action(45,group=13,unit=50,value=100,modifier=8),memory(CP,1,8),
             action(45,group=13,unit=51,value=200,modifier=7),memory(CP,1,9),action(3)],owners=(0,1))]
    elif kind=='flow':
        # A write changes the value of a later action in the SAME running node.
        # A second write changes the next trigger's action. T1 skips T2 through
        # its live next pointer; T3 enters a full raw2408-byte node in STR.
        t0=trigger([condition(22)],[memory(TRIG+328+32*2+20,77),memory(TRIG+2408+328+20,1234),
            action(45,group=0,unit=102,value=1,modifier=7),memory(CP,epd(DEATH+48*100)),
            action(45,group=13,unit=0,value=0x89abcdef,modifier=7),memory(CP,0)])
        t1=trigger([condition(22)],[action(26,group=0,value=1,modifier=7),memory(TRIG+2408+4,TRIG+3*2408)])
        t2=trigger([condition(22)],[action(26,group=0,value=999,modifier=7)])
        t3=trigger([condition(22)],[memory(TRIG+3*2408+4,STR+STR_NODE)])
        node=struct.pack('<II',TRIG+3*2408,(~0x51a284)&0xffffffff)+trigger([condition(22)],
            [action(26,group=0,unit=1,value=222,modifier=7),action(45,group=0,unit=101,value=55,modifier=7)])
        sec['STR ']+=bytes(STR_NODE-len(sec['STR ']))+node
        triggers=[t0,t1,t2,t3]
    elif kind=='flags':
        disabled_condition=memory_condition(0x12345678,disabled=True)
        triggers=[noop,trigger([disabled_condition],[action(45,group=0,unit=110,value=11,modifier=7)]),
            trigger([condition(22)],[memory(0x12345678,1,disabled=True),action(45,group=0,unit=111,value=22,modifier=7)]),
            trigger([bytes(20),memory_condition(0x12345678)],[action(45,group=0,unit=112,value=33,modifier=7)]),
            trigger([condition(22)],[bytes(32),memory(0x12345678,1),action(45,group=0,unit=113,value=44,modifier=7)]),
            with_flags(trigger([memory_condition(0x12345678)],[memory(0x12345678,1)]),8),
            trigger([memory_condition(0x12345678)],[memory(0x12345678,1)],owners=()),
            trigger([condition(22)],[action(0,flags=2),action(45,group=0,unit=114,value=55,modifier=7)])]
    elif kind=='wait':
        triggers=[noop,trigger([condition(22)],[action(45,group=13,unit=120,value=1,modifier=8),
            action(4,time=504),action(45,group=13,unit=121,value=1,modifier=8),action(3)],owners=(0,1))]
    elif kind in('victory-ordinary','victory-eud'):
        triggers=([noop]if kind=='victory-eud'else[])+[
            trigger([condition(22)],[action(45,group=13,unit=130,value=1,modifier=8),action(3)],owners=(0,1)),
            trigger([condition(22)],[action(1),action(3)],owners=(0,))]
    elif kind=='context-padding':
        # CurrentPlayer is an EPD between two nodes. Ignored player fields of
        # Always, Comment, Preserve, Switch and countdown/debug actions must
        # not be interpreted as player operands.
        t0=trigger([condition(22)],[memory(CP,epd(DEATH+48*100)),action(47,group=13),action(3,group=14)])
        t1=trigger([condition(22,group=13),condition(12,group=14,count=0,comparison=0)],
            [action(13,group=15,value=9,modifier=4),action(14,group=16,time=17,modifier=7),
             action(54,group=26),action(55,group=13),action(58,group=14),action(59,group=15),
             memory(DEATH+48*126,123),memory(CP,0)])
        triggers=[t0,t1]
    elif kind=='relative-give':
        triggers=[trigger([condition(22)],[memory(CP,epd(DEATH+48*100)),
            action(48,group=0,value=13,location=1,unit=0,modifier=1)])]
    elif kind=='readshadow':
        # Legacy bit readers temporarily subtract from native read-only fields,
        # consume the changed value, then restore it before ending the pass.
        triggers=[trigger([condition(22)],[memory(0x57f23c,1,9),memory(0x4fe544,0x100,9),
                    memory(0x30001000,0x100,9)]),
            trigger([memory_condition(0x57f23c,1),memory_condition(0x4fe544,0x15021900),
                     memory_condition(0x30001000,0x1a514f4d)],
                    [action(45,group=0,unit=125,value=99,modifier=7),memory(0x57f23c,1,8),
                     memory(0x4fe544,0x100,8),memory(0x30001000,0x100,8)])]
    elif kind=='readonly-head':
        triggers=[trigger([condition(22)],[memory(0x628430,0)])]
    elif kind in('readonly-write','readonly-wait'):
        actions=[memory(0x57f23c,1,9)]
        if kind=='readonly-wait':actions += [action(4,time=504),memory(0x57f23c,1,8)]
        triggers=[trigger([condition(22)],actions)]
    elif kind=='loop':
        triggers=[trigger([condition(22)],[memory(TRIG+4,TRIG),action(3)])]
    else:raise ValueError(kind)
    sec['TRIG']=b''.join(triggers)
    return b''.join(chunk(k,v)for k,v in sec.items())
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,default=ROOT/'build-native/eud95-fixtures');a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for kind in('arithmetic','ordinary','ordinary-eud','detect-disabled-zero','detect-zero-stop','players','flow','flags','wait','victory-ordinary','victory-eud','context-padding','relative-give','readshadow','readonly-head','readonly-write','readonly-wait','loop'):
        chk=scenario(kind);archive=mpq(chk);stem='eud95-'+kind
        (a.output_dir/(stem+'.chk')).write_bytes(chk);(a.output_dir/(stem+'.scx')).write_bytes(archive)
        rows.append(dict(kind=kind,file=stem+'.scx',sha256=hashlib.sha256(archive).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n');print(json.dumps(rows))
if __name__=='__main__':main()
