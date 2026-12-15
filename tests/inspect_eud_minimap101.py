#!/usr/bin/env python3
"""Static inspection of caller-owned classic1.16.1 palette bounds; never executes it."""
from pathlib import Path
import argparse,datetime,hashlib,json,struct
ROOT=Path(__file__).resolve().parents[1]
EXPECTED='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True)
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-minimap-reference101.json');a=p.parse_args()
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
    code(0x49b506,bytes.fromhex('6a6068761d5800'),'Load96 bytes into0x581D76 unit-palette table')
    code(0x49b534,bytes.fromhex('6a0c68d61d5800'),'Load12 bytes into0x581DD6 minimap table, excluding DE2/3')
    code(0x4a4682,bytes.fromhex('8a91d61d5800'),'Minimap consumer reads byte indexed from0x581DD6')
    code(0x4984ad,bytes.fromhex('8d04c5761d5800'),'Sprite renderer selects owner ramp at0x581D76 plus8 times owner')
    code(0x49b872,bytes.fromhex('8b3584265100'),'Selection-circle table uses local viewer0x512684')
    code(0x49b884,bytes.fromhex('8d0c8d34d65800'),'Viewer alliance row comes from0x58D634 with12 bytes per player')
    code(0x49b8ae,bytes.fromhex('38110f94c3fec388986a1d5800'),'Selection-circle entry is1 for allied and2 for enemy')
    code(0x504134,b'game\\tminimap.pcx\0','Imported minimap palette asset name')
    code(0x504148,b'game\\tunit.pcx\0','Imported unit palette asset name')
    section,offset=locate(0x581de2,2)
    assert section['name']=='.data' and offset>=section['rawSize'] and offset+2<=section['virtualSize']
    checks.append(dict(address='0x581de2',bytes=2,passed=True,meaning='Two bytes lie in PE loader zero-fill, outside raw data',section=section,offset=offset))
    sources=[dict(repository='neivv/teippi',commit='05c006c2f74ad11285c39d37135aed03d1fb8806',path='src/offsets.h',gitBlob='b2e03638be3fdb11fa40043370e8f5c2fddf7d6b',role='12-byte self/alliance and minimap table declarations'),
        dict(repository='neivv/teippi',commit='05c006c2f74ad11285c39d37135aed03d1fb8806',path='src/sprite.cpp',gitBlob='4e922371e00fa8b43f85e5a36e63a8d023f7bc66',role='Palette consumer plus separate own/resource rules'),
        dict(repository='armoha/eud-book',commit='fb21c468f412ec41a61ec0b5b920516efae7eaaa',path='src/offsets/MinimapColorTable.md',gitBlob='eb416077da07fff92ee6261da12ede88b98e9e29',role='Independent address/count and palette-index description')]
    for s in sources:s['url']='https://github.com/'+s['repository']+'/blob/'+s['commit']+'/'+s['path']
    report=dict(build=101,passed=True,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),reviewDateTokyo='2026-10-31',
        sourceSha256={str(Path(__file__).relative_to(ROOT)):sha(__file__)},inputSha256={str(binary):digest},
        originalInputsUnchangedDuringRun=sha(binary)==digest,checks=checks,primarySources=sources,
        executableExecuted=False,executableRedistributed=False,limits=['Static instruction/section evidence supports bounded classic palette geometry; it is not a live retail execution comparison.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=report['passed'],checks=len(checks),originalInputUnchanged=report['originalInputsUnchangedDuringRun'])))
if __name__=='__main__':main()
