#!/usr/bin/env python3
"""Verify bounded BWGame storage and image-cache consumers statically.

The supplied PE is parsed/disassembled as data and never executed. This checks
source and instruction witnesses, not complete gameplay or all indirect reads.
"""
from pathlib import Path
import argparse, hashlib, json, re, struct, subprocess

EXE_SHA='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
BWGAME_SHA='2d048c4025f51956373a09ca7fe8a4861c21b531cda9413f29cb2baf23aa8b59'
BWGAME_URL='https://github.com/bwapi/bwapi/blob/d727fed68558c506163048ea889131d8cbb33915/bwapi/BWAPI/Source/BW/BWGame.h'
GAME_BASE=0x57f0f0
TAIL_START,TAIL_END=0x58f44c,0x5967f0

def sha(data):return hashlib.sha256(data).hexdigest()
def need(value,message):
    if not value:raise ValueError(message)

class Image:
    def __init__(self,raw):
        self.raw=raw;pe=struct.unpack_from('<I',raw,0x3c)[0]
        need(raw[pe:pe+4]==b'PE\0\0','Missing PE header')
        need(struct.unpack_from('<H',raw,pe+4)[0]==0x14c,'Reference is not x86')
        count=struct.unpack_from('<H',raw,pe+6)[0]
        optional=struct.unpack_from('<H',raw,pe+20)[0]
        need(struct.unpack_from('<H',raw,pe+24)[0]==0x10b,'Reference is not PE32')
        self.base=struct.unpack_from('<I',raw,pe+52)[0];self.sections=[]
        for index in range(count):
            at=pe+24+optional+40*index
            size,address,raw_size,offset=struct.unpack_from('<IIII',raw,at+8)
            self.sections.append(dict(name=raw[at:at+8].rstrip(b'\0').decode(),
                start=self.base+address,size=size,rawSize=raw_size,rawOffset=offset))
    def section(self,address,size):
        for item in self.sections:
            if item['start']<=address and address+size<=item['start']+item['size']:return item
        raise ValueError('Address outside reference image')
    def bytes(self,address,size):
        item=self.section(address,size);relative=address-item['start']
        backed=max(0,min(size,item['rawSize']-relative))
        return self.raw[item['rawOffset']+relative:item['rawOffset']+relative+backed]+bytes(size-backed)

WITNESSES=[
    (0x4cf678,'33c0b9c05d0000bff0f05700f3ab','Before save-file load: zero96000bytes atBWGame base'),
    (0x4cf6bf,'680077010068f0f05700e8b23bffff','Load reads96000bytes intoBWGame base'),
    (0x4c2b04,'6800770100b8f0f05700e83d090000','Save writes96000bytes fromBWGame base'),
    (0x4d046f,'6800770100b8f0f05700e8d22fffff','Second save route writes the same96000bytes'),
    (0x4ccf02,'891542f45800','Known adjacent player bytes begin58F442'),
    (0x4ccf0e,'891546f45800','Known adjacent player bytes end58F44A'),
    (0x4d725c,'68e7030000','Image asset loader processes999entries'),
    (0x4d7262,'68a08a660068d0ce5100','GRP source column and cached pointer table'),
    (0x4d7271,'e8ba3bfaff','GRP source is consumed by startup loader47AE30'),
    (0x4d728a,'68b0b1660068a8f25100','Attack LO source column and cached pointer table'),
    (0x4d729e,'e88d3cfaff','Attack LO source is consumed by startup loader47AF30'),
    (0x4d72b7,'6810a266006844025200','Damage LO source column and cached pointer table'),
    (0x4d72c1,'e86a3cfaff','Damage LO source is consumed by startup loader47AF30'),
    (0x4d72da,'68007b660068e0115200','Special LO source column and cached pointer table'),
    (0x4d72fd,'6878676600687c215200','Landing dust LO source column and cached pointer table'),
    (0x4d7320,'68c0d866006818315200','Lift-off LO source column and cached pointer table'),
    (0x4d7343,'6838c5660068c8e55200','Shield LO source column and cached pointer table'),
    (0x4993d1,'8b348510a26600','Damage overlay reads the raw filename column'),
    (0x4993db,'3bf70f848b010000','Zero raw damage filename suppresses overlay'),
    (0x49941a,'8b049544025200','Nonzero damage path reads already-loaded LO cache, not filename-index lookup'),
    (0x424c59,'0fb690a5000000','Cargo-handle validation reads CUnit uniqueness byteA5'),
    (0x424c60,'c1f90b3bd1740233c0','Cargo-handle validation compares high five handle bits and returns null on mismatch'),
]

def original_strings(chk):
    result=None;at=0
    while at+8<=len(chk):
        tag,size=struct.unpack_from('<4sI',chk,at);at+=8
        if size>len(chk)-at:break
        if tag in (b'STR ',b'STRx'):result=chk[at:at+size]
        at+=size
    need(result is not None,'Missing complete original strings');return result

