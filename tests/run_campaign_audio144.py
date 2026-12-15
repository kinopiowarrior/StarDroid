#!/usr/bin/env python3
"""Check every imported campaign's actual briefing/trigger audio against its bundle."""
import argparse,hashlib,json,struct,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--generation',type=Path,required=True);p.add_argument('--game',type=Path,required=True);a=p.parse_args()
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def normalize(s):return s.replace('\\','/').lower()
checks=[];missing=[];unused=0
for bundle in sorted(a.game.glob('*.zip')):
 with zipfile.ZipFile(bundle) as z:manifest=json.loads(z.read('manifest.json'))
 if manifest.get('format')!='openbw-mission-bundle-v1':continue
 names={normalize(e['name']) for e in manifest['entries']}
 scenario=next((n for n in names if n.endswith('/staredit/scenario.chk')),None)
 if scenario is None:continue
 file=a.generation/'classic'/scenario;data=file.read_bytes();sections={};at=0
 while at+8<=len(data):
  tag=data[at:at+4];length=struct.unpack_from('<I',data,at+4)[0]
  assert length<=len(data)-at-8,'Truncated scenario'
  sections[tag]=data[at+8:at+8+length];at+=8+length
 wide=b'STRx' in sections;text=sections.get(b'STRx',sections.get(b'STR ',b''));size=4 if wide else 2;fmt='<I' if wide else '<H'
 count=struct.unpack_from(fmt,text,0)[0];strings={}
 for i in range(1,count+1):
  off=struct.unpack_from(fmt,text,i*size)[0]
  if 0<off<len(text):strings[i]=normalize(text[off:text.find(b'\0',off)].decode('cp1252'))
 prefix=scenario.rsplit('/staredit/',1)[0]+'/'
 referenced=[]
 for tag in (b'TRIG',b'MBRF'):
  actions=sections.get(tag,b'');assert len(actions)%2400==0
  for record in range(0,len(actions),2400):
   for i in range(64):
    start=record+320+i*32;kind=actions[start+26];index=struct.unpack_from('<I',actions,start+8)[0]
    if kind not in ((7,8) if tag==b'TRIG' else (2,8)) or not index:continue
    name=strings.get(index,'')
    if not name:continue
    full=prefix+name;referenced.append(full)
    if full not in names:missing.append({'scenario':scenario,'section':tag.decode(),'path':name})
 unused+=len(manifest.get('missing',[]))
 checks.append({'mission':manifest['mission'],'audioActions':len(referenced),'uniqueAudio':len(set(referenced)),'scenarioSha256':sha(file),'bundleSha256':sha(bundle)})
assert len(checks)==64,len(checks)
assert not missing,missing
report={'passed':True,'build':144,'scope':'Every actual TRIG transmission/play-sound and MBRF sound/transmission reference in all64 CASC campaign scenarios resolves in its produced playable mission bundle. Unused legacy file-list entries do not count as missing active campaign dialogue.','campaigns':len(checks),'audioActions':sum(c['audioActions']for c in checks),'uniquePerMissionAudio':sum(c['uniqueAudio']for c in checks),'unusedLegacyListEntries':unused,'checks':checks,'sourceSha256':{str(Path(__file__).relative_to(ROOT)):sha(Path(__file__))},'limitations':['Reference and payload presence audit, not an audible Android playthrough. Imported localization is enUS.']}
(ROOT/'validation/campaign-audio144.json').write_text(json.dumps(report,indent=2)+'\n');print({k:v for k,v in report.items()if k not in ('checks','sourceSha256')})
