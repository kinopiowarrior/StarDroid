#!/usr/bin/env python3
"""Verify real campaign neutral taps and authored UMS alliance transitions."""
import argparse, hashlib, json, os, shlex, struct, subprocess, time
from pathlib import Path
import create_ums_fixtures89 as fixture

ROOT=Path(__file__).resolve().parents[1]
def sha(path):
    h=hashlib.sha256()
    with Path(path).open('rb') as f:
        for block in iter(lambda:f.read(4<<20),b''):h.update(block)
    return h.hexdigest()

def create_map(path):
    data=fixture.scenario('settings');sections={};at=0
    while at<len(data):
        name,n=struct.unpack_from('<4sI',data,at);at+=8
        sections[name.decode('ascii')]=data[at:at+n];at+=n
    sections['OWNR']=bytes([6,5,7,3,5,0,0,0,0,0,0,7])
    sections['SIDE']=bytes([2,1,2,2,2,1,1,1,1,1,1,7])
    sections['FORC']=bytes([0,1,2,2,3,3,3,3])+struct.pack('<4H',3,4,5,6)+bytes(4)
    placed=[(65,0,320,320),(156,0,512,320),(156,1,1600,384),
            (0,1,1504,640),(156,2,384,1504),(156,3,1504,1504),(156,4,960,1504)]
    sections['UNIT']=b''.join(fixture.unit(*u,i+1) for i,u in enumerate(placed))
    sections['TRIG']=b''.join([
        fixture.trigger([fixture.condition(22)],
            [fixture.action(57,group=p,unit=1) for p in (2,3,4)]),
        fixture.trigger([fixture.condition(12,count=1)], [fixture.action(57,group=4,unit=0)]),
        fixture.trigger([fixture.condition(12,count=3)], [fixture.action(57,group=4,unit=1)])])
    path.write_bytes(fixture.mpq(b''.join(fixture.chunk(k,v) for k,v in sections.items())))

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',type=Path,required=True);p.add_argument('--pack',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/neutral134')
    p.add_argument('--report',type=Path,default=ROOT/'validation/neutral134.json')
    p.add_argument('--skip-build',action='store_true');a=p.parse_args()
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);ums=out/'neutral134.scx';create_map(ums)
    cxx=os.environ.get('CXX','g++');flags=['-std=c++17','-O0','-g0','-pthread',
        '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
        *['-I'+str(ROOT/'native-engine'/x) for x in ('','ui','web')]]
    units=[ROOT/'tests/native_neutral134.cpp',ROOT/'native/generated/wasm_backend.cpp']
    tracked={Path(__file__).resolve(),ROOT/'tests/create_ums_fixtures89.py',ROOT/'scripts/rebuild_mission_mpq.py',
             ROOT/'patches/native-neutral-touch134.patch'}
    for cmd in ([cxx,*flags,'-MM','-MT','native-deps',*units],['gcc','-MM',ROOT/'vendor/libsmacker/smacker.c']):
        text=subprocess.check_output(list(map(str,cmd)),cwd=ROOT,text=True)
        for line in text.replace('\\\n',' ').splitlines():
            for item in shlex.split(line.partition(':')[2]):
                path=(ROOT/item).resolve()
                if path.is_relative_to(ROOT):tracked.add(path)
    def binding():return {str(x.relative_to(ROOT)):sha(x) for x in sorted(tracked)}
    before=binding();inputs={n:sha(a.data/n) for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq','StarCraft.mpq','BroodWar.mpq')}
    assets={str(x.relative_to(a.pack)):sha(x) for x in a.pack.rglob('*') if x.is_file()}
    executable=out/'native-neutral134';receipt=out/'neutral134-compiled.json';steps=[]
    def run(name,cmd,timeout=1200):
        start=time.monotonic();r=subprocess.run(list(map(str,cmd)),cwd=ROOT,text=True,capture_output=True,timeout=timeout)
        (out/(name+'.log')).write_text(r.stdout+r.stderr)
        if r.returncode:raise RuntimeError(name+' failed:\n'+(r.stdout+r.stderr)[-6000:])
        rows=[json.loads(x[7:]) for x in r.stdout.splitlines() if x.startswith('RESULT ')]
        steps.append({'name':name,'seconds':round(time.monotonic()-start,3),'result':rows[-1] if rows else None})
        for line in r.stdout.splitlines():
            if line.startswith(('PASS ','RESULT ')):print(line,flush=True)
        return rows[-1] if rows else None
    if a.skip_build:
        old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']==sha(executable),'Stale native test binary'
    else:
        run('compile-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        run('compile-neutral',[cxx,*flags,*units,out/'smacker.o','-o',executable])
        if before!=binding():raise RuntimeError('Sources changed during compilation')
        receipt.write_text(json.dumps({'sourceSha256':before,'binarySha256':sha(executable)},indent=2)+'\n')
    result=run('actual-missions-and-ums',[executable,a.data.resolve(),a.pack.resolve(),ums])
    if before!=binding() or any(sha(a.data/n)!=v for n,v in inputs.items()) or any(sha(a.pack/n)!=v for n,v in assets.items()):
        raise RuntimeError('Sources or supplied assets changed during validation')
    a.report.parent.mkdir(parents=True,exist_ok=True)
    a.report.write_text(json.dumps({'passed':True,'build':134,'sourceSha256':before,'inputSha256':inputs,
        'assetSha256':assets,'fixtureSha256':sha(ums),'binarySha256':sha(executable),'result':result,'steps':steps,
        'scope':'Real original Protoss1 and BroodWar Protoss1 maps after120 opening frames; every placed neutral/rescue Protoss building, invincible WarpGate, actual touch/desktop command streams, explicitAttack retained, Classic/HD command identity, ordinary UMS live alliance triggers, own/enemy/allied/mixed selections, hidden targets and save restoration. CPU host rendering; no physical Android or GPU performance claim. Simulation/command decoder unchanged.'},indent=2)+'\n')
    print(a.report)
if __name__=='__main__':main()
