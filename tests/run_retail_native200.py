#!/usr/bin/env python3
"""Compare the native PC LAN entry with both sides of a genuine 13515 UDP capture and two retail replays."""
from pathlib import Path
from collections import Counter
import argparse, hashlib, json, os, shlex, shutil, struct, subprocess, zlib

ROOT=Path(__file__).resolve().parents[1]
def dec(file):
 b=file.read_bytes();at=20; chunks=[]
 for i in range(5):
  crc,k=struct.unpack_from('<II',b,at);at+=8;s=b''
  for j in range(k):
   n,=struct.unpack_from('<I',b,at);at+=4;d=b[at:at+n];at+=n
   if len(d)>1 and d[:1]==b'x':
    try:d=zlib.decompress(d)
    except zlib.error:pass
   s+=d
  assert (zlib.crc32(s)^0xffffffff)==crc
  chunks.append(s)
 h,_,actions,_,chk=chunks;frames=int.from_bytes(h[1:5],'little');seed=int.from_bytes(h[8:12],'little')
 blocks={};at=0;counts=Counter()
 while at<len(actions):
  frame,n=struct.unpack_from('<IB',actions,at);at+=5;end=at+n
  while at<end:
   owner=actions[at];op=actions[at+1];at+=1
   if op in [99,100,101]:n=2+4*actions[at+1]
   elif op in [9,10,11]:n=2+2*actions[at+1]
   elif op in [16,17,24,25,27,28,39,42,46,49,51,52,54,90]:n=1
   elif op in [26,30,33,34,37,38,40,43,44,45,48,50,87]:n=2
   elif op in [13,19,31,32,35,41,53]:n=3
   elif op in [14,47,98]:n=5
   elif op in [12]:n=8
   elif op in [20]:n=10
   elif op in [21]:n=11
   elif op in [96]:n=12
   elif op in [97]:n=13
   elif op==92:n=82
   else:raise ValueError((file,frame,owner,hex(op),actions[at:end].hex()))
   counts[(owner,op)]+=1
   if op!=92:blocks.setdefault((frame,owner),bytearray()).extend(actions[at:at+n])
   at+=n
  assert at==end
 if hashlib.sha256(chk).hexdigest()!='65833b8611ea0b1c24d7eef52d3d762449540f88af08292a704feea16e7e491f':
  raise ValueError('This fixture is not the captured Bottleneck scenario.')
 return frames,seed,blocks,h[170],sum(n for (_,op),n in counts.items() if op!=92),sum(n for (_,op),n in counts.items() if op==92)

def run(cmd):
 result=subprocess.run([str(c) for c in cmd],cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
 if result.returncode:raise RuntimeError(result.stdout)
 return result.stdout
def sha(path):
 return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['core','map','scr-source','work']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--driver',type=Path);args=p.parse_args()
 root=args.scr_source.resolve()/'scr-net/src/test/resources';work=args.work.resolve();work.mkdir(parents=True,exist_ok=True)
 cores=args.core.resolve();scenario=args.map.resolve();driver=args.driver.resolve() if args.driver else work/'native-retail-lan200'
 if not args.driver:
  flags=['-std=c++17','-O1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
  cxx=shlex.split(os.environ.get('CXX','c++'))
  run([*shlex.split(os.environ.get('CC','cc')),'-O1','-c','vendor/libsmacker/smacker.c','-o',work/'smacker.o'])
  run([*cxx,*flags,'-c','native/generated/wasm_backend.cpp','-o',work/'backend.o'])
  run([*cxx,*flags,'tests/native_retail_lan200.cpp',work/'backend.o',work/'smacker.o','-o',driver])
 if scenario.stat().st_size!=68376 or (~zlib.crc32(scenario.read_bytes())&0xffffffff)!=0x587ed177:raise ValueError('Original captured map transfer identity required')
 packet=root/'captures/lan/lan-game-start.txt';peers={}
 for row in packet.read_text().splitlines():
  _,side,text=row.split();b=bytes.fromhex(text);turn=int.from_bytes(b[4:6],'little')
  if b[8]==2 and 319<=turn<=356:
   data=b[12:];key=(turn,side)
   if key in peers and peers[key]!=data:raise ValueError('Inconsistent repeated turn')
   peers[key]=data
 if peers[(319,'H')][:5]!=bytes.fromhex('48e2bebc6a'):raise ValueError('Expected captured PC game seed')
 turns=work/'turns.txt';turns.write_text(''.join(f'{t} {s} {data.hex()}\n' for (t,s),data in sorted(peers.items())))
 report={'capture_sha256':sha(packet),'map_sha256':sha(scenario),'capture':{},'long_replays':[]}
 for slot in [0,1]:
  text=run([driver,cores,scenario,turns,slot]);report['capture'][['host','joiner'][slot]]=text.strip().splitlines()[-1];print(text.strip())
 for i in [1,2]:
  f=root/('replays/lan/INTERNAL_0000000'+str(i)+'.rep');frames,seed,actions,race,count,text_records=dec(f)
  path=work/('replay-'+str(i)+'.actions');path.write_text(''.join(f'{n} {owner} {b.hex()}\n' for (n,owner),b in sorted(actions.items())))
  dumps=[]
  for slot,side in [(0,'host'),(1,'joiner')]:
   dump=work/('long-'+str(i)+'-'+side+'.tsv');dumps.append(dump)
   print(run([driver,cores,scenario,path,slot,frames,race,hex(seed),dump,f.name]).strip())
  if sha(dumps[0])!=sha(dumps[1]):raise ValueError('Native host and joiner state differ')
  report['long_replays'].append({'sha256':sha(f),'frames':frames,'simulation_commands':count,'display_only_chat_records':text_records,'host_race':race,'seed':hex(seed),'matching_state_dump_sha256':sha(dumps[0])})
 (work/'report.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
