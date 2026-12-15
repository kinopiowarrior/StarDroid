#!/usr/bin/env python3
"""Static-only retail and pinned Storm source witnesses; never executes a PE."""
from pathlib import Path
import argparse,hashlib,json
def sha(data):return hashlib.sha256(data).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--references',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args()
 raw=a.reference.read_bytes();checks=[];inputs={str(a.reference.resolve()):sha(raw)}
 def check(name,passed):checks.append(dict(name=name,passed=bool(passed)))
 check('Pinned 1.16.1 executable',sha(raw)=='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46')
 for address,hexbytes,meaning in [
  (0x453150,'6a08','Grid allocation requests zero-memory flag8'),
  (0x45315c,'6839720000','Exact allocation size0x7239 equals171 squared'),
  (0x453166,'a3d85c6d00','Allocated grid pointer stored at0x6D5CD8'),
  (0x45336b,'b8abaaaa2af7eac1fa03','Signed x division by48'),
  (0x45337c,'88864e010000','Stored x cell is CUnit+14E'),
  (0x453386,'b8abaaaa2af7e9c1fa03','Signed y division by48'),
  (0x4533a0,'69c9ab000000','Increment indexes fixed171-byte rows'),
  (0x4533a6,'88864f010000','Stored y cell is CUnit+14F'),
  (0x453401,'69c9ab000000','Decrement indexes same171-byte rows'),
  (0x453407,'030dd85c6d00','Decrement resolves actual grid base'),
  (0x4533b9,'80f9ff7304','Native increment saturates at255'),
  (0x4533be,'fec18808','Live cell increment'),
  (0x453411,'84c97604','Native decrement saturates atzero'),
  (0x453415,'fec98808','Live cell decrement'),
  (0x453460,'69c0ab000000','Movement consumer uses171 stride'),
  (0x453466,'0305d85c6d00','Movement consumer loads actual grid pointer'),
  (0x45346c,'8a04013c01','Live cell byte controls pressure threshold'),
  (0x4534d6,'8a45ffc0e802fec0','Stationary pressure strength uses cell/4 plus1')]:
  check(hex(address)+' '+meaning,raw[address-0x400000:address-0x400000+len(hexbytes)//2].hex()==hexbytes)
 sources={}
 for name,digest in [('Squall-Memory.hpp','4ae84fc80c2d43dcce924e924086e68fb0a647cf94e549dd1f02eb7b4235979b'),('Squall-Memory.cpp','2588ba7084e98bca6a8bb9a8a1915fd177a1e89eda1d13792d2e46a2d917ca49')]:
  path=a.references/name;data=path.read_bytes();inputs[str(path.resolve())]=sha(data);check('Pinned '+name,sha(data)==digest);sources[name]=data.decode()
 check('Storm zero-memory flag8','SMEM_FLAG_ZEROMEMORY 0x8'in sources['Squall-Memory.hpp'])
 check('Storm zero-memory allocation implementation','if (flags & SMEM_FLAG_ZEROMEMORY)'in sources['Squall-Memory.cpp'] and 'result = calloc(1, alignedBytes);'in sources['Squall-Memory.cpp'])
 check('Portable Squall allocation rounds to eight bytes','constexpr size_t ALIGNMENT = 8;'in sources['Squall-Memory.cpp'] and 'size_t alignedBytes = (bytes + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1);'in sources['Squall-Memory.cpp'])
 check('Portable grid allocation is exactly0x7240 bytes',((171*171+7)&~7)==0x7240)
 report=dict(build=102,passed=all(c['passed']for c in checks),staticOnly=True,checks=checks,inputSha256=inputs,
  sourceSha256={'tests/inspect_repulse102.py':sha(Path(__file__).read_bytes())},primarySources=['https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/Memory.hpp','https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/Memory.cpp'],
  limits=['Static executable bytes and independently pinned Storm reimplementation; no retail DLL available or executed.','The eight-byte-rounded allocation/padding is an explicit portable Squall model, not proof of retail Storm.dll padding.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print('PASS'if report['passed']else'FAIL',len(checks),'repulsion static witnesses');return not report['passed']
if __name__=='__main__':raise SystemExit(main())
