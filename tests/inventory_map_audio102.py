#!/usr/bin/env python3
"""Inspect unchanged original-map audio references using the production MPQ reader.

This is static asset coverage, not evidence that each authored audio trigger ran.
Original archives and raw CHK filename bytes are never changed.
"""
from pathlib import Path
import argparse, collections, hashlib, json, struct, subprocess, datetime
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def display(b):
 for encoding in ('utf-8','cp949','latin1'):
  try:return b.decode(encoding)
  except UnicodeDecodeError:pass

def extract(exe, archive, requests, out):
 out.mkdir(parents=True,exist_ok=True);request=out/'requests.tsv'
 request.write_text(''.join(f'{i}\t{raw.hex()}\n' for i,raw in requests))
 cmd=[str(exe),str(archive),str(request),str(out)]
 r=subprocess.run(cmd,text=True,capture_output=True);(out/'extract.log').write_text(r.stdout+r.stderr)
 if r.returncode:raise RuntimeError(str(cmd)+': '+r.stderr)
 rows={}
 for line in r.stdout.splitlines():
  i,status,detail=line.split('\t',2);entry={'status':status}
  if status=='read':
   p=out/(i+'.bin');entry.update(path=str(p),bytes=p.stat().st_size,sha256=sha(p))
  elif status=='error':entry['error']=detail
  rows[int(i)]=entry
 return rows

def sections(chk):
 out=[];at=0;seen=set()
 while at+8<=len(chk) and at not in seen:
  seen.add(at)
  if len(seen)>262144:raise ValueError('CHK section limit exceeded')
  tag=chk[at:at+4];n=struct.unpack_from('<i',chk,at+4)[0];next_at=at+8+n
  if next_at<0 or next_at>len(chk):break
  if n>=0:out.append((tag,chk[at+8:next_at]))
  at=next_at
 return out

