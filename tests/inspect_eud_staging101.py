#!/usr/bin/env python3
"""Verify original typed DAT consumption as static bytes, never execute PE."""
from pathlib import Path
import argparse, hashlib, json, struct
from inspect_eud_data99 import Image, EXE_SHA

WITNESSES=[
 (0x43133b,'0fb680b8366600','Ground-weapon table is a raw unsigned byte indexed by unit type'),
 (0x431342,'3d82000000','The ground-weapon consumer recognizes byte130 as the None sentinel'),
 (0x43138b,'0fb680e0166600','Air-weapon table is a raw unsigned byte indexed by unit type'),
 (0x431392,'3d82000000','The air-weapon consumer recognizes byte130 as the None sentinel'),
 (0x48b77e,'0fb681f8666500','Bullet impact loads raw unsigned hit-effect byte'),
 (0x48b785,'83f81856570f8759040000','Values above24 take the diagnostic branch when consumed'),
 (0x48b790,'ff248500bc4800','Valid values dispatch through the native25-entry table'),
 (0x48bbe9,'684c435000e8dd59f9ff','Unsupported impact calls the CBullet Damage diagnostic'),
 (0x4215d0,'558bec8b4d088d450ce962ffffff','Diagnostic forwards to the fatal reporting path'),
 (0x4215bf,'e90cffffff','Fatal reporting exits through4214D0'),
 (0x42e1e7,'0fbf90c8176600','Collision boundary reads signed16 left extent'),
 (0x42e1ee,'8bf12bf20f8810010000','Left extent is subtracted from signed position'),
 (0x42e1f8,'0fbf90cc176600','Collision boundary reads signed16 right extent'),
 (0x42e213,'0fbfb0ca176600','Collision boundary reads signed16 top extent'),
 (0x42e227,'0fbf80ce176600','Collision boundary reads signed16 bottom extent'),
]

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();assert sha(args.reference)==EXE_SHA
    image=Image(args.reference.read_bytes());rows=[]
    for address,expected,meaning in WITNESSES:
        actual=image.bytes(address,len(bytes.fromhex(expected))).hex()
        assert actual==expected,(hex(address),actual)
        rows.append(dict(address=hex(address),bytes=actual,meaning=meaning))
    entries=struct.unpack('<25I',image.bytes(0x48bc00,100))
    assert {i for i,target in enumerate(entries)if target==0x48bbe9}=={19,20,23}
    assert image.bytes(0x50434c,16).split(b'\0')[0]==b'CBullet: Damage'
    sources={str(Path(__file__).resolve()):sha(__file__),
             str(Path(__file__).with_name('inspect_eud_data99.py').resolve()):sha(Path(__file__).with_name('inspect_eud_data99.py'))}
    result=dict(build=101,passed=True,staticOnly=True,referenceExecutableRun=False,
        referenceSha256=EXE_SHA,sourceSha256=sources,inputSha256={str(args.reference.resolve()):EXE_SHA},
        witnesses=rows,dispatchEntries=[dict(index=i,target=hex(v))for i,v in enumerate(entries)],
        limits=['Static byte verification and native regressions are not a completed original-game playthrough.',
                'Unknown consumed weapon effects remain explicit errors; raw storage is not extra effect implementation.',
                'IDs131..255 are exact stored bytes, not new native weapons. Out-of-bounds weapon memory access is not emulated.'])
    args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(passed=True,witnesses=len(rows),dispatchEntries=len(entries))))

if __name__=='__main__':main()
