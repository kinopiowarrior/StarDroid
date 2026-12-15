#!/usr/bin/env python3
"""Rerun retained static witnesses with explicit current102 provenance.

Historical inspector labels and limitations stay intact in child receipts.
Their field-layout/instruction evidence is retained; new102 native suites and
reference receipts establish the expanded runtime behavior.
"""
from pathlib import Path
import argparse,datetime,hashlib,json,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def jobs(base,reference):
 return [
 ('iscript-reference101','inspect_iscript_reference101.py',['--reference',reference],'--output'),
 ('eud-vision-reference101','inspect_vision_reference101.py',['--reference',reference],'--output'),
 ('eud-staging-reference101','inspect_eud_staging101.py',['--reference',reference],'--output'),
 ('eud-replay-reference101','inspect_replay_controls100.py',['--build','101','--reference',reference],'--output'),
 ('eud-session-reference101','inspect_session101.py',['--reference',reference,'--bwgame-reference',base/'work/maps99/BWGame-reference99.h','--storm-header',base/'work/vision100/session-references/storm.h','--storm-definition',base/'work/vision100/session-references/storm.def','--bounce-chk',base/'work/maps100/yzq5jHGx-EUD Bounce Ball II 0.8.scx.native.chk'],'--output'),
 ('eud-chat-reference101','inspect_chat_reference101.py',['--reference',reference,'--map-chk',base/'work/maps100/ztB9HHDf-336 Bound 1.01.scx.native.chk'],'--output'),
 ('eud-archive-list-reference101','inspect_archive_list101.py',['--references',base/'work/callbacks101/references','--chk',base/'work/maps100/yzq5jHGx-EUD Bounce Ball II 0.8.scx.native.chk','--arena',base/'work/maps100/development-probes3/yzq5jHGx-EUD Bounce Ball II 0.8-triggers.bin'],'--report'),
 ('eud-repulse-reference101','inspect_repulse101.py',['--reference',reference,'--references',base/'work/callbacks101/references'],'--report'),
 ('unit-lifecycle-reference101','inspect_unit_lifecycle101.py',['--reference',reference,'--references-dir',base/'work/iscript101/references'],'--output'),
 ('eud-minimap-reference101','inspect_eud_minimap101.py',['--exe',reference],'--report'),
 ('eud-orders-reference101','inspect_orders_reference101.py',['--reference',reference,'--targeting-reference',base/'work/vision101/Orders.dat-UseWeaponTargetting.md','--queue-reference',base/'work/vision101/Orders.dat-CanBeQueued.md'],'--output')]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--base',type=Path,required=True);p.add_argument('--reference',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'validation/retained-references102');p.add_argument('--report',type=Path,default=ROOT/'validation/retained-references102.json');a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
 freeze_path=a.base/'work/freeze102.json';freeze=json.loads(freeze_path.read_text());before={name:sha(ROOT/name)for name in freeze['sources']};assert before==freeze['sources']
 results=[]
 for name,inspector,arguments,flag in jobs(a.base.resolve(),a.reference.resolve()):
  target=a.output/(name+'.json');command=list(map(str,[sys.executable,ROOT/'tests'/inspector,*arguments,flag,target]));r=subprocess.run(command,cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=60)
  log=a.output/(name+'.log');log.write_text(r.stdout)
  if r.returncode:raise RuntimeError(name+': '+r.stdout[-3000:])
  child=json.loads(target.read_text());assert child['passed'] is True
  results.append(dict(name=name,command=command,passed=True,retainedInspectorBuild=child.get('build'),receipt=target.relative_to(ROOT).as_posix(),receiptSha256=sha(target),log=log.relative_to(ROOT).as_posix(),logSha256=sha(log)))
 assert before=={name:sha(ROOT/name)for name in freeze['sources']},'Production changed during static verification'
 report=dict(build=102,passed=True,staticOnly=True,referenceExecutableRun=False,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),freezeSha256=sha(freeze_path),sourceSha256={**before,'tests/run_retained_references102.py':sha(__file__)},results=results,limits=['Historical child labels/limits describe the retained inspector scope, not a claim that all102 runtime limits are unchanged.','New102 unit/presentation/repulsion and MPQ receipts establish their expanded behavior.','The reference PE is inspected as data; never executed.'])
 a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':True,'retainedInspectors':len(results)}))
if __name__=='__main__':main()
