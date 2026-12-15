#!/usr/bin/env python3
"""Verify sparse MPQ sectors, physical bounds, original WAV extraction and Java rekeying."""
from pathlib import Path
import argparse,datetime,fcntl,hashlib,json,os,re,struct,subprocess,sys
from create_mpq_empty102 import sparse_archive,scenario
from create_ums_fixtures89 import cipher,hash_name
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--map',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/mpq-empty102');p.add_argument('--report',type=Path,default=ROOT/'validation/mpq-empty102.json')
 p.add_argument('--compile-lock',type=Path,help='Shared lock held only while a compiler runs');p.add_argument('--storm-reference',type=Path,required=True);p.add_argument('--javac',default='javac');p.add_argument('--java',default='java');p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/json-20240303.jar')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);headers=set()
 def include(path):
  path=path.resolve()
  if path in headers:return
  headers.add(path)
  for name in re.findall(r'^#include "([^\"]+)"',path.read_text(),re.M):include(path.parent/name)
 include(ROOT/'native-engine/data_loading.h')
 sources=sorted(headers)+[ROOT/'tests'/n for n in ['run_mpq_empty102.py','create_mpq_empty102.py','create_mpq_zlib100.py','create_eud_save95.py','create_ums_fixtures89.py','native_mpq_zlib100.cpp','extract_map_audio102.cpp','NativeEmptySectors102Test.java']]+[ROOT/'app/src/main/java/org/openbw/androidtest'/n for n in ['NativeData.java','NativeMapArchive.java','NearbyProtocol.java']]
 before={p.relative_to(ROOT).as_posix():sha(p)for p in sources};inputs={str(a.map.resolve()):sha(a.map),str(a.storm_reference.resolve()):sha(a.storm_reference),str(a.json_jar.resolve()):sha(a.json_jar)}
 assert sha(a.storm_reference)=='a2a93367521d51d0cfd44bcfa84b41faa37271f78a711cdce17aa05ba37ac331','Pinned StormLib source bytes differ'
 reference=a.storm_reference.read_text();assert 'if(dwRawBytesInThisSector != 0)'in reference and 'memset(pbOutSector, 0, dwBytesInThisSector);'in reference
 steps=[];cases=[];groups={};artifacts={}
 def run(name,cmd,timeout=180):
  cmd=list(map(str,cmd));lock=None
  try:
   if a.compile_lock and Path(cmd[0]).name in ('g++','gcc','javac'):
    lock=a.compile_lock.open('a');fcntl.flock(lock,fcntl.LOCK_EX)
   r=subprocess.run(cmd,capture_output=True,text=True,timeout=timeout,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0','UBSAN_OPTIONS':'halt_on_error=1:print_stacktrace=1'})
  finally:
   if lock:lock.close()
  log=out/(name+'.log');log.write_text(r.stdout+r.stderr);steps.append({'name':name,'command':cmd,'exitCode':r.returncode,'passed':r.returncode==0,'log':str(log),'logSha256':sha(log)})
  if r.returncode:raise RuntimeError(log.read_text()[-6000:])
  return r.stdout
 def add(group,data,expected,valid=True):
  groups[group]=groups.get(group,0)+1;cases.append(struct.pack('<BBBIII',2,int(valid),0,len(expected)+16,len(data),len(expected)if valid else 0)+data+(expected if valid else b''))
 for sector in (512,4096):
  block=bytes(i%251+1 for i in range(sector))
  for tail in (1,31,sector-1):
   for label,data in [('head',bytes(sector)+block+block[:tail]),('middle',block+bytes(sector)+block[:tail]),('tail',block+block+bytes(tail)),('all',bytes(2*sector+tail)),('alternating',block+bytes(sector)+block+bytes(tail))]:
    for encrypted in (False,True):
     for crc in (False,True):
      for mixed in (False,True):
       add('zero-'+label,sparse_archive(data,encrypted=encrypted,crc=crc,mixed=mixed,sector=sector,protected_size=not crc),data)
  data=block+bytes(sector)+block[:37]
  for encrypted in (False,True):
   for crc in (False,True):
    for bad in ['descending','overlap','outside']+(['checksum-end']if crc else[]):add('reject-'+bad,sparse_archive(data,encrypted=encrypted,crc=crc,sector=sector,bad=bad),data,False)
    broken=sparse_archive(data,encrypted=encrypted,crc=crc,sector=sector)
    add('reject-truncated-table',broken[:180],data,False)
 fixture=out/'empty-cases.bin';fixture.write_bytes(struct.pack('<I',len(cases))+b''.join(cases))
 binary=out/'native-mpq-empty102';flags=['g++','-std=c++17','-O1','-g','-fno-omit-frame-pointer','-fsanitize=address,undefined','-I'+str(ROOT/'native-engine')]
 run('build',flags+[ROOT/'tests/native_mpq_zlib100.cpp','-o',binary]);summary=json.loads(run('fixtures',[binary,fixture]).split('RESULT ')[1]);artifacts[str(binary)]=sha(binary)
 regression=out/'eud102-mpq-empty-sectors.scx';run('regression-map-generation',[sys.executable,ROOT/'tests/create_mpq_empty102.py',regression]);decoded=out/'regression.chk';run('regression-map-extraction',[binary,'--extract',regression,decoded]);assert decoded.read_bytes()==scenario()
 # Exercise the actual private Java compactor with a changed FIX_KEY offset.
 # Its output is decoded again by the native reader, preserving both keys/zeros.
 rows=[];rekey_expected={};rekey_checks=0
 for crc in (False,True):
  for label,bad in [('valid',None),('descending','descending'),('outside','outside')]:
   name=('crc-'if crc else'plain-')+label;data=bytes(512)+bytes(i%251+1 for i in range(512))+bytes(47)
   blob=sparse_archive(data,encrypted=True,crc=crc,fix_key=True,offset=4096,bad=bad);wire=blob[4096:]
   prefix=sparse_archive(data,encrypted=True,crc=crc,fix_key=True,offset=176)[:176]
   (out/(name+'.wire')).write_bytes(wire);(out/(name+'.prefix')).write_bytes(prefix)
   flag=0x80030200|(0x04000000 if crc else 0);rows.append('\t'.join(map(str,[name,int(bad is None),4096,176,len(data),flag,512])))
   if bad is None:rekey_expected[name]=data
 (out/'rekey.tsv').write_text('\n'.join(rows)+'\n')
 classes=out/'classes';classes.mkdir(exist_ok=True)
 run('java-build',[a.javac,'-cp',a.json_jar,'-d',classes,*[ROOT/'app/src/main/java/org/openbw/androidtest'/n for n in ['NativeData.java','NativeMapArchive.java','NearbyProtocol.java']],ROOT/'tests/NativeEmptySectors102Test.java'])
 run('java-rekey',[a.java,'-cp',str(classes)+os.pathsep+str(a.json_jar),'org.openbw.androidtest.NativeEmptySectors102Test',out])
 for name,expected in rekey_expected.items():
  path=out/(name+'.chk');run('native-rekey-'+name,[binary,'--extract',out/(name+'.mpq'),path]);assert path.read_bytes()==expected;rekey_checks+=1
 # Unchanged protected Bounce Ball original: four named audio members.
 extractor=out/'extract-map-audio102';run('extractor-build',flags+[ROOT/'tests/extract_map_audio102.cpp','-o',extractor]);artifacts[str(extractor)]=sha(extractor)
 names=['staredit\\wav\\Water.wav','staredit\\wav\\WaterBounce.wav','staredit\\wav\\Main.wav','staredit\\wav\\se14.wav']
 requests=out/'original-requests.tsv';requests.write_text(''.join(str(i)+'\t'+name.encode().hex()+'\n'for i,name in enumerate(names)))
 original_dir=out/'original-audio';text=run('original-extraction',[extractor,a.map.resolve(),requests,original_dir]);status=[line.split('\t')for line in text.splitlines()];assert len(status)==4 and all(row[1]=='read'for row in status)
 # Independently read this protected original's classic header/tables. No
 # native metadata is reused to decide where the zero spans must appear.
 raw=a.map.read_bytes();header=512;assert raw[header:header+4]==b'MPQ\x1a'
 fields=struct.unpack_from('<4sIIHHIIII',raw,header);sector=512<<(fields[4]&31)
 htpos=(header+fields[5])&0xffffffff;btpos=(header+fields[6])&0xffffffff;hn=fields[7]&0xfffffff;bn=fields[8]&0xfffffff
 ht=list(struct.iter_unpack('<IIHHI',cipher(raw[htpos:htpos+hn*16],hash_name('(hash table)',3),False)))
 bt=list(struct.iter_unpack('<IIII',cipher(raw[btpos:btpos+bn*16],hash_name('(block table)',3),False)))
 originals=[]
 for i,name in enumerate(names):
  path=original_dir/(str(i)+'.bin');data=path.read_bytes();assert data[:4]==b'RIFF'and data[8:12]==b'WAVE';declared=struct.unpack_from('<I',data,4)[0]+8
  assert declared<=len(data) and len(data)-declared==4096,'Original protected WAV length relationship changed'
  matches=[h for h in ht if h[0]==hash_name(name,1)and h[1]==hash_name(name,2)and h[3]==0]
  hit=next((h for h in matches if h[2]==0x409),matches[0]);block=bt[hit[4]&0xfffffff];start=(header+block[0])&0xffffffff;count=(block[2]+sector-1)//sector
  assert block[2]==len(data)and block[3]==0x80000200
  offsets=struct.unpack_from('<'+'I'*(count+1),raw,start)
  empty=[{'sector':j,'decodedOffset':j*sector,'decodedBytes':min(sector,len(data)-j*sector)}for j in range(count)if offsets[j]==offsets[j+1]]
  assert empty,'Original no longer contains an empty stored sector'
  for span in empty:assert not any(data[span['decodedOffset']:span['decodedOffset']+span['decodedBytes']]),'Empty sector did not become exact zero bytes'
  # Independent media decoder confirms the complete RIFF prefix is playable.
  pcm=out/('original-'+str(i)+'.s16le');run('ffmpeg-original-'+str(i),['ffmpeg','-nostdin','-v','error','-y','-i',path,'-f','s16le','-acodec','pcm_s16le',pcm]);assert pcm.stat().st_size>0
  originals.append({'name':name,'path':str(path),'bytes':len(data),'sha256':sha(path),'riffBytes':declared,'bytesOutsideDeclaredRiff':4096,'emptySectorSpans':empty,'ffmpegPcmBytes':pcm.stat().st_size,'ffmpegPcmSha256':sha(pcm)})
 stable=all(sha(ROOT/name)==digest for name,digest in before.items())and all(sha(name)==digest for name,digest in inputs.items())
 report={'build':102,'passed':stable,'complete':True,'sourcesUnchangedDuringRun':stable,'originalInputsUnchangedDuringRun':stable,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'summary':summary,'caseGroups':groups,'sourceSha256':before,'inputSha256':inputs,'fixtureSha256':sha(fixture),'binarySha256':sha(binary),'artifactSha256':artifacts,'steps':steps,'regressionMap':{'path':str(regression),'sha256':sha(regression),'license':'CC0-1.0','decodedSha256':sha(decoded),'nativeExtractEqualsGeneratedScenario':True},'javaRekeyCases':len(rows),'javaNativeRoundtrips':rekey_checks,'originalAudio':originals,'provenance':{'url':'https://github.com/ladislav-zezula/StormLib/blob/116135c27e8c0dcf8ea0a0c549a6d737ce10fc73/src/SFileReadFile.cpp','referenceSha256':sha(a.storm_reference),'behavior':'ReadMpqSectors zero-fills a decoded sector when its stored byte count is zero; no upstream source copied into production'},'sanitizers':['address','undefined'],'leakSanitizer':False,'physicalAndroidTested':False}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:report[k]for k in ['passed','summary','caseGroups','javaRekeyCases','javaNativeRoundtrips','originalAudio']},indent=2));return 0 if stable else 1
if __name__=='__main__':raise SystemExit(main())
