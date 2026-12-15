#!/usr/bin/env python3
"""Static inspection of caller-owned classic1.16.1 presentation bounds; never executes it."""
from pathlib import Path
import argparse,datetime,hashlib,json,struct
ROOT=Path(__file__).resolve().parents[1]
EXPECTED='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True)
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-presentation-reference102.json');a=p.parse_args()
    binary=a.exe.resolve();data=binary.read_bytes();digest=hashlib.sha256(data).hexdigest()
    if digest!=EXPECTED:raise ValueError('Reference executable differs from the inspected1.16.1 input')
    pe=struct.unpack_from('<I',data,0x3c)[0];count=struct.unpack_from('<H',data,pe+6)[0];optional=struct.unpack_from('<H',data,pe+20)[0]
    base=struct.unpack_from('<I',data,pe+24+28)[0];sections=[]
    for i in range(count):
        at=pe+24+optional+40*i;virtual,rva,raw_size,raw_at=struct.unpack_from('<4I',data,at+8)
        sections.append(dict(name=data[at:at+8].split(b'\0')[0].decode(),rva=rva,virtualSize=virtual,rawSize=raw_size,rawOffset=raw_at))
    def locate(va,size):
        for s in sections:
            offset=va-base-s['rva']
            if offset>=0 and offset+size<=max(s['virtualSize'],s['rawSize']):return s,offset
        raise ValueError('Address outside image')
    def read(va,size):
        s,offset=locate(va,size)
        if offset+size>s['rawSize']:raise ValueError('Instruction is not in file-backed data')
        return data[s['rawOffset']+offset:s['rawOffset']+offset+size]
    checks=[]
    def code(va,expected,meaning):
        actual=read(va,len(expected));okay=actual==expected;checks.append(dict(address=hex(va),bytes=actual.hex(),passed=okay,meaning=meaning))
        if not okay:raise ValueError('Reference instruction mismatch at'+hex(va))
    table=bytes([0,0,8,8,16,16,16,0,0,8,8,16,16,24,0,8,8,16,16,24,24,0,8,8,16,24,24,32,0,8,16,16,24,32,40,0,8,16,24,32,40,48,0,8,24,32,40,56,64,0,0,0])
    code(0x513b68,table,'49 mutable scroll bytes followed by three original file-backed zero bytes')
    for va,hexbytes,meaning in [
        (0x47f1e8,'a1dc636d00','Read local acceleration counter'),
        (0x47f1ed,'83f806','Clamp acceleration counter to6'),
        (0x47f205,'6bd207','Multiply scroll level by seven'),
        (0x47f208,'0fb68402683b5100','Left scroll selects one raw byte from49-byte table'),
        (0x47f210,'e84bd10100','Apply selected step to actual left camera scroll'),
        (0x47f21e,'0fb69401683b5100','Right scroll selects table byte'),
        (0x47f23f,'0fb68406683b5100','Up scroll selects table byte'),
        (0x47f253,'0fb69406683b5100','Down scroll selects table byte'),
        (0x4e59ba,'68b84c5000','Resource dialog initialization loads statres filename'),
        (0x4e5aa6,'893534c26800','Store initialized resource dialog pointer'),
        (0x4e5291,'8b3534c26800','Read resource dialog pointer during destruction'),
        (0x4e52a7,'c70534c2680000000000','Clear destroyed resource dialog pointer'),
        (0x41bda8,'0fbf7104','Dialog drawing uses signed16-bit left at root+4'),
        (0x41bdac,'0fbf4906','Dialog drawing uses signed16-bit top at root+6')]:
        code(va,bytes.fromhex(hexbytes),meaning)
    code(0x504cb8,b'rez\\statres.bin\0','Imported resource dialog asset name')
    sources=[dict(repository='armoha/eud-book',commit='fb21c468f412ec41a61ec0b5b920516efae7eaaa',path='src/offsets/MouseandKeyboardScrollSpeed.md',role='Seven levels with seven raw byte values; zero table disables continuous scrolling'),
        dict(repository='bwapi/bwapi',commit='d727fed68558c506163048ea889131d8cbb33915',path='bwapi/BWAPI/Source/BW/Dialog.h',role='BIN dialog root layout and packed16-bit coordinates'),
        dict(repository='Buizz/EUDEditor',commit='8582ec5f240d1482f69ef3f8fadd400e6fe2de86',path='EUD Editor/Module/BinEditModule.vb',role='Resource dialog pointer address0x68C234 and BIN editing')]
    for s in sources:s['url']='https://github.com/'+s['repository']+'/blob/'+s['commit']+'/'+s['path']
    report=dict(build=102,passed=True,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),reviewDateTokyo='2026-10-31',
        sourceSha256={str(Path(__file__).relative_to(ROOT)):sha(__file__)},inputSha256={str(binary):digest},
        originalInputsUnchangedDuringRun=sha(binary)==digest,checks=checks,primarySources=sources,
        executableExecuted=False,executableRedistributed=False,limits=['Static instructions support bounded scroll byte selection and resource dialog origin; portable42ms Android input timing is an adaptation, not a live retail timing comparison.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=report['passed'],checks=len(checks),originalInputUnchanged=report['originalInputsUnchangedDuringRun'])))
if __name__=='__main__':main()
