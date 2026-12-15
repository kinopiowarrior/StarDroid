#!/usr/bin/env python3
"""Diagnose genuine160 natural saves on immutable reconstructed160 production.

Read-only cases observe state. Separate one-time unpaid-supply cancellation
experiments test causality; they are not natural matches or final161 validation.
"""
from pathlib import Path
import argparse, hashlib, json, os, shlex, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
BASELINE_SHA='f73caaffb94970bb30df3eff83907e95767b432407c60c9c9846dceff885ccc0'
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def verify(values):
 for name,digest in values.items():
  if sha(name)!=digest:raise RuntimeError('Changed bound input: '+name)
def run(label,command,out,timeout=1800):
 command=list(map(str,command));log=out/(label+'.log');started=time.monotonic()
 with log.open('w')as stream:process=subprocess.run(command,cwd=ROOT,stdout=stream,stderr=subprocess.STDOUT,timeout=timeout)
 output=log.read_text(errors='replace');step=dict(label=label,command=command,exitCode=process.returncode,seconds=round(time.monotonic()-started,3),log=str(log),logSha256=sha(log))
 print(label,process.returncode,flush=True);return output,step
def main():
 parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--data',type=Path,required=True)
 parser.add_argument('--baseline-archive',type=Path,default=ROOT.parent/'baseline160/StarDroid-1.8.18-source.zip');args=parser.parse_args()
 out=ROOT/'build-native/ai161';receipt_path=out/'baseline-compiled161.json';receipt=json.loads(receipt_path.read_text());tree=Path(receipt['sourceRoot']).resolve();archive=args.baseline_archive.resolve()
 if not receipt['baseline']or receipt['baselineArchiveSha256']!=BASELINE_SHA or sha(archive)!=BASELINE_SHA:raise RuntimeError('Diagnosis requires the exact delivered160 source archive')
 if tree==ROOT or not tree.is_relative_to(out.resolve()):raise RuntimeError('Diagnosis must use an isolated reconstructed baseline tree')
 verify(receipt['dependenciesSha256']);verify(receipt['preprocessedSha256'])
 source_files=[ROOT/'tests/native_ai_diagnose161.cpp',Path(__file__).resolve()];source={str(p):sha(p)for p in source_files}
 inputs={str(receipt_path):sha(receipt_path),str(archive):sha(archive)};data=args.data.resolve();inputs.update({str(data/n):sha(data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')})
 # Relative includes must resolve through the baseline integration harness.
 # Copy only this diagnostic test; never mutate baseline production files.
 unit=tree/'tests/native_ai_diagnose161.cpp';unit.write_bytes(source_files[0].read_bytes());flags=receipt['flags']
 compiler=os.environ.get('CXX',str(ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++'))
 compiler_version=subprocess.check_output([compiler,'--version'],text=True).splitlines()[0]
 if compiler_version!=receipt['compiler']:raise RuntimeError('Diagnostic compiler differs from baseline compiler')
 steps=[]
 def checked(label,command):
  output,step=run(label,command,out);steps.append(step)
  if step['exitCode']:raise RuntimeError(output[-6000:])
  return output
 deps=checked('diagnose161-deps',[compiler,*flags,'-MM',unit]);dependencies={}
 for line in deps.replace('\\\n',' ').splitlines():
  for token in shlex.split(line.partition(':')[2]):
   path=Path(token);path=path.resolve()if path.is_absolute()else(ROOT/path).resolve()
   if not path.is_relative_to(tree):raise RuntimeError('Diagnostic include escaped baseline production: '+str(path))
   dependencies[str(path)]=sha(path)
 translated=out/'diagnose-baseline161.ii';checked('diagnose161-preprocess',[compiler,*flags,'-E',unit,'-o',translated]);backend=out/'baseline1.ii'
 if str(backend)not in receipt['preprocessedSha256']:raise RuntimeError('Missing bound baseline backend translation')
 smacker=out/'diagnose-baseline161-smacker.o';checked('diagnose161-smacker',['gcc','-O2','-c',tree/'vendor/libsmacker/smacker.c','-o',smacker]);artifacts={str(p):sha(p)for p in (translated,backend,smacker)}
 exe=out/'diagnose161';checked('diagnose161-compile',['flock','/tmp/stardroid-compile161.lock',compiler,'-std=c++17','-O1','-g0','-pthread',translated,backend,smacker,'-o',exe]);verify(dependencies);verify(source);verify(artifacts)
 cases=[('funded-terran',out/'maps/duel161-across.scx',1,2,0,out/'baseline-across-1-2-0-3.sav'),('funded-protoss',out/'maps/duel161-near.scx',2,1,0,out/'baseline-near-2-1-0-3.sav'),('weave-blockers',ROOT/'app/src/main/assets/native/weave.scx',0,1,1,out/'baseline-weave-0-1.sav')];results=[]
 for label,mapfile,first,second,expansion,save in cases:
  inputs.update({str(p):sha(p)for p in (mapfile,save)})
  if int.from_bytes(save.read_bytes()[8:16],'little')!=24:raise RuntimeError('Diagnosis requires a genuine160 schema24 snapshot')
  output,step=run('diagnose161-'+label,[exe,data,mapfile,first,second,expansion,3,save],out)
  results.append(dict(label=label,passed=step['exitCode']==0,readOnly=True,step=step,output=output))
 for label,mapfile,first,second,expansion,save in cases[:2]:
  label=label.replace('funded-','release-');output,step=run('diagnose161-'+label,[exe,data,mapfile,first,second,expansion,3,save,'release'],out)
  results.append(dict(label=label,passed=step['exitCode']==0,readOnly=False,intervention='One-time cancellation of unpaid owner0 supply reservations; no resources/health/map changes; not counted as a natural match',step=step,output=output))
 verify(source);verify(inputs);verify(dependencies);verify(artifacts);verify(receipt['dependenciesSha256']);verify(receipt['preprocessedSha256'])
 # Historical sourceSha256 lists the survey harness as it existed when160 was
 # compiled. Current-worktree copies can change legitimately; production is
 # bound by baseline-root dependencies/translations and the full hashed receipt.
 production={key:receipt[key]for key in ('sourceRoot','baseline','baselineArchiveSha256','dependenciesSha256','preprocessedSha256','compiler','flags')}
 report=dict(build=161,diagnosisEngine=160,passed=all(r['passed']for r in results),scope='Genuine160 natural snapshots observed on reconstructed160 production; separate one-time supply cancellation experiments establish causality, not final161 policy validation.',results=results,inputsSha256=inputs,sourceSha256=source,compiledProduction=production,dependenciesSha256=dependencies,compiledArtifactsSha256=artifacts,steps=steps,executableSha256=sha(exe),compiler=compiler_version,flags=flags)
 destination=out/'diagnostics161.json';temporary=destination.with_suffix('.tmp');temporary.write_text(json.dumps(report,indent=2)+'\n');temporary.replace(destination)
 print(json.dumps(dict(passed=report['passed'],engine=160,cases=len(results))))
 if not report['passed']:raise SystemExit(1)
if __name__=='__main__':main()
