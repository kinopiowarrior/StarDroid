#!/usr/bin/env python3
"""Conservative reachable instruction inventory of all caller-owned stock AI entries.
Follows branch outcomes, calls, spawned threads and expansion blocks. Opcode
presence is decoding coverage, not a claim of original AI behavior or playthrough.
"""
from pathlib import Path
import argparse,collections,hashlib,json,re,struct
from audit_ai95 import SHAPES,NAMES
ROOT=Path(__file__).resolve().parents[1]
def audit(directory,engine):
 dispatch=(engine/'web/campaign_ai.h').read_text().split('void ai_run(',1)[1].split('bool ai_idle(',1)[0]
 supported={int(x) for x in re.findall(r'case (\d+):',dispatch)}
 usage=collections.defaultdict(set);results=[];inputs={}
 for filename,stride in [('aiscript.bin',16),('bwscript.bin',8)]:
  data=(directory/filename).read_bytes();inputs[str((directory/filename).resolve())]=hashlib.sha256(data).hexdigest();end=struct.unpack_from('<I',data)[0]
  if not 4<=end<len(data):raise ValueError('Invalid stock script index')
  for offset in range(end,len(data)-stride+1,stride):
   name=data[offset:offset+4].decode('latin1');entry=struct.unpack_from('<I',data,offset+4)[0]
   if not any(data[offset:offset+4]):break
   if not entry:continue
   seen={};pending=[entry];errors=[]
   while pending:
    at=pending.pop()
    if at in seen:continue
    if not 4<=at<end:errors.append(['invalid address',at]);continue
    op=data[at];pc=at+1
    if op>=113:errors.append(['invalid opcode',at,op]);continue
    targets=[]
    try:
     for shape in SHAPES[op]:
      size=data.index(0,pc,end)-pc+1 if shape=='S' else 2 if shape=='A' else int(shape)
      if pc+size>end:raise ValueError('argument exceeds script data')
      if shape=='A':targets.append(int.from_bytes(data[pc:pc+size],'little'))
      pc+=size
    except(ValueError,IndexError) as e:errors.append([str(e),at,op]);continue
    seen[at]=op;pending.extend(targets)
    # kill_thread marks threads; it does not end its current interpreter run.
    if op not in (0,36,37,40,57,65):pending.append(pc)
   ops=sorted(set(seen.values()))
   for op in ops:usage[op].add(name)
   results.append(dict(script=name,file=filename,entry=entry,instructions=len(seen),opcodes=ops,
    unsupported=[NAMES[op] for op in ops if op not in supported],errors=errors))
 missing=[dict(opcode=op,name=NAMES[op],reachableScripts=sorted(usage[op])) for op in range(113) if op not in supported]
 sourceSha256={name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest() for name in ('tests/audit_stock_ai112.py','tests/audit_ai95.py','native-engine/web/campaign_requests112.h','native-engine/web/campaign_regions112.h')}
 sourceSha256[str((engine/'web/campaign_ai.h').resolve().relative_to(ROOT))]=hashlib.sha256((engine/'web/campaign_ai.h').read_bytes()).hexdigest()
 return dict(build=112,sourceSha256=sourceSha256,passed=bool(results) and all(not r['errors'] and not r['unsupported'] for r in results),
  scope='Static reachable-opcode inventory only; no claim of behavioral parity or complete map progression.',
  inputSha256=inputs,scriptsAudited=len(results),handledOpcodeCount=len(supported),stockOpcodeCoverageComplete=all(not r['unsupported'] for r in results),
  unsupportedOpcodes=missing,scripts=results)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--scripts',type=Path,required=True);p.add_argument('--engine',type=Path,default=ROOT/'native-engine');p.add_argument('--output',type=Path,default=ROOT/'validation/stock-ai-audit112.json');a=p.parse_args()
 result=audit(a.scripts,a.engine);a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n')
 print(json.dumps({k:v for k,v in result.items() if k!='scripts'},indent=2));raise SystemExit(not result['passed'])
if __name__=='__main__':main()