def references(chk):
 sec=sections(chk);strings={};refs=collections.defaultdict(lambda:{'count':0,'examples':[]})
 # STRx takes precedence as it does in the map loader; raw names retain their encoding.
 candidates=[(tag,body) for tag,body in sec if tag in (b'STR ',b'STRx')]
 if any(tag==b'STRx' for tag,_ in candidates):candidates=[(tag,b) for tag,b in candidates if tag==b'STRx']
 for tag,body in candidates:
  width=4 if tag==b'STRx' else 2;fmt='<I' if width==4 else '<H'
  if len(body)<width:continue
  count=min(struct.unpack_from(fmt,body)[0],(len(body)-width)//width)
  if count>1048576:raise ValueError('CHK string count limit exceeded')
  strings={}
  for i in range(1,count+1):
   off=struct.unpack_from(fmt,body,i*width)[0]
   if off>=len(body):continue
   end=body.find(b'\0',off);end=len(body) if end<0 else end
   # Audio asset paths cannot be payloads; keep bounded unmodified raw names.
   if end-off<=4096:strings[i]=body[off:end]
 def ref(i,kind,where):
  if i<=0:return
  refs[i]['count']+=1
  if len(refs[i]['examples'])<8:refs[i]['examples'].append({'kind':kind,'index':where})
 for tag,body in sec:
  if tag==b'WAV ':
   for i in range(len(body)//4):ref(struct.unpack_from('<I',body,i*4)[0],'WAV',i)
  if tag in (b'TRIG',b'MBRF'):
   for t in range(len(body)//2400):
    for a in range(64):
     pos=t*2400+320+a*32;typ=body[pos+26]
     if typ in ((7,8) if tag==b'TRIG' else (2,8)):
      ref(struct.unpack_from('<I',body,pos+8)[0],tag.decode().strip(),[t,a,typ])
 ids=set(refs)|{i for i,raw in strings.items() if raw.lower().endswith((b'.wav',b'.ogg'))}
 rows=[];invalid=[]
 for i in sorted(ids):
  raw=strings.get(i)
  if raw is None or not raw:
   if i in refs:invalid.append({'stringId':i,**refs[i]})
   continue
  if i not in refs and not raw.lower().endswith((b'.wav',b'.ogg')):continue
  rows.append({'stringId':i,'rawHex':raw.hex(),'displayName':display(raw),**refs[i]})
 return rows,invalid

def wav_info(data):
 if data[:4]==b'OggS':return {'container':'Ogg','bytes':len(data)}
 if len(data)<12 or data[:4]!=b'RIFF' or data[8:12]!=b'WAVE':return {'container':'other','signatureHex':data[:16].hex(),'bytes':len(data)}
 declared=struct.unpack_from('<I',data,4)[0]+8
 limit=declared if 12<=declared<=len(data) else len(data)
 out={'container':'RIFF/WAVE','bytes':len(data),'declaredRiffBytes':declared,'parsedRiffBytes':limit,'bytesOutsideDeclaredRiff':len(data)-limit,'chunks':[]};at=12
 while at+8<=limit:
  tag=data[at:at+4];n=struct.unpack_from('<I',data,at+4)[0];available=limit-at-8
  row={'tag':tag.decode('ascii','replace'),'offset':at,'declaredBytes':n,'availableBytes':available}
  if tag==b'fmt ' and min(n,available)>=16:
   vals=struct.unpack_from('<HHIIHH',data,at+8);out.update(zip(('codec','channels','sampleRate','byteRate','blockAlign','bitsPerSample'),vals))
   if min(n,available)>=20:out['extraBytes']=struct.unpack_from('<H',data,at+24)[0];out['samplesPerBlock']=struct.unpack_from('<H',data,at+26)[0]
  if tag==b'fact' and min(n,available)>=4:out['factSampleFrames']=struct.unpack_from('<I',data,at+8)[0]
  if tag==b'data':out['declaredDataBytes']=n;out['availableDataBytes']=min(n,available)
  if n>available:row['truncated']=True;out['truncatedChunk']=row;out['chunks'].append(row);break
  out['chunks'].append(row);at+=8+n+(n&1)
 if at<limit and not out.get('truncatedChunk'):out['trailingBytes']=limit-at
 return out

def main():
 p=argparse.ArgumentParser();p.add_argument('--maps',type=Path,required=True);p.add_argument('--data',type=Path,required=True);p.add_argument('--extractor',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--manifest',type=Path,default=ROOT/'tests/eud_maps101_sources.json');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);exe=a.extractor.resolve();manifest=json.loads(a.manifest.read_text());rows=[];allraw={};inputs={}
 for ix,item in enumerate(manifest):
  archive=(a.maps/item['filename']).resolve();assert sha(archive)==item['sha256'];inputs[str(archive)]=item['sha256'];folder=out/f'map{ix}'
  chkrow=extract(exe,archive,[(0,b'staredit\\scenario.chk')],folder/'chk')[0];assert chkrow['status']=='read'
  refs,invalid=references(Path(chkrow['path']).read_bytes());unique={}
  for r in refs:
   raw=bytes.fromhex(r['rawHex']);unique.setdefault(raw,len(unique));allraw.setdefault(raw,len(allraw))
  assets=extract(exe,archive,[(i,raw)for raw,i in unique.items()],folder/'assets')
  for r in refs:
   raw=bytes.fromhex(r['rawHex']);r['mapAsset']=assets[unique[raw]]
   if r['mapAsset']['status']=='read':r['format']=wav_info(Path(r['mapAsset']['path']).read_bytes())
  rows.append({'index':ix,'filename':item['filename'],'sha256':item['sha256'],'chk':chkrow,'references':refs,'invalidStringReferences':invalid})
  print('Inventoried',ix,item['filename'],len(refs),'audio strings',flush=True)
 core={}
 for name in ('patch_rt.mpq','BrooDat.mpq','StarDat.mpq'):
  path=(a.data/name).resolve();inputs[str(path)]=sha(path)
  core[name]=extract(exe,path,[(i,raw)for raw,i in allraw.items()],out/'core'/name)
 counts=collections.Counter();codecs=collections.Counter();examples=collections.defaultdict(list)
 for row in rows:
  for r in row['references']:
   raw=bytes.fromhex(r['rawHex']);r['coreAssets']={name:table[allraw[raw]] for name,table in core.items() if table[allraw[raw]]['status']!='missing'}
   status=r['mapAsset']['status'];key='map_'+status
   if status=='missing':key='core_only' if any(x['status']=='read'for x in r['coreAssets'].values()) else 'missing_everywhere'
   counts[key]+=1
   if len(examples[key])<30:examples[key].append({'map':row['filename'],'stringId':r['stringId'],'name':r['displayName'],'rawHex':r['rawHex']})
   fmt=r.get('format',{});codec=fmt.get('codec')
   if codec is not None:codecs[str(codec)]+=1
   malformed=fmt.get('truncatedChunk',{})
   complete_data='declaredDataBytes'in fmt and fmt['declaredDataBytes']==fmt.get('availableDataBytes')
   for label,yes in [('codec49',codec==49),('truncated',bool(malformed)),('optional_metadata_damage',bool(malformed)and malformed['tag']not in('fmt ','data')and complete_data),('truncated_audio_payload','declaredDataBytes'in fmt and not complete_data),('bytes_outside_declared_riff',bool(fmt.get('bytesOutsideDeclaredRiff'))),('riff_length_mismatch',fmt.get('container')=='RIFF/WAVE' and fmt.get('declaredRiffBytes')!=fmt.get('bytes'))]:
    if yes:
     counts[label]+=1
     if len(examples[label])<30:examples[label].append({'map':row['filename'],'stringId':r['stringId'],'name':r['displayName'],'asset':r['mapAsset'],'format':fmt})
 report={'build':102,'scope':'Static original-map audio inventory; not trigger execution or playback acceptance','createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'originalCount':len(rows),'uniqueRawNames':len(allraw),'counts':dict(counts),'mapCodecs':dict(codecs),'examples':dict(examples),'maps':rows,'inputSha256':inputs,'extractorSha256':sha(exe),'extractorSourceSha256':sha(ROOT/'tests/extract_map_audio102.cpp'),'driverSha256':sha(__file__),'originalInputsUnchanged':all(sha(path)==h for path,h in inputs.items())}
 (out/'inventory102.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n');print(json.dumps({'counts':report['counts'],'codecs':report['mapCodecs'],'uniqueRawNames':len(allraw)},indent=2))
if __name__=='__main__':main()
