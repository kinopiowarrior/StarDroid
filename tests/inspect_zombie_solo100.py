#!/usr/bin/env python3
"""Verify original trigger23 caused the tested P1-only Zombie session to lose.

Read-only analysis of an unchanged original archive/CHK and native diagnostics.
Does not claim a universal single-player ban or that alternate roles were tested.
"""
from pathlib import Path
import argparse,collections,hashlib,json,re,struct

def sha(data):return hashlib.sha256(data).hexdigest()
def need(value,reason):
 if not value:raise ValueError(reason)

def main():
 parser=argparse.ArgumentParser(description=__doc__)
 parser.add_argument('--map',type=Path,required=True)
 parser.add_argument('--chk',type=Path,required=True)
 parser.add_argument('--run',type=Path,required=True)
 parser.add_argument('--live-triggers',type=Path,required=True)
 parser.add_argument('--state',type=Path,required=True)
 parser.add_argument('--log',type=Path,required=True)
 parser.add_argument('--output',type=Path,required=True)
 args=parser.parse_args();archive=args.map.read_bytes();chk=args.chk.read_bytes();live=args.live_triggers.read_bytes()
 state=args.state.read_bytes();log=args.log.read_bytes();run=json.loads(args.run.read_text())
 need(sha(archive)=='f549de7a48ddcfb36bcca21698aa948d5760268fb4cdbbbf18921f66a068a62e','Original Zombie archive differs')
 need(run['mapSha256']==sha(archive)and run['mode']=='solo'and run['exitCode']==1 and run['passed']is False,'Observed run differs')
 need(run['logSha256']==sha(log)and run['stateDumpSha256']==sha(state),'Observed run files changed')
 need(b'PHASE loaded viewpoint=0 humans=7 solo=1'in log,'Run was not the tested P1-only session')
 need(b'FAIL: Map showed no native gameplay activity'in log and b'EUD compatibility:'not in log,'Unexpected runtime blocker')
 match=re.match(rb'frame ([0-9a-f]+) ',state)
 need(match and int(match[1],16)==run['failureFrame']==123,'Observed frame differs')
 pos=0;trig=b'';units=b'';owners=None
 while pos+8<=len(chk):
  tag,size=struct.unpack_from('<4sI',chk,pos);pos+=8
  if size>len(chk)-pos:break
  chunk=chk[pos:pos+size]
  if tag==b'TRIG':trig+=chunk
  if tag==b'UNIT':units=chunk
  if tag==b'OWNR':owners=chunk
  pos+=size
 need(len(trig)==575*2400 and owners is not None and owners[0]==owners[7]==6,'Original authored human roles differ')
 placements=[];p8=collections.Counter()
 for offset in range(0,len(units),36):
  raw=units[offset:offset+36];unit=struct.unpack_from('<H',raw,8)[0];owner=raw[16]
  if owner==7:p8[unit]+=1
  if (owner,unit)in((0,87),(7,147)):
   x,y=struct.unpack_from('<HH',raw,4)
   placements.append(dict(record=offset//36,ownerZeroBased=owner,unit=unit,x=x,y=y,bytes=raw.hex()))
 need([(x['record'],x['ownerZeroBased'],x['unit'])for x in placements]==[(403,7,147),(682,0,87)],'Original objective placements differ')
 rows=[]
 for index,player,unit in [(22,0,87),(23,7,147),(24,None,None)]:
  record=trig[index*2400:(index+1)*2400]
  need(record[2372+17]==255 and all(v==0 for j,v in enumerate(record[2372:2400])if j!=17),'Expected All Players trigger owner')
  c=struct.unpack_from('<3IH4BH',record,0)
  if index!=24:need((c[1],c[2],c[3],c[4],c[5])==(player,0,unit,1,2),'Required objective condition differs')
  else:need(c[2]==2400 and c[5]==12,'Other timeout loss differs')
  acts=[struct.unpack_from('<6IH4BH',record,320+j*32)for j in range(4)]
  need([a[7]for a in acts]==[9,4,2,47]and acts[1][3]==5000,'Authored DisplayText/Wait/Defeat sequence differs')
  matches=[]
  for offset in range(0,len(live),2408):
   if live[offset+8:offset+2376]==record[:2368]:
    flags=struct.unpack_from('<I',live,offset+2376)[0];cursor=live[offset+2407]
    need((flags,cursor)==((9,64)if index==23 else(0,0)),'Unexpected executed loss trigger')
    matches.append(dict(address=f'0x{0x10000000+offset:08X}',flags=flags,cursor=cursor))
  need(len(matches)==2,'Expected active P1 and P7 copies of All Players trigger')
  rows.append(dict(originalTriggerZeroBased=index,conditionHex=record[:20].hex(),
                   actionsHex=record[320:320+128].hex(),ownersHex=record[2372:2400].hex(),
                   originalLiveConditionActionBytesIdentical=True,liveCopies=matches))
 result=dict(build=100,analysisVerified=True,mapCompatibilityPassed=False,
  inspectorSha256=sha(Path(__file__).read_bytes()),
  inputSha256={str(path.resolve()):sha(path.read_bytes()) for path in (args.map,args.chk,args.run,args.live_triggers,args.state,args.log)},
  observedScope='Tested default P1-only solo session; other human slots, including authored P8, were closed.',
  blanketSoloBanProven=False,alternateSoloRolesTested=False,
  sourceSha256=sha(archive),originalChkSha256=sha(chk),liveTriggersSha256=sha(live),
  runReceiptSha256=sha(args.run.read_bytes()),logSha256=sha(log),stateSha256=sha(state),
  observedFailureFrame=123,observedOriginalDefeatTrigger=23,waitMilliseconds=5000,
  placements=placements,objectiveTriggers=rows,
  p8PlacedUnitTypes={str(k):v for k,v in sorted(p8.items())},
  p8Scope='Initially six Civilians, one Observer, one Overmind With Shell, and one Start Location. Custom role gameplay was not assessed.',
  conclusion='The P8 objective loss trigger executed to completion in the tested P1-only session. The P1-objective and long-timeout loss triggers did not execute. Closing P8 also removes its authored script-controller role; this receipt records the failed tested profile, not an engine bypass or universal solo prohibition.')
 args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(result,indent=2)+'\n')
 print(json.dumps(dict(analysisVerified=True,mapCompatibilityPassed=False,observedDefeatTrigger=23,frame=123)))

if __name__=='__main__':main()
