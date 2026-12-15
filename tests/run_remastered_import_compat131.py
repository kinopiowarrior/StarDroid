#!/usr/bin/env python3
"""Prove retained import coverage and rerun the pack validator, without re-extraction."""
import argparse, hashlib, json, subprocess, zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
BASE_SHA='673d746b6cd87d5460c6bc207206492efa853977e3544bc8392d0be8be3af96c'
HISTORICAL='validation/remastered-rar-live130.json'
PREFIX='StarDroid-1.6.4/'

def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda:f.read(1<<20),b''):h.update(block)
    return h.hexdigest()

def need(value, why):
    if not value:raise RuntimeError(why)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-source',type=Path,required=True)
    p.add_argument('--pack',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--report',type=Path,default=ROOT/'validation/remastered-import-compat131.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    need(sha(a.baseline_source)==BASE_SHA,'Wrong delivered source baseline')
    old_bytes=(ROOT/HISTORICAL).read_bytes();old=json.loads(old_bytes)
    need(old['passed'],'Historical import test did not pass')
    with zipfile.ZipFile(a.baseline_source) as z:
        need(z.read(PREFIX+HISTORICAL)==old_bytes,'Historical receipt was edited')
        for name,digest in old['sourceSha256'].items():
            need(hashlib.sha256(z.read(PREFIX+name)).hexdigest()==digest,'Historical source provenance mismatch: '+name)
    before={name:sha(ROOT/name) for name in old['sourceSha256']}
    changed={name for name,digest in old['sourceSha256'].items() if before[name]!=digest}
    allowed_unused={'native/remastered/compositor.h','native/remastered/terrain.h'}
    need(changed and changed.issubset(allowed_unused),'Unexpected change to retained import inputs: '+str(sorted(changed)))
    binary=out/'validate-pack';dep=out/'validator.d'
    command=['g++','-std=c++17','-O2','-MMD','-MF',str(dep),'tests/remastered_pack_validate128.cpp','-o',str(binary)]
    compiled=subprocess.run(command,cwd=ROOT,capture_output=True,text=True,timeout=120)
    need(compiled.returncode==0,compiled.stdout+compiled.stderr)
    tokens=dep.read_text().replace('\\\n',' ').split(':',1)[1].split()
    dependencies=sorted({str((ROOT/token).resolve().relative_to(ROOT)) for token in tokens})
    need(changed.isdisjoint(dependencies),'Changed header is a compiled validator dependency')
    need('native/remastered/runtime.h' in dependencies,'Incomplete validator dependency output')
    pack_count=sum(1 for f in a.pack.rglob('*') if f.is_file())
    need(pack_count==4237,'Unexpected imported generation file count')
    executed=subprocess.run([str(binary),str(a.pack.resolve())],capture_output=True,text=True,timeout=120)
    need(executed.returncode==0 and executed.stdout.strip()=='999','Current imported pack validator failed: '+executed.stdout+executed.stderr)
    need(before=={name:sha(ROOT/name) for name in before},'Import input changed during verification')
    current={name:before[name] for name in before if name not in changed}
    for path in [Path(__file__).resolve(),ROOT/HISTORICAL]:current[str(path.relative_to(ROOT))]=sha(path)
    report={'passed':True,'sourceSha256':current,
      'historicalEvidence':{'report':HISTORICAL,'sha256':hashlib.sha256(old_bytes).hexdigest(),
        'deliveredSourceArchiveSha256':BASE_SHA,'fullImportRerun':False,
        'unchangedBoundInputCount':len(before)-len(changed),
        'excludedUnusedGlobInputs':[{'path':name,'historicalSha256':old['sourceSha256'][name],
          'currentSha256':before[name],'reason':'The old runner globbed every remastered header; the compiler dependency output proves this presentation header is not used by its pack validator.'} for name in sorted(changed)]},
      'currentValidator':{'passed':True,'spriteTypes':999,'generationFiles':pack_count,'compilerDependencies':dependencies,
        'compilerDependencySha256':{name:sha(ROOT/name) for name in dependencies},
        'compilerCommand':command,'compilerVersion':subprocess.check_output(['g++','--version'],text=True).splitlines()[0],
        'binarySha256':sha(binary),'result':executed.stdout.strip()},
      'scope':'Current import Java, archive decoder, CASC extractor, and all actually compiled pack-validation sources match the exact delivered1.6.4 successful54-part import receipt. The current native validator is rebuilt and run on the existing4237-file imported generation. The full RAR/CASC extraction is not repeated.',
      'limits':['The historical receipt retains its original data hashes and host-only scope. This is source-equivalence and validator evidence, not a new full import, Android picker test or import-performance measurement.']}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'report':str(a.report),'unchangedInputs':len(current),'validatorDependencies':len(dependencies),'spriteTypes':999,'fullImportRerun':False}))

if __name__=='__main__':main()
