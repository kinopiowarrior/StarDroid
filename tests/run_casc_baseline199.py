#!/usr/bin/env python3
"""Check the reported release's unchanged importer against supplied CASC data."""
from pathlib import Path
import argparse, hashlib, json, subprocess, zipfile
ROOT = Path(__file__).resolve().parents[1]
def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('installation',type=Path); p.add_argument('--baseline-source',type=Path,required=True)
    p.add_argument('--work',type=Path,required=True); a=p.parse_args()
    w=a.work.resolve();w.mkdir(parents=True,exist_ok=True)
    if any(w.iterdir()):raise SystemExit('--work must be empty')
    v=ROOT/'third_party/casclib'; config=json.loads((v/'BUILD.json').read_text())
    paths=[ROOT/'tests/run_casc_baseline199.py',ROOT/'tests/remastered_casc_import126.cpp',v/'BUILD.json']
    paths += [v/x for x in config['sources']]+list((v/'src').rglob('*.h'))
    bound={str(x.relative_to(ROOT)):sha(x) for x in paths}
    with zipfile.ZipFile(a.baseline_source) as z:
        for name in ('casc_import.cpp','casc_import.h'):
            matches=[n for n in z.namelist() if n.endswith('/native/remastered/'+name)];assert len(matches)==1
            (w/name).write_bytes(z.read(matches[0]))
    exe=w/'baseline-probe'
    cmd=['g++','-std=c++17','-O2','-I'+str(v/'src')]+['-D'+x for x in config['defines']]
    cmd += [str(v/x) for x in config['sources']]+[str(w/'casc_import.cpp'),str(ROOT/'tests/remastered_casc_import126.cpp'),'-lz','-o',str(exe)]
    subprocess.run(cmd,check=True)
    run=subprocess.run([str(exe),str(a.installation.resolve()),str(w/'output'),'1'],text=True,capture_output=True)
    assert run.returncode==3 and 'cancelled=1' in run.stdout and 'callbacks=3 ordered=1 error=' in run.stdout,(run.returncode,run.stdout,run.stderr)
    assert bound=={str(x.relative_to(ROOT)):sha(x) for x in paths},'Sources changed during test'
    result={'passed':True,'sourceSha256':bound,'baselineSourceZipSha256':sha(a.baseline_source),
        'baselineImporterSha256':sha(w/'casc_import.cpp'),'testBinarySha256':sha(exe),
        'installationBuildInfoSha256':sha(a.installation/'.build.info'),
        'exitCode':run.returncode,'output':run.stdout.strip(),
        'meaning':'The exact released baseline completed namespace selection and read its first payload without a conflicting-path failure. Intentional cancellation prevented a redundant full copy.',
        'limits':['This supplied official installation is not the reporter archive; it cannot prove the cause of that report.','No physical Android import was run.']}
    (ROOT/'validation/casc-baseline199.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({k:result[k] for k in ('passed','baselineImporterSha256','output')},indent=2))
if __name__=='__main__':main()
