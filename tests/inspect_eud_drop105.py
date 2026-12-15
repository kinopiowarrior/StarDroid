#!/usr/bin/env python3
"""Check exact retail drop-window consumers without executing the reference PE."""
from pathlib import Path
import argparse,hashlib,json
from inspect_eud_data99 import Image,EXE_SHA,need
from inspect_eud_sniper104 import WITNESSES

def main():
 p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);a=p.parse_args()
 raw=a.exe.read_bytes();need(hashlib.sha256(raw).hexdigest()==EXE_SHA,'Reference executable changed');im=Image(raw)
 witnesses=WITNESSES+[
  (0x4a2f89,'8b0d80cc590085c9740749890d80cc5900','One-second callback decrements remaining countdown to zero'),
  (0x4a3105,'680600004056e898d0f6ff','Drop waiting player through provider with reason six')]
 for address,pattern,meaning in witnesses:need(im.bytes(address,len(bytes.fromhex(pattern)))==bytes.fromhex(pattern),'Changed instruction witness '+hex(address))
 print('RESULT '+json.dumps(dict(passed=True,testedBuild=105,executed=False,executableSha256=EXE_SHA,witnesses=[dict(address=hex(a),bytes=p,meaning=m)for a,p,m in witnesses])))
if __name__=='__main__':main()
