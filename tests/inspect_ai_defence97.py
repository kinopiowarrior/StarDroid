#!/usr/bin/env python3
"""Verify defense dispatch/list consumers in a caller-owned executable, read-only."""
from pathlib import Path
import argparse,hashlib,json,struct
from inspect_retail_probes96 import EXPECTED_SHA256
# Small instruction signatures establish branch/table identities; no executable
# content is distributed and the input is never mapped as executable memory.
SITES={
 0x44893a:('guard manager computer-owner gate','803c8de8ee570001'),
 0x463123:('guard assigned hallucination release','f780dc00000000000040'),
 0x45cb08:('guard_resources opcode63 dispatch','37c24500'),
 0x45b2c4:('guard dedup radius inclusive288','3d200100007616'),
 0x45b2f7:('guard free resource-area flags','f60003'),
 0x4626b3:('guard request type initialization','668b4d0866894810'),
 0x4626c2:('guard request starts unassigned','89580c'),
 0x4626c5:('guard home/current point initialization','66894812668978146689481666897818'),
 0x45cb1c:('panic opcode68 dispatch','82c24500'),
 0x45c295:('panic per-player WORD registration','66898102016900'),
 0x45b59e:('panic deferred callback lookup','0fb78802016900'),
 0x45b5dc:('panic enters real expansion selector','e84fffffff'),
 0x435d59:('panic low mineral capacity threshold','83f810'),
 0x45b536:('panic high mineral stock suppression','813c85f0f0570088130000'),
 0x45caf0:('race_jump opcode57 dispatch','a1bb4500'),
 0x45cb5c:('resources_jump opcode84 dispatch','e1c34500'),
 0x45bbc1:('race_jump nearest enemy race query','e8da6efdff'),
 0x432aa0:('race_jump uses town coordinates and owner','0fbf4a220fbf42200fb65218'),
 0x432ab6:('race_jump actual owner player race','0fb6404c8d04c00fb60485e9ee5700'),
 0x432ac6:('race_jump no enemy defaults Terran','b801000000'),
 0x4a101c:('nearest race distance uses sprite position','8b460c668b4816668b4014'),
 0x4a1031:('nearest race retail distance helper','e82ab3f6ff'),
 0x45c405:('resources_jump signed mineral lower bound','0f8c55f4ffff'),
 0x45c416:('resources_jump signed gas lower bound','0f8c44f4ffff'),
 0x45cafc:('groundmap_jump opcode60 dispatch','acba4500'),
 0x45baae:('groundmap WORD operand reader','e85df5ffff'),
 0x45bab3:('groundmap thread owner/position','8b56108b7e288b5e24'),
 0x45bac0:('groundmap native predicate','e84b76fdff'),
 0x433114:('groundmap active-unit list','8b3530846200'),
 0x433135:('groundmap neutral sprite owner','8a464c3c0b75038a410a'),
 0x433153:('groundmap grounded status bit','f686dc00000002'),
 0x43315c:('groundmap pathing flag bypass','f6860501000001'),
 0x49cb90:('groundmap native region group','668b8433fe490400'),
 0x43f150:('unwalkable region sentinel','b9fd1f0000'),
 0x43f18d:('use AA list','05b0026900'),0x43f19a:('use AG list','0560026900'),
 0x43f1af:('use GA list','0588026900'),0x43f1bc:('use GG list','0538026900'),
 0x43f1c4:('recruit from use before build','e897f5ffff'),
 0x43f217:('build AG list','8d81c0016900'),0x43f222:('build GG list','8d9198016900'),
 0x43f23a:('build AA list','8d8110026900'),0x43f245:('build GA list','8d91e8016900'),
 0x43e7a4:('iterate authored use order','668b470283c702'),
 0x43f2f9:('iterate authored build order','8b4d08668b510283c102'),
 0x43fa28:('air-strength deficit request','e8d3f6ffff'),0x43fa60:('ground-strength deficit request','e89bf6ffff'),
}
def inspect(path):
 data=path.read_bytes();digest=hashlib.sha256(data).hexdigest()
 if digest!=EXPECTED_SHA256:raise ValueError('Not the independently documented1.16.1.1 reference')
 u16=lambda p:struct.unpack_from('<H',data,p)[0]
 u32=lambda p:struct.unpack_from('<I',data,p)[0]
 pe=u32(0x3c);opt=pe+24;base=u32(opt+28);sections=[]
 if data[:2]!=b'MZ' or data[pe:pe+4]!=b'PE\0\0' or u16(pe+4)!=0x14c:raise ValueError('Expected PE32x86')
 for i in range(u16(pe+6)):
  at=opt+u16(pe+20)+i*40;vs,rva,rs,ro=struct.unpack_from('<4I',data,at+8);sections.append((rva,rs,ro))
 rows=[]
 for address,(meaning,expected_hex) in SITES.items():
  expected=bytes.fromhex(expected_hex);rva=address-base;offsets=[ro+rva-start for start,size,ro in sections if start<=rva and rva+len(expected)<=start+size]
  if len(offsets)!=1 or data[offsets[0]:offsets[0]+len(expected)]!=expected:raise ValueError(f'Instruction mismatch at {address:08X}')
  rows.append(dict(address=f'0x{address:08X}',meaning=meaning,verified=True))
 return dict(build=97,passed=True,executableSha256=digest,executableExecuted=False,sites=rows,
  primaryReference='https://fraudsclub.com/starcraft/scai/',provenance='https://github.com/NiteKat/bw116inputfix/blob/6044b5e605026459ba28b4323cf95a8f4c166f52/README.md')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('executable',type=Path);p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(inspect(a.executable),indent=2)+'\n');print('PASS read-only defense instruction evidence')
