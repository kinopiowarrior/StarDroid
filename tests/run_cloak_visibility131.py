#!/usr/bin/env python3
"""Check cloak ownership/detection boundaries using actual native UI predicates."""
import argparse, hashlib, json, subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--output',type=Path,default=ROOT/'build-native/cloak-visibility131')
    ap.add_argument('--report',type=Path,default=ROOT/'validation/cloak-visibility131.json')
    args=ap.parse_args();out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    paths=sorted((ROOT/'native-engine').rglob('*.h'))+[ROOT/'native/generated/wasm_backend.cpp',ROOT/'tests/native_cloak_visibility131.cpp',Path(__file__).resolve()]
    def binding():return {str(p.relative_to(ROOT)):sha(p) for p in paths}
    bound=binding();steps=[]
    commands=[['g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web','tests/native_cloak_visibility131.cpp','native/generated/wasm_backend.cpp','-o',str(out/'predicates')],[str(out/'predicates')]]
    result=None
    for command in commands:
        run=subprocess.run(command,cwd=ROOT,capture_output=True,text=True,timeout=180)
        steps.append({'command':command,'exitCode':run.returncode,'output':run.stdout+run.stderr})
        if run.returncode:raise RuntimeError(run.stdout+run.stderr)
        for line in run.stdout.splitlines():
            if line.startswith('RESULT '):result=json.loads(line[7:])
    if not result or not result['passed'] or bound!=binding():raise RuntimeError('Predicate gate or source binding failed')
    report={'passed':True,'sourceSha256':bound,'result':result,'steps':steps,'scope':'Asset-free unit state exercises production player/fog/detection/HUD predicates. Real native renderer and input are covered separately. This matrix checks existing selection boundaries; it does not by itself demonstrate a previous box-selection failure.'}
    args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':True,'report':str(args.report),'result':result}))
if __name__=='__main__':main()
