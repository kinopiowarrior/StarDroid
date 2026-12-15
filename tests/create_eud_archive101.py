#!/usr/bin/env python3
"""CC0 regression map using classic destructive pointer copies and list edits.

The generated trigger program implements SCMLoader's documented operation, not
a map-name exception. Its resource files contain only original synthetic data.
"""
from pathlib import Path
import argparse,json,struct
from create_ums_fixtures89 import scenario,chunk,condition,action,trigger,cipher,hash_name,strings,unit

def pack_files(files):
    count=8
    while count<len(files)*2:count*=2
    hashes=bytearray(b'\xff'*(16*count));blocks=bytearray();payload=bytearray()
    offset=32+len(hashes)+16*len(files)
    for index,(name,data) in enumerate(files.items()):
        slot=hash_name(name,0)%count
        while struct.unpack_from('<I',hashes,slot*16+12)[0]!=0xffffffff:slot=(slot+1)%count
        struct.pack_into('<IIHHI',hashes,slot*16,hash_name(name,1),hash_name(name,2),0,0,index)
        blocks.extend(struct.pack('<4I',offset+len(payload),len(data),len(data),0x80000000))
        payload.extend(data)
    return (struct.pack('<4sIIHHIIII',b'MPQ\x1a',32,offset+len(payload),0,3,32,32+len(hashes),count,len(files))
            +cipher(hashes,hash_name('(hash table)',3),True)
            +cipher(blocks,hash_name('(block table)',3),True)+payload)

def epd(address):return ((address-0x58a364)&0xffffffff)//4
def program():
    rows=[];cp=epd(0x6509b0);tail=epd(0x1505adfc);head=epd(0x1505ae00)
    a,b,c=map(epd,(0x58d748,0x58d74c,0x58d750));scratch=epd(0x58ce10)
    def emit(actions,extra=()):
        rows.append(trigger([condition(15,group=epd(0x57f23c),count=2,comparison=10),*extra],actions,owners=(0,)))
    def setv(dst,value,modifier=7):return action(45,group=dst,value=value&0xffffffff,modifier=modifier)
    def copy(dst,src,pointer=False):
        emit([setv(dst,epd(0) if pointer else 0)])
        for bit in range(31,1,-1):
            value=1<<bit
            emit([setv(src,value,9),setv(dst,value//4 if pointer else value,8),setv(scratch,value,8)],
                 [condition(15,group=src,count=value)])
        for bit in range(31,1,-1):
            value=1<<bit
            emit([setv(src,value,8),setv(scratch,value,9)],[condition(15,group=scratch,count=value)])
    copy(a,tail);copy(cp,a,True);copy(b,13);copy(cp,b,True)
    emit([setv(cp,1,8)]);emit([setv(13,0xeafa5203)]);copy(tail,b);copy(c,head)
    copy(cp,a,True);emit([setv(13,0x1505adfc),setv(cp,1,8)])
    copy(13,c);copy(cp,c,True);copy(13,a);copy(head,a);emit([setv(cp,0)])
    return b''.join(rows)

def make(invalid=False):
    raw=scenario('settings');sections={};at=0
    while at<len(raw):
        tag=raw[at:at+4].decode();n=struct.unpack_from('<I',raw,at+4)[0];sections[tag]=raw[at+8:at+8+n];at+=8+n
    sections['STR ']=strings(['Archive Search Regression','Original CC0 SCMLoader-style list/resource regression.',
        'Defenders','Waves','Rescue','Unused','Inspect archive search order.','Waves defeated','Veteran Marine'])
    sections['TRIG']=program()
    if invalid:
        sections['TRIG']+=trigger([condition(15,group=epd(0x57f23c),count=2,comparison=10)],
            [action(45,group=epd(0x1505ae00),value=0x30000008,modifier=7)],owners=(0,))
    return b''.join(chunk(tag,data)for tag,data in sections.items())

def make_repulse():
    raw=scenario('settings');sections={};at=0
    while at<len(raw):
        tag=raw[at:at+4].decode();n=struct.unpack_from('<I',raw,at+4)[0];sections[tag]=raw[at+8:at+8+n];at+=8+n
    sections['STR ']=strings(['Air Repulsion Read Regression','Original CC0 live grid and destructive pointer-reader regression.',
        'Defenders','Waves','Rescue','Unused','Inspect air collision cells.','Waves defeated','Veteran Marine'])
    sections['UNIT']=unit(8,0,120,120,1)+unit(8,0,128,120,2) # Two Wraiths in cell(2,2).
    rows=[];cp=epd(0x6509b0);scratch=epd(0x58b008)
    def emit(actions,extra=()):
        rows.append(trigger([condition(15,group=epd(0x57f23c),count=2,comparison=10),*extra],actions,owners=(0,)))
    def setv(dst,value,modifier=7):return action(45,group=dst,value=value&0xffffffff,modifier=modifier)
    def copy(dst,src,pointer=False):
        emit([setv(dst,epd(0) if pointer else 0)])
        for bit in range(31,1 if pointer else -1,-1):
            value=1<<bit
            emit([setv(src,value,9),setv(dst,value//4 if pointer else value,8),setv(scratch,value,8)],
                 [condition(15,group=src,count=value)])
        for bit in range(31,1 if pointer else -1,-1):
            value=1<<bit
            emit([setv(src,value,8),setv(scratch,value,9)],[condition(15,group=scratch,count=value)])
    copy(epd(0x58b000),epd(0x6d5cd8));copy(cp,epd(0x6d5cd8),True)
    emit([setv(cp,(2*171+2)//4,8)]);copy(epd(0x58b004),13);emit([setv(cp,0)])
    sections['TRIG']=b''.join(rows)
    return b''.join(chunk(tag,data)for tag,data in sections.items())

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=Path);args=p.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    resource=strings(['Map resource101','Second original string'])
    # A valid single-frame GRP conflicts with the already loaded 228-frame
    # original. Restoring an original frame-header overlay must not lazily load
    # this replacement as its validation baseline after the list splice.
    tiny_grp=struct.pack('<HHHBBBBIHBB',1,1,1,0,0,1,1,14,2,1,17)
    files={'staredit\\scenario.chk':make(),'rez\\network.tbl':resource,'eud101\\only-map.bin':b'original map resource101',
           'unit\\wirefram\\wirefram.grp':tiny_grp}
    path=args.output/'eud-archive-search101.scx';path.write_bytes(pack_files(files))
    invalid=dict(files);invalid['staredit\\scenario.chk']=make(True)
    (args.output/'eud-archive-invalid101.scx').write_bytes(pack_files(invalid))
    (args.output/'eud-repulse-read101.scx').write_bytes(pack_files({'staredit\\scenario.chk':make_repulse()}))
    for name in ('patch','brood','star'):
        (args.output/(name+'101.mpq')).write_bytes(pack_files({'eud101\\collision.bin':name.encode(), 'eud101\\only-'+name+'.bin':name.encode()}))
    (args.output/'map101.mpq').write_bytes(pack_files({'eud101\\collision.bin':b'map'}))
    print(json.dumps({'fixture':str(path),'title':'Archive Search Regression','license':'CC0-1.0','triggerCount':len(program())//2400}))
