#!/usr/bin/env python3
"""Verify pending Die dispatch, cleanup, and secondary-order resets as PE bytes."""
from pathlib import Path
import argparse,hashlib,json,struct
from inspect_eud_data99 import Image,EXE_SHA

WITNESSES=[
 (0x475794,'8b45f8575033ffbae400000032dbe849eeffff','Kill queues order0 via4745F0; cleanup is deferred to the dispatcher'),
 (0x4ec4d4,'0fb6464d','Active dispatcher reads the current primary order BYTE'),
 (0x4ec4e0,'0fb6802ccb4e00ff248518cb4e00','Active order dispatch uses the current byte for both tables'),
 (0x4ec503,'56e877cff8ff','Active Die entry invokes479480'),
 (0x4ebed0,'0fb6484d','Hidden dispatcher also reads the current order BYTE'),
 (0x4ebedc,'0fb691acbf4e00ff249580bf4e00','Hidden order dispatch follows current order tables'),
 (0x4ebeea,'50e890d5f8ff','Hidden Die entry invokes479480'),
 (0x4794e9,'c6434e01','Die handler sets order state1 before death animation/cleanup'),
 (0x4795ab,'6a016a01e84c0702008bc3e885710200','Visible Die runs Death animation then cleanup4A0740'),
 (0x4a08b8,'6aff8bc7e82f83feff','Death cleanup decrements native unit census'),
 (0x4a0914,'8bc7e8d5daffff','Death cleanup calls real list removal49E3F0'),
 (0x49e429,'c7406800000000c7406c00000000','Cleanup clears player-unit link fields'),
 (0x49e49b,'8b0d2c84620085c9','Cleanup accesses the separate dead-list tail'),
 (0x49e4c7,'a398cc5900a32c846200','Empty dead list receives both head and tail'),
 (0x4743d0,'3888a60000007422','Identical secondary order skips reset'),
 (0x4743d8,'8888a600000033c9','Changed secondary order stores new order and zeroes ECX'),
 (0x4743e0,'668988ea000000668988e8000000','Changed secondary order clears both position WORDs'),
 (0x4743ee,'8988ec0000008888e2000000','Secondary-order reset also clears current build pointer and state'),
 (0x4a0872,'8a8fa6000000b0173ac87420','Death cleanup changes secondary order only when needed'),
 (0x4a0884,'66899fea00000066899fe8000000','Death cleanup clears secondary position on order change'),
 (0x4a054d,'388ea6000000','Unit initialization compares the retained secondary order against Nothing'),
 (0x4a0567,'7420888ea600000066899eea00000066899ee8000000899eec000000889ee2000000','Reused Nothing order skips secondary position, build-pointer and state reset; changed order clears all fields'),
]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
 p.add_argument('--references-dir',type=Path);a=p.parse_args()
 assert sha(a.reference)==EXE_SHA
 image=Image(a.reference.read_bytes());rows=[]
 for address,expected,meaning in WITNESSES:
  actual=image.bytes(address,len(bytes.fromhex(expected))).hex();assert actual==expected,(hex(address),actual,expected)
  rows.append(dict(address=hex(address),bytes=actual,meaning=meaning))
 active=image.bytes(0x4ecb2c,1)[0];hidden=image.bytes(0x4ebfac,1)[0]
 assert struct.unpack('<I',image.bytes(0x4ecb18+active*4,4))[0]==0x4ec503
 assert struct.unpack('<I',image.bytes(0x4ebf80+hidden*4,4))[0]==0x4ebeea
 manifest=Path(__file__).with_name('eud_unit101_references.json');references=json.loads(manifest.read_text())['references']
 inputs={str(a.reference.resolve()):EXE_SHA}
 if a.references_dir:
  for row in references:
   path=a.references_dir/row['file'];raw=path.read_bytes();assert sha(path)==row['sha256'],row['file']
   assert hashlib.sha1(('blob '+str(len(raw))+'\0').encode()+raw).hexdigest()==row['gitBlobSha1']
   inputs[str(path.resolve())]=row['sha256']
 result=dict(build=101,passed=True,staticOnly=True,referenceExecutableRun=False,referenceSha256=EXE_SHA,
  witnesses=rows,dieDispatchTargets=dict(active='0x4ec503',hidden='0x4ebeea'),
  sourceSha256={str(Path(__file__).resolve()):sha(__file__),str(Path(__file__).with_name('inspect_eud_data99.py').resolve()):sha(Path(__file__).with_name('inspect_eud_data99.py')),str(manifest.resolve()):sha(manifest)},
  inputSha256=inputs,githubReferences=references,githubReferenceBytesVerified=bool(a.references_dir),
  limits=['These witnesses establish pending-order dispatch and cleanup phases; post-cleanup raw order mutation is not implemented.',
          'No original executable was run. Native regression and saved/replayed continuation remain separate evidence.'])
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(passed=True,witnesses=len(rows),dispatchTargets=2)))
if __name__=='__main__':main()
