#!/usr/bin/env python3
"""Check imported retail ranks, prioritized status labels and neutral target rings."""
from pathlib import Path
import argparse,hashlib,json,os,shlex,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--report',type=Path,default=ROOT/'validation/unit-status136.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    cxx=os.environ.get('CXX','g++')
    flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
           *['-I'+str(ROOT/'native-engine'/x) for x in ('','ui','web')]]
    units=[ROOT/'tests/native_unit_status136.cpp',ROOT/'native/generated/wasm_backend.cpp']
    tracked={Path(__file__).resolve(),ROOT/'patches/native-unit-status136.patch'}
    for cmd in ([cxx,*flags,'-MM','-MT','deps',*units],['gcc','-MM',ROOT/'vendor/libsmacker/smacker.c']):
        raw=subprocess.check_output(list(map(str,cmd)),cwd=ROOT,text=True)
        for line in raw.replace('\\\n',' ').splitlines():
            for name in shlex.split(line.partition(':')[2]):
                f=(ROOT/name).resolve()
                if f.is_relative_to(ROOT):tracked.add(f)
    binding=lambda:{str(f.relative_to(ROOT)):sha(f) for f in sorted(tracked)}
    before=binding();inputs={name:sha(a.data/name) for name in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq','StarCraft.mpq']}
    steps=[]
    def run(name,cmd):
        start=time.monotonic();r=subprocess.run(list(map(str,cmd)),cwd=ROOT,capture_output=True,text=True,timeout=1200)
        (out/(name+'.log')).write_text(r.stdout+r.stderr)
        if r.returncode:raise RuntimeError(name+' failed:\n'+(r.stdout+r.stderr)[-5000:])
        steps.append({'name':name,'seconds':round(time.monotonic()-start,3)})
        return r.stdout
    run('compile-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
    binary=out/'unit-status136'
    run('compile-native',[cxx,*flags,*units,out/'smacker.o','-o',binary])
    output=run('actual-imported-data',[binary,a.data.resolve()])
    result=json.loads(next(s[7:] for s in output.splitlines() if s.startswith('RESULT ')))
    assert binding()==before,'Sources changed during native validation; rerun on final source'
    assert inputs=={name:sha(a.data/name) for name in inputs},'Input data changed'
    a.report.parent.mkdir(parents=True,exist_ok=True)
    a.report.write_text(json.dumps({'passed':True,'build':136,'result':result,'sourceSha256':before,
        'inputSha256':inputs,'binarySha256':sha(binary),'steps':steps,
        'importedRanks':[s[5:] for s in output.splitlines() if s.startswith('RANK ')],
        'reference':'https://github.com/BoomerangAide/GPTP/blob/master/GPTP/hooks/interface/status_display/advanced/status_base_text.cpp',
        'scope':'Real engine and player-supplied game data. All 106 unit types across nine kill counts; Terran and hero rank captions, explicit map rank increments, status priority/green parasite, independent kills, neutral/rescue/allied/hostile/own command and selection colors, dynamic alliances, fog observed-owner color. No physical Android claim.'},indent=2)+'\n')
    print(json.dumps(result));print(a.report)
if __name__=='__main__':main()
