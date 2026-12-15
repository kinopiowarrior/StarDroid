#!/usr/bin/env python3
"""Original CC0-1.0 scroll-table and resource-HUD regression scenes."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition,DEATH
from create_ums_fixtures89 import chunk,strings,condition,action,trigger,mpq
ROOT=Path(__file__).resolve().parents[1]
SCROLL=0x513b68;ROOT_PTR=0x68c234;ROOT_POS=0x77000004

def scene(kind):
    sec=base('EUD presentation '+kind+'102')
    descriptions={
        'inert':'Harness-only baseline; no authored presentation edits.',
        'scroll':'Original CC0 regression. Keyboard, mouse-edge, touch-edge and controller camera scrolling is locked by zeroing all49 scroll-table bytes. Direct drag, minimap clicks and CenterView are separate controls.',
        'hud':'Original CC0 regression. The resource HUD moves 220 classic pixels left and64 pixels down. A restoring reader verifies the live resource-dialog pointer. Resource totals continue updating.',
        'bad-padding':'Negative harness-only test: unsupported adjacent scroll-table byte.',
        'bad-dialog':'Negative harness-only test: unsupported resource-dialog field.'}
    sec['STR ']=strings(['EUD presentation '+kind+'102',descriptions[kind]])
    always=[condition(22)]
    if kind=='inert':records=[trigger([memory_condition(DEATH,0,mask=0)],[action(3)])]
    elif kind=='scroll':records=[trigger(always,[memory(SCROLL+4*i,0)for i in range(13)])]
    elif kind=='hud':
        # Use an actual descending-bit reader, then restore the immutable pointer.
        dst=DEATH+48*105;records=[trigger(always,[memory(dst,0)])]
        for bit in reversed(range(32)):
            records.append(trigger([memory_condition(ROOT_PTR,1<<bit,comparison=0)],
                [memory(ROOT_PTR,1<<bit,9),memory(dst,1<<bit,8),action(3)]))
        for bit in reversed(range(32)):
            records.append(trigger([memory_condition(dst,1<<bit,comparison=0)],
                [memory(dst,1<<bit,9),memory(ROOT_PTR,1<<bit,8),action(3)]))
        records.append(trigger(always,[memory(ROOT_POS,64<<16)]))
    elif kind=='bad-padding':records=[trigger(always,[memory(SCROLL+48,0x100,mask=0x100),action(4,time=1000)])]
    elif kind=='bad-dialog':records=[trigger(always,[memory(ROOT_POS+4,0),action(3)])]
    else:raise ValueError(kind)
    if kind in ('scroll','hud'):
        records.append(trigger(always,[memory(DEATH+48*100,1,8),action(26,value=1,modifier=8),action(3)]))
    sec['TRIG']=b''.join(records);return b''.join(chunk(k,v)for k,v in sec.items())

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for kind in ('inert','scroll','hud','bad-padding','bad-dialog'):
        chk=scene(kind);data=mpq(chk);name='eud102-presentation-'+kind
        (a.output_dir/(name+'.chk')).write_bytes(chk);(a.output_dir/(name+'.scx')).write_bytes(data)
        rows.append(dict(kind=kind,file=name+'.scx',sha256=hashlib.sha256(data).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True,positive=kind in ('scroll','hud')))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n');print(json.dumps(rows))
if __name__=='__main__':main()
