#!/usr/bin/env python3
"""Execute an independent short-caption corpus against a sealed i18n production build."""
from pathlib import Path
import argparse,hashlib,json,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    parser=argparse.ArgumentParser();parser.add_argument('--i18n-output',type=Path,required=True)
    args=parser.parse_args();receipt=ROOT/'validation/normal-i18n192.json';receipt_sha=sha(receipt);owner=json.loads(receipt.read_text())
    assert owner['passed']
    for name,digest in owner['sourceSha256'].items():assert sha(ROOT/name)==digest,'Stale production source: '+name
    for name,digest in owner['executableSha256'].items():assert sha(args.i18n_output/name)==digest,'Stale executable: '+name
    source=ROOT/'tests/ReviewLocale192.java';out=ROOT/'build-native/review-locale192';out.mkdir(parents=True,exist_ok=True)
    before={**owner['sourceSha256'],str(source.relative_to(ROOT)):sha(source),str(Path(__file__).relative_to(ROOT)):sha(Path(__file__))}
    classpath=str(args.i18n_output/'classes')+':'+str(ROOT/'build-native/json-20240303.jar')
    java=ROOT/'.tools/jdk-17.0.21+9/bin'
    subprocess.run([str(java/'javac'),'--release','8','-encoding','UTF-8','-cp',classpath,'-d',str(out/'classes'),str(source)],check=True)
    result=subprocess.run([str(java/'java'),'-ea','-cp',str(out/'classes')+':'+classpath,'org.openbw.androidtest.ReviewLocale192'],text=True,capture_output=True,check=True)
    print(result.stdout,end='')
    assert before=={name:sha(ROOT/name) for name in before},'Source changed during review probe'
    assert receipt_sha==sha(receipt),'Owner gate changed during review probe'
    report={'passed':True,'sourceSha256':before,'ownerReceiptSha256':receipt_sha,'result':json.loads(result.stdout),'limits':['Independent synthetic Russian short-caption corpus uses the production decoding classes from the source-bound i18n gate. It is not an original Russian archive or Android font/device test.']}
    (ROOT/'validation/review-locale192.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
