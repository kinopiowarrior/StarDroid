#!/usr/bin/env python3
"""Rerun the retained exact animation witnesses with explicit engine105 provenance."""
from pathlib import Path
import argparse,hashlib,json,subprocess,sys
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 root=Path(__file__).resolve().parents[1];retained=Path(__file__).with_name('inspect_iscript_reference100.py')
 subprocess.run([sys.executable,retained,'--reference',a.reference,'--output',a.output],check=True,stdout=subprocess.PIPE,text=True)
 result=json.loads(a.output.read_text());assert result['build']==100 and result['passed']
 result.update(build=105,testedBuild=105,retainedSuiteBuild=100,inspectorSha256=sha(__file__))
 result['sourceSha256']={str(p.relative_to(root)):sha(p)for p in [Path(__file__).resolve(),retained,retained.with_name('inspect_iscript_reference99.py')]}
 a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(build=105,testedBuild=105,passed=True,witnesses=len(result['witnesses']))))
if __name__=='__main__':main()
