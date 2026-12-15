#!/usr/bin/env python3
"""Retain verified retail pause/skip/scroll witnesses for live EUD integration."""
from pathlib import Path
import argparse,hashlib,json,subprocess,sys,tempfile
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--exe',required=True,type=Path);p.add_argument('--output',type=Path,default=ROOT/'validation/ums-presentation-reference112.json');a=p.parse_args()
with tempfile.TemporaryDirectory() as d:
 receipts=[]
 for name in ('center','cinematic'):
  out=Path(d)/(name+'.json');subprocess.run([sys.executable,str(ROOT/('tests/inspect_ums_'+name+'_reference111.py')),'--exe',str(a.exe),'--output',str(out)],check=True);receipts.append(json.loads(out.read_text()))
 sources=[Path(__file__),ROOT/'tests/inspect_ums_center_reference111.py',ROOT/'tests/inspect_ums_cinematic_reference111.py',ROOT/'patches/native-ums-presentation112.patch']
 report=dict(build=112,passed=all(r['passed']for r in receipts),executableExecuted=False,executableSha256=receipts[0]['executableSha256'],sourceSha256={str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest()for p in sources},references=receipts,scope='Classic single-player Center View and cinematic Escape contracts applied to live EUD nodes. Port intentionally retains deterministic42ms timing and the retail expansion-campaign skip restriction.')
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
