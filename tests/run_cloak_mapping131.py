#!/usr/bin/env python3
"""Exercise exact production cloak options against independent opacity equations."""
import argparse, hashlib, json, os, subprocess, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--report',type=Path,default=ROOT/'validation/cloak-mapping131.json')
    a=ap.parse_args();ui=(ROOT/'native-engine/ui/ui.h').read_text()
    start=ui.index('        hd2::DrawOptions options;',ui.index('bool draw_hd2_image('))
    end=ui.index('        else if (image->modifier == 9',start)
    fragment=ui[start:end]
    tracked=[ROOT/'native-engine/ui/ui.h',ROOT/'patches/native-hd2-presentation131.patch',ROOT/'tests/native_cloak_mapping131.cpp.in',Path(__file__).resolve()]
    tracked.extend(ROOT/'native/remastered'/n for n in ['compositor.h','runtime.h','lighting.h','assets.h','geometry.h','catalog.h'])
    def binding():return {str(p.relative_to(ROOT)):sha(p) for p in tracked}
    bound=binding()
    with tempfile.TemporaryDirectory(prefix='cloak-mapping131-') as name:
        out=Path(name);cpp=out/'mapping.cpp';cpp.write_text((ROOT/'tests/native_cloak_mapping131.cpp.in').read_text().replace('/* OPTIONS */',fragment))
        command=[os.environ.get('CXX','g++'),'-std=c++17','-O2','-g0','-pthread','-I'+str(ROOT/'native/remastered'),str(cpp),'-o',str(out/'mapping')]
        subprocess.run(command,check=True)
        test=subprocess.run([str(out/'mapping')],capture_output=True,text=True,check=True)
        result=json.loads(next(x[7:] for x in test.stdout.splitlines() if x.startswith('RESULT ')));print(test.stdout,end='')
    if bound!=binding():raise RuntimeError('Sources changed during validation')
    report={**result,'sourceSha256':bound,'productionMappingSha256':hashlib.sha256(fragment.encode()).hexdigest(),'scope':'The exact production modifier/options prefix is compiled in an image-field adapter and rendered by the real DetailPlane. A separate arithmetic oracle checks transparency and team tint. Real unit visibility, simulation and input are covered by the full native cloak fixture.'}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
