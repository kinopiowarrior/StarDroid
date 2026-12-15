#!/usr/bin/env python3
"""Classic protected MPQ parsing; original archives are never rewritten."""
from pathlib import Path
import argparse,hashlib,json,os,struct,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
from rebuild_mission_mpq import cipher,hash_name
sys.path.insert(0,str(ROOT/'tests'))
from run_mpq92 import archive,crypt_tail

def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def protected(raw,packed=True,encrypted=True,before=False,locale_decoys=True,shift=0xffe3,compressed_size=None,index_bits=0x10000000):
 name='test\\original.bin';header=1024;block=512;hashpos=640;start=32 if before else 1056
 offset=(start-header)&0xffffffff;sector=4096;key=hash_name('original.bin',3)
 if encrypted:key=((key+offset)^len(raw))&0xffffffff
 pieces=[raw[p:p+sector] for p in range(0,len(raw),sector)]
 pieces=[crypt_tail(b,key+i) if encrypted else b for i,b in enumerate(pieces)]
 if packed:
  positions=[4*(len(pieces)+1)]
  for p in pieces:positions.append(positions[-1]+len(p))
  table=struct.pack('<'+'I'*len(positions),*positions)
  wire=(crypt_tail(table,key-1) if encrypted else table)+b''.join(pieces)
 else:wire=b''.join(pieces)
 assert not before or start+len(wire)<=block
 flags=0x80000000|(0x200 if packed else 0)|(0x30000 if encrypted else 0)
 blocks=struct.pack('<IIII',0xffffffff,0xffffffff,0x7fffffff,0x80010200)+struct.pack('<IIII',offset,len(wire) if compressed_size is None else compressed_size,len(raw),flags)
 hashes=bytearray(b'\xff'*128);slot=hash_name(name,0)&7
 rows=[(0,0,0),(0x409,255,0),(0x409,0,1)] if locale_decoys else [(0x409,0,1)]
 for j,(locale,platform,index) in enumerate(rows):struct.pack_into('<IIHHI',hashes,((slot+j)&7)*16,hash_name(name,1),hash_name(name,2),locale,platform|0x1e00,index|index_bits)
 out=bytearray(max(header+32,start+len(wire)))
 out[:32]=struct.pack('<4sIIHHIIII',b'MPQ\x1a',16,0xffffffff,0xffff,0xffff,0xffffffff,0xffffffff,0xffffffff,0xffffffff)
 out[block:block+32]=cipher(blocks,hash_name('(block table)',3),True)
 out[hashpos:hashpos+128]=cipher(hashes,hash_name('(hash table)',3),True)
 out[header:header+32]=struct.pack('<4sIIHHIIII',b'MPQ\x1a',0xffffffff,0xffffffff,0xffff,shift,(hashpos-header)&0xffffffff,(block-header)&0xffffffff,0x80000008,0xf0000002)
 out[start:start+len(wire)]=wire
 return bytes(out)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--maps',type=Path);p.add_argument('--baseline',type=Path);a=p.parse_args()
 work=ROOT/'build-native/mpq97-tests';work.mkdir(parents=True,exist_ok=True);exe=work/'extract97'
 sources=[Path(__file__).resolve(),ROOT/'tests/run_mpq92.py',ROOT/'tests/native_mission_extract.cpp',*sorted((ROOT/'native-engine').glob('*.h'))]
 before={str(f.relative_to(ROOT)):sha(f) for f in sources}
 command=[os.environ.get('CXX','g++'),'-std=c++17','-O1','-I',str(ROOT/'native-engine'),str(ROOT/'tests/native_mission_extract.cpp'),'-o',str(exe)]
 subprocess.run(command,check=True)
 rows=[]
 def run(path,name='test/original.bin',binary=exe):
  target=work/'output.bin';target.unlink(missing_ok=True)
  proc=subprocess.run([str(binary.resolve()),str(path.resolve()),name,str(target.resolve())],capture_output=True,text=True,timeout=40)
  return proc,target.read_bytes() if proc.returncode==0 else None
 def case(label,data,expected=None):
  path=work/(label+'.mpq');path.write_bytes(data);proc,actual=run(path)
  if expected is None:assert proc.returncode!=0,(label,'accepted invalid fixture')
  else:assert proc.returncode==0 and actual==expected,(label,proc.stderr)
  rows.append({'case':label,'passed':True,'rejected':expected is None,'sha256':sha(path)})
 raw=bytes((i*37+19)%256 for i in range(12293))
 for packed in (False,True):
  for encrypted in (False,True):
   for before_file in (False,True):
    data=raw[:81] if before_file else raw
    case(f'wrapped-tables-file-before{int(before_file)}-packed{int(packed)}-encrypted{int(encrypted)}',protected(data,packed,encrypted,before_file),data)
 for advertised in (0,1,0xffffffff):case('ignored-compressed-length-'+str(advertised),protected(raw,compressed_size=advertised),raw)
 for shift in (3,35,0xab03,0xffe3):case('classic-shift-'+str(shift),protected(raw,shift=shift),raw)
 for shift in (23,31,255,0xffff):case('zero-sector-'+str(shift),protected(raw,shift=shift))
 for index in (0,0x10000000,0xf0000000):case('masked-block-index-'+str(index),protected(raw,index_bits=index),raw)
 data=bytearray(protected(raw,encrypted=False));struct.pack_into('<I',data,1056+4,len(data)+1);case('out-of-file-sector-end',data)
 data=bytearray(protected(raw,encrypted=False));struct.pack_into('<I',data,1056,4);case('sector-overlaps-offset-table',data)
 data=bytearray(protected(raw));struct.pack_into('<I',data,1024+16,0x100000);case('table-outside-file',data)
 data=bytearray(protected(raw));struct.pack_into('<I',data,1024+28,0x0fffffff);case('table-count-outside-file',data)
 # Existing ordinary MPQs, CRC/hash details are separately covered by archive92.
 for prefix in (0,512):
  for packed in (False,True):
   for encrypted in (False,True):case(f'ordinary-{prefix}-{packed}-{encrypted}',archive(raw,packed,encrypted,prefix),raw)
 external=[]
 if a.maps:
  for meta_path in sorted(a.maps.glob('scmscx-*.json')):
   meta=json.loads(meta_path.read_text())
   if not isinstance(meta,dict):continue
   entry=meta.get('meta',{});expected=entry.get('chkhash')
   if not expected:continue
   map_id=meta_path.stem.removeprefix('scmscx-');files=list(a.maps.glob(map_id+'-*.scx'))
   if not files:continue
   path=files[0];original=sha(path);assert original==entry['mpq_hash'];proc,chk=run(path,'staredit/scenario.chk')
   assert proc.returncode==0 and hashlib.sha256(chk).hexdigest()==expected,(path.name,proc.stderr)
   assert sha(path)==original
   row={'map':path.name,'source':'https://scmscx.com/map/'+map_id,'sha256':original,'chkSha256':expected,'passed':True}
   if map_id=='63gTbhtT':
    (path.with_suffix('.scx.chk')).write_bytes(chk)
    if a.baseline:
     old,_=run(path,'staredit/scenario.chk',a.baseline);assert old.returncode!=0;row['baselineError']=old.stderr.strip()
   external.append(row)
 after={str(f.relative_to(ROOT)):sha(f) for f in sources};assert before==after,'Production sources changed during MPQ test'
 report={'passed':True,'sources':before,'binarySha256':sha(exe),'buildCommand':command,'checks':rows,'originalMaps':external,'mapCount':len(external)}
 out=ROOT/'validation/mpq97.json';out.parent.mkdir(exist_ok=True);out.write_text(json.dumps(report,indent=2)+'\n');print('PASS',len(rows),'MPQ97 cases;',len(external),'unchanged original maps')
if __name__=='__main__':main()
