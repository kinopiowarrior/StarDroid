#!/usr/bin/env python3
"""Verify real streamed core-file fingerprints and bounded optional diagnostics."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--json-jar', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT/'validation/core-data-diagnostics139.json')
    args = parser.parse_args()
    output = args.output.resolve()
    assert not output.is_relative_to(ROOT), 'Keep temporary fixtures outside release source'
    output.mkdir(parents=True, exist_ok=True)
    sources = [ROOT/'app/src/main/java/org/openbw/androidtest/CoreDataDiagnostics139.java',
               ROOT/'tests/CoreDataDiagnostics139Test.java', Path(__file__).resolve()]
    before = {str(p.relative_to(ROOT)): sha(p) for p in sources}
    classes = output/'classes'
    classes.mkdir(exist_ok=True)
    subprocess.run([args.java_home/'bin/javac','--release','8','-encoding','UTF-8',
                    '-cp',args.json_jar,'-d',classes,*sources[:2]],check=True)
    result=subprocess.run([args.java_home/'bin/java','-Xmx128m','-cp',
                           os.pathsep.join(map(str,[classes,args.json_jar])),
                           'org.openbw.androidtest.CoreDataDiagnostics139Test',output/'fixtures'],
                          text=True,capture_output=True)
    (output/'run.log').write_text(result.stdout+result.stderr)
    result.check_returncode()
    summary=json.loads(next(line[7:]for line in result.stdout.splitlines()if line.startswith('RESULT ')))
    assert summary['passed'] and before=={str(p.relative_to(ROOT)):sha(p)for p in sources}
    report={'passed':True,'build':139,'result':summary,'sourceSha256':before,
            'jsonJarSha256':sha(args.json_jar),'scope':'Streaming SHA-256 over synthetic real files, all seven changed-file combinations including same-size edits with restored timestamps, rejection of a concurrently modified64MiB file, optional manifest validation/canonicalization/defensive copying, missing or unreadable file names, full diagnostic output and bounded error sanitization. No radio or physical device testing.'}
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps(report,indent=2)+'\n')
    print(result.stdout,end='')

if __name__=='__main__':main()
