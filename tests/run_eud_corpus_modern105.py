#!/usr/bin/env python3
"""Run the declared Modern timing subset through the same test105 corpus gate."""
from pathlib import Path
import json, subprocess, sys
ROOT=Path(__file__).resolve().parents[1]
INDICES=(0,3,10,15,19,21,22,23,24,25,26,27)
def main():
    manifest=json.loads((ROOT/'tests/eud_maps105_sources.json').read_text())
    if len(manifest)!=28:raise ValueError('Original manifest changed')
    command=[sys.executable,str(ROOT/'tests/run_eud_corpus105.py'),
      '--timing-profile','modern','--report',str(ROOT/'validation/eud-corpus-modern105.json'),
      '--docs',str(ROOT/'docs/EUD_CORPUS_RESULTS_MODERN105.md')]
    for index in INDICES:command.extend(['--only',manifest[index]['filename']])
    return subprocess.call(command+sys.argv[1:])
if __name__=='__main__':raise SystemExit(main())
