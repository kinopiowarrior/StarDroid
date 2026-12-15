#!/usr/bin/env python3
"""Compare delivered and published1.9.1 archives before using the delivered baseline."""
from pathlib import Path
import argparse,hashlib,json,zipfile
ROOT=Path(__file__).resolve().parents[1]
DELIVERED='14071a70dde3db5a972ee90dec846dd4646a38e91dbe341ba3327b56a3758d80'
PUBLISHED='d72dfd57aa4816edb7a1fbea5ba5b2037b87cc5ac2d0862515a9e4aa87bc05de'
APK='961b5804f4a4ac60ae2e5fc1e3d678f776244e8622c7f7c3aa62f40a9697ba2f'
ALLOWED={'BUILD-1.9.1.txt','NATIVE-BUILD.json','README.md','VALIDATION.md','docs/CHANGES-1.9.1.md','scripts/seal_release191.py'}
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def inventory(p):
 with zipfile.ZipFile(p)as z:
  assert z.testzip()is None and len(z.namelist())==len(set(z.namelist()))
  assert all(n.startswith('StarDroid-1.9.1/')and'..'not in Path(n).parts for n in z.namelist())
  d=json.loads(z.read('StarDroid-1.9.1/NATIVE-BUILD.json'));assert d['apk']['apkSha256']==APK
  return {n.removeprefix('StarDroid-1.9.1/'):hashlib.sha256(z.read(n)).hexdigest()for n in z.namelist()if not n.endswith('/')}
def main():
 p=argparse.ArgumentParser();p.add_argument('--delivered-source',type=Path,required=True);p.add_argument('--published-source',type=Path,required=True);a=p.parse_args()
 assert sha(a.delivered_source)==DELIVERED and sha(a.published_source)==PUBLISHED
 first,second=inventory(a.delivered_source),inventory(a.published_source);assert set(first)==set(second)
 changed=[n for n in sorted(first)if first[n]!=second[n]];assert set(changed)==ALLOWED
 production={n:h for n,h in first.items()if n.startswith(('app/','native/','native-libs/','vendor/','third_party/','patches/'))}
 assert all(second[n]==h for n,h in production.items())
 d=dict(passed=True,sourceSha256={'scripts/verify_normal_baseline192.py':sha(Path(__file__))},deliveredSourceSha256=DELIVERED,publishedSourceSha256=PUBLISHED,
  publishedApkSha256=APK,changedMetadataFiles={n:{'delivered':first[n],'published':second[n]}for n in changed},productionInventory=production,
  scope='All Java/resources/assets/native/library/vendor/patch files are identical between delivered and published1.9.1 source archives. Differences are limited to six packaging/documentation files.')
 (ROOT/'validation/normal-baseline192.json').write_text(json.dumps(d,indent=2)+'\n');print(json.dumps({'passed':True,'sameProductionFiles':len(production),'metadataDifferences':changed}))
if __name__=='__main__':main()
