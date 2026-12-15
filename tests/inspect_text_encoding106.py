#!/usr/bin/env python3
"""Summarize semantic original-map string references without scanning binary payload as prose."""
from pathlib import Path
import argparse,collections,hashlib,json
from inventory_text_sections106 import sections,string_table
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def hangul(text):return any('\uac00'<=c<='\ud7a3' or '\u1100'<=c<='\u11ff' for c in text)
def classify(raw):
 try:
  text=raw.decode('utf-8')
  return ('utf8-korean' if hangul(text) else 'utf8'),text
 except UnicodeDecodeError:pass
 try:
  text=raw.decode('cp949')
  return ('cp949-korean' if hangul(text) else 'cp949-other'),text
 except UnicodeDecodeError:return 'not-utf8-or-cp949',None
def main():
 p=argparse.ArgumentParser();p.add_argument('--inventory',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/text-encoding106.json');a=p.parse_args()
 inventory=a.inventory.resolve();folder=inventory.parent;full=json.loads(inventory.read_text());rows=[];inputs={str(inventory):sha(inventory)}
 for m in full['maps']:
  chk=folder/f"map{m['index']}"/'0.bin';assert sha(chk)==m['chkSha256'];inputs[str(chk)]=sha(chk);sec=sections(chk.read_bytes());strings={}
  for tag,offset,size,body in sec:
   if tag.decode(errors='replace')!=m['chosenTag']:continue
   info,decoded=string_table(tag,body)
   if info['minimumHeaderComplete']:strings=decoded
  seen=set();counts=collections.Counter();examples=[]
  for ref in m['textReferences']:
   sid=ref['stringId']&65535 if m['chosenTag']=='STR 'else ref['stringId']
   if sid in seen:continue
   seen.add(sid);raw=strings.get(sid,b'')
   if not raw:continue
   key,text=classify(raw);counts[key]+=1
   if key=='cp949-korean' and len(examples)<3:
    examples.append(dict(stringId=sid,section=ref['section'],type=ref['kind'],rawBytes=len(raw),rawSha256=hashlib.sha256(raw).hexdigest(),decodedExcerpt=text[:150],controls=sorted(set(c for c in raw if c<32))))
  metadata=[]
  for tag,offset,size,body in sec:
   if tag!=b'SPRP'or size<4:continue
   for label,sid in [('title',int.from_bytes(body[:2],'little')),('description',int.from_bytes(body[2:4],'little'))]:
    raw=strings.get(sid,b'');key,text=classify(raw);metadata.append(dict(kind=label,stringId=sid,classification=key,rawSha256=hashlib.sha256(raw).hexdigest(),decodedExcerpt=(text or '')[:150]))
  rows.append(dict(index=m['index'],filename=m['filename'],mapSha256=m['sha256'],uniqueReferencedStrings=len(seen),classifications=dict(counts),cp949KoreanExamples=examples,metadata=metadata))
 result=dict(build=106,scope='Static authored text encoding evidence; classic high IDs are examined by their low WORD. No production encoding heuristic or runtime visibility claim is established by these counts alone.',mapCount=len(rows),mapsWithCp949KoreanReferences=sum(bool(r['classifications'].get('cp949-korean'))for r in rows),distinctCp949KoreanReferences=sum(r['classifications'].get('cp949-korean',0)for r in rows),maps=rows,inputSha256=inputs,sourceSha256={str(f.relative_to(ROOT)):sha(f)for f in[Path(__file__),ROOT/'tests/inventory_text_sections106.py']})
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(result,indent=2,ensure_ascii=False)+'\n');print(json.dumps({k:result[k]for k in('mapCount','mapsWithCp949KoreanReferences','distinctCp949KoreanReferences')}))
if __name__=='__main__':main()
