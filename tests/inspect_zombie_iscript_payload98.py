#!/usr/bin/env python3
"""Extract and verify Zombie's authored iscript replacement from diagnostic data.

Requires original scenario.chk and the first98 map3 live trigger dump. This does
not execute a map, alter any original input, or claim bytecode execution passes.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

BASE, DEATHS = 0x10000000, 0x58A364
FIRST, WRITE_START, LAST = 0x1015D350, 0x10181118, 0x1023B6E0
EXPECTED = '9d136fa9d5d99ed079b9229ad3631e4af5b74bd7ba996438857bb9fb4b88472c'


def need(value, why):
    if not value:
        raise ValueError(why)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def read_trig(data):
    pos, chunks = 0, []
    while pos+8<=len(data):
        tag,size=struct.unpack_from('<4sI',data,pos);pos+=8
        if size>len(data)-pos:
            break
        if tag==b'TRIG':
            need(size%2400==0,'Partial original trigger')
            chunks.append(data[pos:pos+size])
        pos+=size
    need(len(chunks)==2,'Original Zombie TRIG chunk count changed')
    return b''.join(chunks)


def condition(data,at,index):
    c=struct.unpack_from('<3IH4BH',data,at+8+index*20)
    return ((DEATHS+c[1]*4+c[3]*48)&0xffffffff,c[5],c[4],c[2])


def action(data,at,index):
    a=struct.unpack_from('<6IH4BH',data,at+328+index*32)
    return ((DEATHS+a[4]*4+a[6]*48)&0xffffffff,a[7],a[8],a[5],a[4],a[6])


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--chk',type=Path,required=True)
    parser.add_argument('--live-triggers',type=Path,required=True)
    parser.add_argument('--output-bin',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    chk=args.chk.read_bytes();trig=read_trig(chk);live=args.live_triggers.read_bytes()
    first=(FIRST-BASE)//2408;last=(LAST-BASE)//2408
    need(len(live)==(last+1)*2408,'Live trigger allocation extent changed')
    needle=live[first*2408+8:first*2408+2376]
    candidates=[p//2400 for p in range(0,len(trig),2400) if trig[p:p+2368]==needle]
    need(len(candidates)==1,'Pointer initializer source is ambiguous')
    original_start=candidates[0]
    for index in range(first,last+1):
        original=(original_start+index-first)*2400;at=index*2408
        need(trig[original:original+2368]==live[at+8:at+2376],
             f'Original/live condition-action bytes differ at {BASE+at:08X}')
    at=first*2408
    need(condition(live,at,0)==(0x57F23C,15,10,2),'Pointer initializer gate differs')
    need(action(live,at,0)[:4]==(0x6509B0,45,7,0xFFE9D727),'CP initializer differs')
    read_nodes=[];restore_nodes=[]
    for index,bit in enumerate(range(31,1,-1)):
        at=(first+1+index)*2408;mask=1<<bit
        need(condition(live,at,0)==(0x57F23C,15,10,2),'Reader gate differs')
        need(condition(live,at,1)==(0x6D1200,15,0,mask),'Pointer bit predicate differs')
        expected=((0x6D1200,45,9,mask),(0x6509B0,45,8,mask>>2),(0x58CE10,45,8,mask))
        need(tuple(action(live,at,j)[:4] for j in range(3))==expected,'Pointer-to-EPD read actions differ')
        read_nodes.append(f'0x{BASE+at:08X}')
        at=(first+31+index)*2408
        need(condition(live,at,0)==(0x57F23C,15,10,2),'Restore gate differs')
        need(condition(live,at,1)==(0x58CE10,15,0,mask),'Restore bit predicate differs')
        expected=((0x6D1200,45,8,mask),(0x58CE10,45,9,mask))
        need(tuple(action(live,at,j)[:4] for j in range(2))==expected,'Pointer restore differs')
        restore_nodes.append(f'0x{BASE+at:08X}')
    out=bytearray();write_nodes=[]
    for index in range((WRITE_START-BASE)//2408,last+1):
        at=index*2408;address=BASE+at
        if address==0x1021F360:
            need(condition(live,at,0)[1]==22,'Interleaved ordinary trigger changed')
            need([action(live,at,j)[1] for j in range(4)]==[24,26,47,0],
                 'Interleaved ordinary trigger is no longer CP-neutral')
            continue
        need(condition(live,at,0)[1]==0,'Writer unexpectedly conditional')
        count=8 if address==LAST else 32
        for j in range(count):
            write=action(live,at,j*2);increment=action(live,at,j*2+1)
            need(write[1:3]==(45,7) and write[4:]==(13,0),'Expected current-player DWORD writer')
            need(increment[:4]==(0x6509B0,45,8,1),'Writer pointer increment differs')
            out.extend(struct.pack('<I',write[3]))
        write_nodes.append(f'0x{address:08X}')
    need(action(live,LAST-BASE,16)[:4]==(0x6509B0,45,7,7),'Final CP restoration differs')
    need(len(out)==40480 and sha(out)==EXPECTED,'Authored replacement payload differs')
    header=struct.unpack_from('<H',out)[0];pos=header;entries=[]
    while pos+2<=len(out):
        ident=struct.unpack_from('<H',out,pos)[0]
        if ident==0xFFFF:
            break
        need(pos+4<=len(out),'Partial iscript table entry')
        ident,offset=struct.unpack_from('<HH',out,pos)
        need(offset+8<=header and out[offset:offset+4]==b'SCPE','Invalid iscript header witness')
        entries.append(dict(id=ident,offset=offset,type=out[offset+4]));pos+=4
    need(pos+2==len(out) and len(entries)==398,'Unexpected header table or sentinel')
    for path in (args.output,args.output_bin):
        path.parent.mkdir(parents=True,exist_ok=True)
    args.output_bin.write_bytes(out)
    result=dict(analysisVerified=True,bytecodeExecutionVerified=False,
                originalChkSha256=sha(chk),liveTriggerSha256=sha(live),
                originalMatchedRecords=last-first+1,originalFirstRecord=original_start,
                pointerRead=dict(field='0x006D1200',initializeCP='EPD(0)',readNodes=read_nodes,
                                 restoreNodes=restore_nodes,temporaryBits='0x0058CE10',
                                 result='CP = EPD(original aligned pointer); original pointer restored'),
                writer=dict(first=f'0x{WRITE_START:08X}',last=f'0x{LAST:08X}',nodes=write_nodes,
                            byteCount=len(out),payloadSha256=sha(out),finalCP=7,
                            interleavedCPNeutralTrigger='0x1021F360'),
                headerTableOffset=header,headerCount=len(entries),headerEntries=entries,
                conclusion='Original script reads a real pointer then overwrites its asset bytes. No zero/nonzero version or rejection gate appears in this sequence.')
    args.output.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(analysisVerified=True,bytecodeExecutionVerified=False,bytes=len(out),headers=len(entries))))


if __name__=='__main__':
    main()
