#!/usr/bin/env python3
"""Verify and collect the actual retained-test receipts for release 159."""
from pathlib import Path
import hashlib,json
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    names=('ai-retained159.json','stars-retained159.json','cargo-retained159.json','progress-retained159.json')
    reports={}
    for name in names:
        path=ROOT/'validation'/name
        data=json.loads(path.read_text())
        assert data.get('passed') is True, name
        assert data.get('build',data.get('testedBuild'))==159, name
        reports[name]={'sha256':sha(path),'scope':data.get('scope','See individual receipt')}
    # Source checks include nested compiler dependencies, not just a suite label.
    from seal_release159 import check_source_bindings
    for name in names:
        check_source_bindings(json.loads((ROOT/'validation'/name).read_text()),name)
    report={'passed':True,'build':159,'reports':reports,
            'sourceSha256':{'scripts/summarize_retained159.py':sha(Path(__file__)),'scripts/seal_release159.py':sha(ROOT/'scripts/seal_release159.py')},
            'scope':'Aggregate of actual candidate reruns. Individual receipts retain source, fixture, execution and comparison evidence. Historical receipts are not relabelled as new tests.',
            'physicalAndroidTested':False}
    (ROOT/'validation/retained159.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'retainedSuites':len(reports)}))
if __name__=='__main__':main()
