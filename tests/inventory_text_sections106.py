#!/usr/bin/env python3
"""Read-only inventory of original CHK text sections and authored text references."""
from pathlib import Path
import argparse,collections,datetime,hashlib,json,struct,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sections(data):
 at=0;visited=set();rows=[]
 while at+8<=len(data) and at not in visited:
  visited.add(at)
  if len(visited)>262144:raise ValueError('section limit')
  tag=data[at:at+4];size=struct.unpack_from('<i',data,at+4)[0];nxt=at+8+size
  if not 0<=nxt<=len(data):break
  if size>=0:rows.append((tag,at+8,size,data[at+8:nxt]))
  at=nxt
 return rows

def string_table(tag,body):
 width=4 if tag==b'STRx' else 2
 if len(body)<width:return {'minimumHeaderComplete':False,'bytes':len(body)},{}
 count=int.from_bytes(body[:width],'little');bounded=min(count,(len(body)-width)//width)
 strings={};invalid=[]
 for i in range(1,bounded+1):
  at=int.from_bytes(body[i*width:(i+1)*width],'little')
  if at>=len(body):invalid.append(i);continue
  end=body.find(b'\0',at);end=len(body) if end<0 else end
  strings[i]=body[at:end]
 return {'minimumHeaderComplete':True,'bytes':len(body),'declaredCount':count,'offsetsPresent':bounded,'completeOffsetTable':count==bounded,'invalidOffsets':invalid},strings

def display(raw):
 for enc in ('utf-8','cp949','windows-1252'):
  try:return raw.decode(enc),enc
  except UnicodeDecodeError:pass
 return raw.decode('latin1'),'latin1'
def main():
 p=argparse.ArgumentParser();p.add_argument('--maps',type=Path,required=True);p.add_argument('--extractor',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);req=out/'request.tsv';req.write_text('0\t'+b'staredit\\scenario.chk'.hex()+'\n')
 manifest=json.loads((ROOT/'tests/eud_maps105_sources.json').read_text());rows=[]
 for index,item in enumerate(manifest):
  archive=(a.maps/item['filename']).resolve();assert sha(archive)==item['sha256'];folder=out/f'map{index}';folder.mkdir(exist_ok=True)
  r=subprocess.run([str(a.extractor.resolve()),str(archive),str(req),str(folder)],capture_output=True,text=True,check=True);(folder/'extract.log').write_text(r.stdout+r.stderr);chk=(folder/'0.bin').read_bytes();sec=sections(chk)
  tables=[];valid_by_tag={};last_by_tag={}
  for tag,at,size,body in sec:
   if tag not in (b'STR ',b'STRx'):continue
   info,strings=string_table(tag,body);info.update(tag=tag.decode(),offset=at,sha256=hashlib.sha256(body).hexdigest());tables.append(info);last_by_tag[tag]=(info,strings)
   if info['minimumHeaderComplete']:valid_by_tag[tag]=(info,strings)
  version=next((int.from_bytes(b[:2],'little')for t,o,n,b in reversed(sec)if t==b'VER 'and n>=2),0)
  tag=b'STRx' if b'STRx'in valid_by_tag and (b'STR 'not in valid_by_tag or version in(64,206)) else b'STR '
  info,strings=valid_by_tag.get(tag,({},{}));bad,laststrings=last_by_tag.get(tag,({},{}))
  refs=[];counts=collections.Counter();actions=collections.Counter();section_triggers=collections.Counter()
  for typ,at,size,body in sec:
   if typ not in (b'MBRF',b'TRIG'):continue
   for t in range(size//2400):
    section_triggers[typ.decode()]+=1
    for ai in range(64):
     pos=t*2400+320+ai*32;kind=body[pos+26]
     if not kind:break
     actions[(typ.decode(),kind)]+=1
     if kind not in ((3,4,8)if typ==b'MBRF'else(7,9,12)):continue
     sid=struct.unpack_from('<I',body,pos+4)[0];flags=body[pos+28];counts[(typ.decode(),kind,sid)]+=1
     if not sid:continue
     raw=strings.get(sid,b'');text,encoding=display(raw)
     refs.append({'section':typ.decode(),'trigger':t,'action':ai,'kind':kind,'stringId':sid,'flags':flags,'rawHex':raw.hex(),'text':text,'encoding':encoding,'selectedMinimumHeader':bool(info),'lastSectionResolvesText':bool(laststrings.get(sid,b''))})
  unique=[];seen=set()
  for r in refs:
   key=(r['section'],r['kind'],r['stringId'])
   if key not in seen:unique.append(r);seen.add(key)
  row={'index':index,'filename':item['filename'],'sha256':item['sha256'],'chkSha256':hashlib.sha256(chk).hexdigest(),'chkBytes':len(chk),'version':version,'stringSections':tables,'chosenTag':tag.decode(),'lastSectionMissingMinimumHeader':bool(bad) and not bad['minimumHeaderComplete'],'textReferences':unique,'textReferenceCount':len(refs),'triggers':dict(section_triggers),'actionKinds':{f'{k[0]}:{k[1]}':v for k,v in sorted(actions.items())},'originalUnchanged':sha(archive)==item['sha256']}
  row['classicHighIdCandidates']=[]
  if tag==b'STR ':
   for refrow in unique:
    sid=refrow['stringId']
    if sid<=65535:continue
    raw=strings.get(sid&65535,b'')
    row['classicHighIdCandidates'].append(dict(section=refrow['section'],trigger=refrow['trigger'],action=refrow['action'],kind=refrow['kind'],rawStringId=sid,lowWordId=sid&65535,candidateBytes=len(raw),candidateSha256=hashlib.sha256(raw).hexdigest()))
  rows.append(row)
  print(index,item['filename'],'tables',[(t['tag'],t['bytes'],t.get('declaredCount'),t.get('completeOffsetTable'))for t in tables],'textrefs',len(refs),'unique',len(unique),flush=True)
 report={'build':106,'scope':'Static original-map text inventory; not evidence of runtime text execution or glyph visibility','createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'originalMapCount':len(rows),'duplicateStringSections':sum(len(r['stringSections'])>1 for r in rows),'tailMissingMinimumHeader':sum(r['lastSectionMissingMinimumHeader']for r in rows),'maps':rows,'driverSha256':sha(__file__),'extractorSha256':sha(a.extractor),'extractorSourceSha256':sha(ROOT/'tests/extract_map_audio102.cpp')}
 (out/'text-inventory106.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
 compact={k:v for k,v in report.items()if k!='maps'};compact['maps']=[]
 for row in rows:
  entry={k:v for k,v in row.items()if k not in('textReferences','actionKinds')}
  entry['uniqueVisibleTextReferences']=len(row['textReferences'])
  entry['referenceKinds']=dict(collections.Counter(r['section']+str(r['kind'])for r in row['textReferences']))
  entry['stringSections']=[]
  for table in row['stringSections']:
   item={k:v for k,v in table.items()if k!='invalidOffsets'};item['invalidOffsetCount']=len(table.get('invalidOffsets',[]));entry['stringSections'].append(item)
  compact['maps'].append(entry)
 compact['fullDiagnosticSha256']=sha(out/'text-inventory106.json')
 compact['notes']=['This compact report omits authored prose and raw game/map assets.','Only minimum-header admission is assessed; three protected original maps intentionally exceed their available offset count.','Candidate low-WORD mappings are static evidence, not proof that every referenced trigger executes or renders.']
 (out/'text-inventory106-compact.json').write_text(json.dumps(compact,indent=2)+'\n')

if __name__=='__main__':main()
