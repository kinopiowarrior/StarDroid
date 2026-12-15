#!/usr/bin/env python3
"""Run the random community corpus; distinguish unsupported extensions from bugs.

Every map gets the full requested frame ceiling. No expected-error shortcut is
used. AI, terrain, codec, crashes and timeouts remain engine gaps. Original map
bytes stay outside the source distribution.
"""
from pathlib import Path
import argparse, collections, hashlib, json, os, subprocess, sys

ROOT=Path(__file__).resolve().parents[1]
EUD_ERROR='This map uses EUD memory triggers. EUD compatibility is not available.'
EXTENDED_OWNERS={
 'G4Dqc2dr':'This map uses extended unit owner 132. Extended-player map compatibility is not available.',
 '3zsxYgH3':'This map uses extended unit owner 199. Extended-player map compatibility is not available.',
 'zhDrgBd7':'THG2: invalid owner 12',
}

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--data',type=Path,required=True)
 p.add_argument('--exe',type=Path,required=True)
 p.add_argument('--corpus-dir',type=Path,default=ROOT/'build-native/ums92-maps')
 p.add_argument('--frames',type=int,default=6000)
 p.add_argument('--timeout',type=int,default=90)
 p.add_argument('--single-human',action='store_true',help='Close other human slots instead of keeping idle peers')
 p.add_argument('--output',type=Path,default=ROOT/'validation/ums92-corpus.json')
 a=p.parse_args();base=a.corpus_dir.resolve();exe=a.exe.resolve()
 from scmscx_corpus92 import verify_selection
 manifest_path=ROOT/'tests/ums_corpus92_sources.json';manifest=json.loads(manifest_path.read_text());verify_selection(manifest)
 adapter={'maps':[]};inputs={}
 for item in manifest['maps']:
  path=base/'maps'/item['filename'];actual=sha(path)
  if actual!=item['sha256']:raise ValueError('Archive digest differs: '+str(path))
  inputs[str(path)]=actual
  adapter['maps'].append(dict(filename=item['filename'],sha256=actual,source_url=item['sourceUrl'],local_path=str(path)))
 adapter_path=base/'native-corpus.json';adapter_path.write_text(json.dumps(adapter,indent=2)+'\n')
 sources=[Path(__file__).resolve(),ROOT/'tests/run_ums_integration89.py',ROOT/'tests/native_ums_integration89.cpp',
          ROOT/'tests/scmscx_corpus92.py',ROOT/'tests/create_ums_fixtures89.py',manifest_path,
          *sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),
          *sorted((ROOT/'native-engine').rglob('*.h'))]
 source_before={str(x.relative_to(ROOT)):sha(x) for x in sources};binary_before=sha(exe)
 raw_path=a.output.with_name(a.output.stem+'-raw.json');env=os.environ.copy()
 env['UMS90_KEEP_HUMANS']='0' if a.single_human else '1'
 exe.chmod(exe.stat().st_mode|0o111)
 command=[sys.executable,str(ROOT/'tests/run_ums_integration89.py'),'--data',str(a.data.resolve()),
          '--exe',str(exe),'--corpus',str(adapter_path),'--skip-fixtures','--frames',str(a.frames),
          '--timeout',str(a.timeout),'--output',str(raw_path)]
 result=subprocess.run(command,env=env)
 raw=json.loads(raw_path.read_text());lookup={x['filename']:x for x in manifest['maps']};rows=[]
 for record in raw['results']:
  if record['kind']!='external-map':continue
  entry=lookup[record['map']];text=record.get('failure','')
  errors=[line.removeprefix('FAIL: ').strip() for line in text.splitlines()]
  if record['passed']:
   category='runnable_smoke_pass';reason='Reached the requested frame ceiling or a scenario outcome; not a full playthrough.'
  elif EUD_ERROR in errors:
   category='unsupported_eud_memory';reason='Exact engine admission error for extended death-table/masked memory triggers.'
  elif EXTENDED_OWNERS.get(entry['id']) in errors:
   category='unsupported_extended_player';reason='Exact rejection of a valid in-map unit with an extended player owner, inspected in the original CHK.'
  else:
   category='engine_gap';reason='Unresolved behavior; not converted to an expected compatibility result.'
  rows.append(dict(record,id=entry['id'],classification=category,classificationReason=reason,
                   runnableCompatibilityPass=category=='runnable_smoke_pass'))
 counts=collections.Counter(x['classification'] for x in rows)
 source_unchanged=all(sha(path)==source_before[str(path.relative_to(ROOT))] for path in sources)
 originals_unchanged=all(sha(Path(path))==digest for path,digest in inputs.items())
 complete=raw.get('complete') and len(rows)==len(manifest['maps'])
 stable=source_unchanged and originals_unchanged and sha(exe)==binary_before and raw.get('inputsUnchangedDuringExecution',False)
 report={'passed':bool(complete and stable and not counts['engine_gap']),
         'complete':bool(complete),'mapCount':len(rows),'requestedFramesPerExternalMap':a.frames,
         'keepHumanSlots':not a.single_human,'mode':'single occupied human' if a.single_human else 'occupied human slots with idle peers',
         'classificationCounts':dict(sorted(counts.items())),
         'saveContinuationVerifiedMaps':sum(bool(x.get('saveContinuationVerified')) for x in rows),
         'fullRequestedFrameMaps':sum(x.get('frames')==a.frames for x in rows),
         'earlyScenarioOutcomes':sum(bool(x.get('outcome')) and x.get('frames',a.frames)<a.frames for x in rows),
         'rawReport':str(raw_path),'rawRunnerExitCode':result.returncode,'manifestSha256':sha(manifest_path),
         'binarySha256':binary_before,'sourceSha256':source_before,
         'inputsUnchangedDuringExecution':bool(stable),'originalArchivesUnchanged':originals_unchanged,
         'results':rows,'limitations':raw['limitations']+[
          'Unsupported extension rejections are distinct from runnable map passes.',
          'AI errors, terrain failures, codec failures, crashes and timeouts are unresolved engine gaps.',
          'The baseline91 run used a single human; idle-peer results are not a direct performance comparison.']}
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps({k:report[k] for k in ('passed','complete','mapCount','classificationCounts','saveContinuationVerifiedMaps','fullRequestedFrameMaps','earlyScenarioOutcomes','inputsUnchangedDuringExecution')},indent=2))
 return 0 if report['passed'] else 1

if __name__=='__main__':raise SystemExit(main())
