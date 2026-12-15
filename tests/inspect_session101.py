#!/usr/bin/env python3
"""Rerun exact100 static witnesses with explicit current101 provenance."""
from pathlib import Path
import argparse,hashlib,json,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['reference', 'bwgame-reference', 'storm-header', 'storm-definition', 'output']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--bounce-chk',type=Path)
 a=p.parse_args();retained=Path(__file__).with_name('inspect_session100.py');command=[sys.executable,str(retained)]
 inputs={}
 for key,value in vars(a).items():
  if value is None:continue
  command.extend(['--'+key.replace('_','-'),str(value)])
  if key!='output':inputs[str(value.resolve())]=sha(value)
 subprocess.run(command,check=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
 result=json.loads(a.output.read_text());assert result['build']==100 and result['passed']
 result.update(build=101,retainedSuiteBuild=100,retainedInspectorSha256=result['inspectorSha256'],inspectorSha256=sha(__file__))
 tracked=[Path(__file__).resolve(),retained]
 tracked.append(Path(__file__).with_name('inspect_eud_data99.py'))
 result['sourceSha256']={str(path.relative_to(ROOT)):sha(path)for path in tracked}
 result['inputSha256']=inputs
 assert all(sha(path)==digest for path,digest in inputs.items())
 a.output.write_text(json.dumps(result,indent=2)+'\n')
 print(json.dumps(dict(build=101,passed=True,witnesses=len(result.get('witnesses',result.get('instructionWitnesses',[]))))))
if __name__=='__main__':main()
