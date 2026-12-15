#!/usr/bin/env python3
"""Original CC0 stock-terrain maps for long native team skirmishes."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_ums_fixtures89 import chunk,strings,unit,mpq

def scenario(players, start_owners=None):
    # Wide, connected terrain separates ordinary economies long enough to
    # exercise late-wave ownership. No triggers or nonstandard unit statistics.
    size=128
    positions=[(512,512),(512,2048),(512,3584),(3584,512),(3584,2048),(3584,3584)]
    if players==4:positions=[positions[i]for i in (0,2,3,5)]
    sections={'VER ':struct.pack('<H',205),'TYPE':b'RAWB','DIM ':struct.pack('<HH',size,size),
      'ERA ':struct.pack('<H',5),'OWNR':bytes([6]*players+[0]*(11-players)+[7]),
      'SIDE':bytes([1]*11+[7]),'STR ':strings(['Team endurance115','Original regression map. CC0-1.0.']),
      'SPRP':struct.pack('<HH',1,2),'FORC':bytes(20),'VCOD':bytes(1040),
      'MTXM':struct.pack('<H',58)*(size*size),'THG2':b'','MASK':bytes([255])*(size*size),
      'COLR':bytes(range(8)),'UPRP':bytes(1280),'TRIG':b''}
    records=[]
    def add(kind,owner,x,y,resources=0):
        b=bytearray(unit(kind,owner,x,y,len(records)+1))
        if resources:struct.pack_into('<H',b,14,30);struct.pack_into('<I',b,20,resources)
        records.append(bytes(b))
    for owner,(x,y) in enumerate(positions):
        add(214,owner if start_owners is None else start_owners[owner],x,y)
        side=-1 if x<2048 else 1
        for row in range(8):add(176,11,x+side*224,y-196+row*56,20000)
        add(188,11,x+side*96,y+288,20000)
    # Two natural expansions per side, reachable and with ordinary resources.
    for x,y in ((1088,1280),(1088,2816),(3008,1280),(3008,2816)):
        for row in range(6):add(176,11,x-192,y-140+row*56,20000)
        add(188,11,x,y+256,20000)
    sections['UNIT']=b''.join(records)
    return b''.join(chunk(k,v)for k,v in sections.items())

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    rows=[]
    for n in (4,6):
        name=f'ai-teams115-{n}.scx';data=mpq(scenario(n));(a.output_dir/name).write_bytes(data)
        rows.append(dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',regressionOnly=True))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
