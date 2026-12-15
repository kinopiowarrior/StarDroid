#!/usr/bin/env python3
"""Inspect pinned 1.16.1 packed-session evidence without executing the PE."""
from pathlib import Path
import argparse,hashlib,json,re,struct,subprocess
from inspect_eud_data99 import Image,EXE_SHA,BWGAME_SHA,BWGAME_URL

STORM_COMMIT='d727fed68558c506163048ea889131d8cbb33915'
STORM_H_SHA='7e8283909da0b66b00d7887182fe0d8ef522b5844473e07389b7b509c8e7de3a'
STORM_DEF_SHA='fb5c784f7410b062aa1fadd3500f11c72d79d317a60df0a2b57a1a55360d8b15'
BOUNCE_CHK_SHA='be03ac49722f41e23be5e3ab5ed5ae475186ae7223b638440686a28d553dc71f'
WITNESSES=[
    (0x4c40f6,'8d45fc508d4df8518d55f452c745fc00000000e870c0f4ff','Pass three output pointers to Storm and initialize third output tozero.'),
    (0x4c4133,'8a45fca2e1f157008be55d','Store the third output byte as BWGame activePlayerCount.'),
    (0x41017e,'ff2520e44f00','Storm call thunk resolves through IAT0x4FE420.'),
    (0x4ee180,'e86b5ffdff','Match initialization calls the player-count wrapper.'),
    (0x4ee1c4,'568b35140f6d0085f67409c605e2f1570001eb11a1b0f157008a88c0f15700880de2f15700','Console initialization uses Terran for retail replay, otherwise starting local player race.'),
    (0x4dbea0,'b801000000a31cca5100a2e3f15700','Custom-game setup sets customSinglePlayer byte.'),
    (0x4dc0b8,'33c0689cee57008d5d90a2e3f15700','Other game setup clears customSinglePlayer byte.'),
    (0x4cf678,'33c0b9c05d0000bff0f05700f3ab','BWGame save-load initialization clears the whole96000-byte structure.'),
]
def sha(raw):return hashlib.sha256(raw).hexdigest()
def need(test,message):
    if not test:raise ValueError(message)
def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('reference','bwgame-reference','storm-header','storm-definition','output'):p.add_argument('--'+name,type=Path,required=True)
    p.add_argument('--bounce-chk',type=Path);a=p.parse_args();raw=a.reference.read_bytes();need(sha(raw)==EXE_SHA,'Wrong executable')
    image=Image(raw);witnesses=[]
    for address,expected,meaning in WITNESSES:
        actual=image.bytes(address,len(bytes.fromhex(expected))).hex();need(actual==expected,'Instruction differs at'+hex(address))
        witnesses.append(dict(address=hex(address),bytes=actual,meaning=meaning))
    need(image.bytes(0x57f1e0,4)==bytes(4),'Initial packed word is not zero')
    disassembly=subprocess.run(['objdump','-d','-M','intel',str(a.reference)],check=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True).stdout
    direct_unknown_refs=[line.strip()for line in disassembly.splitlines()if re.search(r'0x57f1e0\b',line)]
    need(not direct_unknown_refs,'Unknown byte acquired a direct instruction reference')
    header=a.bwgame_reference.read_bytes().replace(b'\r\n',b'\n');need(sha(header)==BWGAME_SHA,'BWGame header differs')
    for offset,name in [('f0','__unk_f0'),('f1','activePlayerCount'),('f2','consoleIndex'),('f3','isCustomSinglePlayer')]:
        need(('OFFSET_ASSERT(0x'+offset+', '+name+')').encode()in header,'Packed layout declaration differs')
    storm=a.storm_header.read_bytes().replace(b'\r\n',b'\n');definition=a.storm_definition.read_bytes().replace(b'\r\n',b'\n')
    need(sha(storm)==STORM_H_SHA and sha(definition)==STORM_DEF_SHA,'Storm source differs')
    need(b'SNetGetNumPlayers(int *firstplayerid, int *lastplayerid, int *activeplayers)'in storm,'Storm parameter contract differs')
    need(re.search(rb'SNetGetNumPlayers\s+@109\s+NONAME',definition),'Storm ordinal differs')
    pe=struct.unpack_from('<I',raw,0x3c)[0];imports=struct.unpack_from('<I',raw,pe+24+104)[0];found=None
    def cstring(address):
        value=bytearray()
        for i in range(256):
            char=image.bytes(address+i,1)[0]
            if not char:return value.decode('ascii')
            value.append(char)
        raise ValueError('Import name too long')
    for i in range(256):
        original,stamp,chain,name,first=struct.unpack('<5I',image.bytes(image.base+imports+i*20,20))
        if not any((original,stamp,chain,name,first)):break
        for j in range(4096):
            thunk=struct.unpack('<I',image.bytes(image.base+(original or first)+j*4,4))[0]
            if not thunk:break
            if image.base+first+j*4==0x4fe420:found=dict(dll=cstring(image.base+name),ordinal=thunk&0xffff,ordinalImport=bool(thunk&0x80000000))
    need(found and found['dll'].lower()=='storm.dll'and found['ordinal']==109 and found['ordinalImport'],'Wrong count import')
    report=dict(build=100,passed=True,staticOnly=True,referenceSha256=EXE_SHA,
        inspectorSha256=sha(Path(__file__).read_bytes()),instructionWitnesses=witnesses,countImport=found,
        unknownByte0=dict(initialValue=0,directInstructionReferences=direct_unknown_refs,limitation='No direct references is not proof about all indirect data flow; only initial readonly state is projected.'),
        bwgameReference=dict(url=BWGAME_URL,sha256=BWGAME_SHA),
        stormReferences=[dict(url=f'https://github.com/bwapi/bwapi/blob/{STORM_COMMIT}/bwapi/Storm/{name}',sha256=digest)
                         for name,digest in [('storm.h',STORM_H_SHA),('storm.def',STORM_DEF_SHA)]],
        limitation='Pins field identities and producers. Native participant count and trigger-owner console are a deterministic port projection, not full Storm/spectator or viewer-local retail replay emulation.')
    if a.bounce_chk:
        chk=a.bounce_chk.read_bytes();need(sha(chk)==BOUNCE_CHK_SHA,'Original Bounce CHK changed');at=0;matches=[]
        expected=bytes.fromhex('00ffffff9fd3ffff010101000000000f00000000')
        while at+8<=len(chk):
            tag,n=struct.unpack_from('<4sI',chk,at);at+=8;body=chk[at:at+n];at+=n
            need(len(body)==n,'Truncated CHK')
            if tag==b'TRIG':
                for start in range(0,len(body),2400):
                    if body[start:start+20]==expected:matches.append(start//2400)
        need(matches==[1391,1392,1393,1394,1395,1396],'Original session guard differs')
        report['bounce']=dict(chkSha256=BOUNCE_CHK_SHA,condition=expected.hex(),triggerIndices=matches,
            effectiveAddress='0x57F1E0',comparison='AtLeast',value=0x10101,maskEnabled=False,
            limitation='This identifies original condition bytes, not a completed map playthrough.')
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(dict(passed=True,instructionWitnesses=len(witnesses),countImport=found)))
if __name__=='__main__':main()
