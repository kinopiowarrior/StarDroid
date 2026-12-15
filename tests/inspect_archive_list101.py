#!/usr/bin/env python3
"""Static-only primary source and unchanged original trigger witnesses."""
from pathlib import Path
import argparse,datetime,hashlib,json,struct
PINS={
 'TrigEditPlus-scmloader.lua':('277671f09b09be04b3aec8d643c58dc27258edf48e6425d4470687c150b88897','https://github.com/phu54321/TrigEditPlus/blob/f5c342421305f9eae5be7de718a43a317f075fed/Package/lua/scmloader.lua'),
 'MPQDraftDLL.h':('30b2a4c37f11424ef081a77542eede4c2f23c4b2f664d7f4686beefa8179e075','https://github.com/milestone-dev/MPQDraft/blob/30d430753a66ddaccd0dae51d0ca5755147f70cf/MPQDraft/DLL/MPQDraftDLL.h'),
 'MPQDraftDLL.cpp':('241190bdc412b3a8bf0dfa0f907014eab9c50cdc3ce86b39de906b0bc431d5e3','https://github.com/milestone-dev/MPQDraft/blob/30d430753a66ddaccd0dae51d0ca5755147f70cf/MPQDraft/DLL/MPQDraftDLL.cpp'),
 'TSLink.hpp':('9d2b9b8270c1d9ef25e169e2c39bfd410883202ce17bcfa88bdbd2797e7f4ceb','https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/list/TSLink.hpp'),
 'TSList.hpp':('f1dfaf515ad002b28e5832dd8ec4f83b2ff4d7dbc2f181081bc6a5638d5dae2e','https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/list/TSList.hpp'),
}
def sha(data):return hashlib.sha256(data).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--references',type=Path,required=True);p.add_argument('--chk',type=Path,required=True);p.add_argument('--arena',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args()
 checks=[];inputs={};sources={}
 def check(name,value):
  checks.append(dict(name=name,passed=bool(value)))
  if not value:raise ValueError(name)
 passed=False
 try:
  for name,(digest,url)in PINS.items():
   path=a.references/name;data=path.read_bytes();inputs[str(path.resolve())]=sha(data);sources[name]=data.decode();check('Pinned primary source '+name,sha(data)==digest)
  lua=sources['TrigEditPlus-scmloader.lua'];draft=sources['MPQDraftDLL.h'];link=sources['TSLink.hpp'];lst=sources['TSList.hpp']
  check('Original aligned destructive pointer loop',lua.count('for i = 31, 2, -1 do')==2 and 'SetDeaths(iplayer, Subtract, 2^i, 0)'in lua and 'SetDeaths(iplayer, Add, 2^i, 0)'in lua)
  check('Original archive tail/head addresses','_CopyDeaths(mapmpq, EPD(0x1505ADFC))'in lua and '_CopyDeaths(EPD(0x1505AE00), mapmpq)'in lua)
  check('Original complemented terminator', '0xEAFA5203'in lua and (~0x1505adfc&0xffffffff)==0xeafa5203)
  check('Head-first implicit lookup and explicit handles','insert our patch MPQs at the head of the list'in draft and 'NULL for the archive handle'in draft and 'take an archive handle'in draft)
  check('Priority behavior implemented by MPQDraft','SFileOpenArchive(lpszMPQName, 10000 + dwCurMPQ, 2, &hMPQ)'in sources['MPQDraftDLL.cpp'])
  check('Storm link previous/next representation','TSLink<T>* m_prevlink'in link and 'T* m_next'in link and 'this->m_prevlink->m_next = this->m_next'in link)
  check('Storm list controller and complemented terminator','ptrdiff_t m_linkoffset'in lst and 'TSLink<T> m_terminator'in lst and '~reinterpret_cast<uintptr_t>(&this->m_terminator)'in lst)
  chk=a.chk.read_bytes();arena=a.arena.read_bytes();inputs[str(a.chk.resolve())]=sha(chk);inputs[str(a.arena.resolve())]=sha(arena)
  check('Unchanged original decoded CHK',sha(chk)=='be03ac49722f41e23be5e3ab5ed5ae475186ae7223b638440686a28d553dc71f')
  check('Prior captured original arena',sha(arena)=='7c3ff0dc65a552ae3d9fdfe67ac48d71963d8b77648cd3e87764d7c46c5b33d3')
  rows=[];at=0
  while at+8<=len(chk):
   tag=chk[at:at+4];size=struct.unpack_from('<I',chk,at+4)[0];at+=8;check('Bounded original CHK section '+str(at),at+size<=len(chk))
   if tag==b'TRIG':rows.extend(chk[i:i+2368]for i in range(at,at+size-2399,2400))
   at+=size
  for address,index in ((0x10567e50,1),(0x105af9e0,123),(0x105f7570,245),(0x10663830,429),(0x106cfaf0,613)):
   offset=address-0x10000000;check('Original trigger body '+hex(address),rows[index]==arena[offset+8:offset+2376])
  passed=True
 finally:
  a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(dict(build=101,passed=passed,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourceSha256={'tests/inspect_archive_list101.py':sha(Path(__file__).read_bytes())},inputSha256=inputs,primarySources={n:url for n,(_,url)in PINS.items()},checks=checks,limits=['Static source/trigger inspection only; no PE/DLL/Lua execution.','Prior original-map capture validates algorithm provenance, not test101 gameplay completion.']),indent=2)+'\n')
 print('PASS',len(checks),'archive-list static witnesses');return not passed
if __name__=='__main__':raise SystemExit(main())