def map_witness(chk_path,live_path):
    chk=chk_path.read_bytes()
    need(sha(chk)=='dd68ff22f2bbf3bb287032dc103f91f8b3bc9e719f6f0285f0769cd8d971c945','God5 original CHK changed')
    original=original_strings(chk);live=live_path.read_bytes();base=0x191943c8;node=0x19b56c28
    expected=bytes.fromhex('010000000d00000001000000b401000f00005343')
    offset=node-base+8
    need(original[offset:offset+20]==live[offset:offset+20]==expected,'Original/live God5 condition differs')
    conditions=[];actions=[]
    for marker,back,size in [(b'\xb4\x01\x00\x0f',12,20),(b'\xb4\x01\x2d',24,32)]:
        start=0
        while True:
            found=original.find(marker,start)
            if found<0:break
            start=found+1;at=found-back
            if at<0 or at%4 or at+size>len(original):continue
            if size==20:
                fields=struct.unpack_from('<3IH4BH',original,at)
                if fields[1]==13 and fields[2]==1 and fields[8]==0x4353:
                    conditions.append(dict(address=hex(base+at),mask=fields[0]))
            else:
                fields=struct.unpack_from('<6IH4BH',original,at)
                if fields[4]==0 and fields[8]==8:
                    actions.append(dict(address=hex(base+at),addValue=fields[5]))
    powers={1<<i for i in range(32)}
    need(len(conditions)==len(actions)==32,'Expected complete original32bit DC436 operation groups')
    need({x['mask']for x in conditions}==powers and {x['addValue']for x in actions}==powers,'Original DC436 masks/values differ')
    return dict(originalChkSha256=sha(chk),liveStringsSha256=sha(live),trigger=hex(node),
        originalCondition=expected.hex(),effectiveAddressAtCurrentPlayer0=hex(0x58a364+436*48),
        maskedConditions=conditions,addActions=actions,
        scope='Static original records and unchanged faulting condition; does not prove all32nodes execute in sequence.')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference',type=Path,required=True)
    parser.add_argument('--bwgame-reference',type=Path,required=True)
    parser.add_argument('--god5-chk',type=Path)
    parser.add_argument('--god5-live-strings',type=Path)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();raw=args.reference.read_bytes();need(sha(raw)==EXE_SHA,'Wrong reference executable')
    source_raw=args.bwgame_reference.read_bytes();source=source_raw.replace(b'\r\n',b'\n')
    need(sha(source)==BWGAME_SHA,'Pinned BWGame header changed')
    for token in (b'std::array<u8, 29604> __unk_1035a',b'OFFSET_ASSERT(0x1035a, __unk_1035a)',b'sizeof(BWGame) == 96000'):
        need(token in source,'BWGame size/offset witness missing')
    image=Image(raw);section=image.section(TAIL_START,TAIL_END-TAIL_START)
    need(section['name']=='.data' and TAIL_START>=section['start']+section['rawSize'],'Tail is not initial zero-filled data')
    need(image.bytes(TAIL_START,TAIL_END-TAIL_START)==bytes(TAIL_END-TAIL_START),'Initial mapped tail is not zero')
    need(GAME_BASE+96000==TAIL_END and GAME_BASE+0x1035a==TAIL_START-2,'Declared BWGame layout differs')
    witnesses=[]
    for address,expected,meaning in WITNESSES:
        actual=image.bytes(address,len(bytes.fromhex(expected))).hex()
        need(actual==expected,'Static witness differs at'+hex(address))
        witnesses.append(dict(address=hex(address),bytes=actual,meaning=meaning))
    result=subprocess.run(['objdump','-d','-M','intel',str(args.reference)],check=True,
                          stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
    base_refs=[];tail_refs=[]
    for line in result.stdout.splitlines():
        parts=line.split('\t')
        if len(parts)<3:continue
        operands=' '.join(parts[2:]);values=[int(value,16)for value in re.findall(r'0x([0-9a-f]+)',operands)]
        if GAME_BASE in values:base_refs.append(line.strip())
        if any(TAIL_START<=value<TAIL_END for value in values):tail_refs.append(line.strip())
    need(base_refs and not tail_refs,'Unexpected direct tail-address instruction; review semantics before extending storage')
    inputs={str(args.reference.resolve()):EXE_SHA,str(args.bwgame_reference.resolve()):sha(source_raw)}
    report=dict(build=99,passed=True,staticOnly=True,referenceExecutableRun=False,
        inspectorSha256=sha(Path(__file__).read_bytes()),referenceSha256=EXE_SHA,
        bwgameReference=dict(url=BWGAME_URL,normalizedLfSha256=BWGAME_SHA,gitBlobSha='e43f56d65f2e8135729d8f44e90416be69096dde'),
        storage=dict(base=hex(GAME_BASE),bytes=96000,opaqueDeclaredStart=hex(TAIL_START-2),
            opaqueDeclaredBytes=29604,alignedStart=hex(TAIL_START),alignedEndExclusive=hex(TAIL_END),
            initialZeroFill=True,dataSection=section,baseAddressInstructions=base_refs,directTailAddressInstructions=tail_refs),
        witnesses=witnesses,inputSha256=inputs,
        limitations=['The tail is opaque unknown game storage, not a claim of proven unused memory.',
            'A direct-operand scan is not exhaustive data-flow proof about computed indirect accesses.',
            'The96k zero witness is before saved-game loading, not proof of a new-match reset routine.',
            'No reference executable or complete original-map gameplay is run by this inspector.'])
    need(bool(args.god5_chk)==bool(args.god5_live_strings),'Provide both God5 original and live inputs')
    if args.god5_chk:
        report['originalMapWitness']=map_witness(args.god5_chk,args.god5_live_strings)
        for path in (args.god5_chk,args.god5_live_strings):inputs[str(path.resolve())]=sha(path.read_bytes())
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(dict(passed=True,staticWitnesses=len(witnesses),baseAddressInstructions=len(base_refs),
                         directTailAddressInstructions=len(tail_refs),originalMapWitness='originalMapWitness'in report)))
if __name__=='__main__':main()
