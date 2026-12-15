#!/usr/bin/env python3
"""Check retail direct-player/group dispatch as static bytes; never execute PE."""
from pathlib import Path
import argparse, hashlib, json, struct
from inspect_eud_data99 import Image, EXE_SHA

WITNESSES=[
 (0x4c8de0,'668b56188b4e108d45f850e830feffff','Create action forwards raw unit and owner selector to4C8C20'),
 (0x4c8c20,'558bec8bc1538d48f383f90d578bfa0f878a000000ff248d548d4c00','Selectors outside13..26 take the direct-player path'),
 (0x4c8cba,'a1b009650083f8080f8382000000','CurrentPlayer resolves6509B0, then Create rejects requested players>=8'),
 (0x4c8cc8,'6681ffb00074156681ffb100740e6681ffb20074076681ffbc007505b80b000000','Resources become neutral only after the requested-player bound'),
 (0x4c8d25,'57e8a57dfdff','Direct creation calls4A0AD0 without active-player enumeration'),
 (0x4a0c90,'8b450c500fb7cb568bc7e831fdffff','Placement forwards the requested owner to4A09D0'),
 (0x4a0a23,'8b4dfc8b550c51528b5508e88dfcffff','Allocation forwards the requested owner to4A06C0'),
 (0x4a0702,'8b45085052568bc7e811fcffff','Free CUnit initialization forwards owner to4A0320'),
 (0x49ed2a,'8a5510668b450888574c','CUnit initialization stores requested owner byte at+4C'),
 (0x4a05c6,'89348df8836200','New CUnit is linked into the requested owner player-unit list'),
 (0x4c8259,'8b4710668b8e72dc5800668b57188945e48a471b','Give constructs its unit-selection query with the authored source selector'),
 (0x4c828a,'8b4f14538d5de4bfc0694c008d45f8c745f040804c00894df4e888050200','Give enumerates units through4C69C0 and destination callback4C8040'),
 (0x4c6a06,'8b0f5333d2e8e094f9ff85c07468','Give unit query calls common owner predicate45FEF0'),
 (0x45fef0,'558bec8d41f383f80d770dff24859cff45008b0db00965008b45080fb6404c2bc1f7d81bc0405dc20400','Direct and CurrentPlayer unit queries compare CUnit+4C directly; no active-slot filter'),
 (0x4c8044,'8b750c83fe0d5775068b35b00965008b7d0883fe0c1bc08bcff7d91bc9','Give destination resolves CurrentPlayer and admits concrete owners0..11'),
 (0x45fc47,'8d7dfc33dbc745fcffffffffe89853020083f808','AllPlayers enumerates playable slots through484FF0'),
 (0x45fc7b,'be080000008b550c528b55088bceff551003d84683fe0c72ec','AllPlayers additionally visits neutral slots8..11'),
 (0x485080,'8d0cc08a0c8de8ee570080f901741480f903740f80f904740a80f907740580f9027538','Group iteration filters native controller bytes'),
 (0x4850cb,'8a9200d7580080fa02740580fa01750f','Playable occupied/computer group slots are additionally filtered by victory status'),
]

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--reference',type=Path,required=True);parser.add_argument('--output',type=Path,required=True);args=parser.parse_args()
    assert sha(args.reference)==EXE_SHA,'Wrong pinned1.16.1 reference'
    image=Image(args.reference.read_bytes());witnesses=[]
    for address,expected,meaning in WITNESSES:
        actual=image.bytes(address,len(bytes.fromhex(expected))).hex()
        assert actual==expected,('Static byte witness differs',hex(address),actual)
        witnesses.append(dict(address=hex(address),bytes=actual,meaning=meaning))
    tables=[]
    for address,entries,label in [
      (0x512800,{11:0x4c8d90,44:0x4c8d90,48:0x4c8200},'Trigger action dispatch'),
      (0x4c8d54,{0:0x4c8cba,4:0x4c8c90},'Create selector13 and17 dispatch'),
      (0x45ff9c,{0:0x45ff02,4:0x45ff6a},'Unit-query selector13 and17 dispatch')]:
        for index,expected in entries.items():
            actual=struct.unpack('<I',image.bytes(address+4*index,4))[0];assert actual==expected,(label,index)
            tables.append(dict(table=hex(address),index=index,target=hex(actual),meaning=label))
    sources={str(Path(__file__).resolve()):sha(__file__),str(Path(__file__).with_name('inspect_eud_data99.py').resolve()):sha(Path(__file__).with_name('inspect_eud_data99.py'))}
    report=dict(build=99,passed=True,staticOnly=True,referenceExecutableRun=False,referenceSha256=EXE_SHA,sourceSha256=sources,inputSha256={str(args.reference.resolve()):EXE_SHA},witnesses=witnesses,dispatchEntries=tables,
        conclusion='Concrete and CurrentPlayer selectors bypass active-group enumeration. Create admits requested owners0..7 before neutral resource remapping; Give and unit matching admit owners0..11.',
        limits=['Static reference inspection, not execution of the original game or a complete map playthrough.','Native nonstandard map-owner storage beyond0..11 is unchanged; arbitrary free CUnit writes remain unsupported.'])
    args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=True,byteWitnesses=len(witnesses),dispatchEntries=len(tables))))
if __name__=='__main__':main()
