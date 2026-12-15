#!/usr/bin/env python3
"""Audit retail campaign building portraits using caller-owned extracted data.

--classic is an imported Classic content tree with arr/*.dat and campaign/.
--core contains STARDAT.MPQ, BROODAT.MPQ and patch_rt.mpq. Game bytes and temporary
MPQs stay in build-native, outside the release source. Reports contain hashes and
unit/owner counts only. No campaign assets are redistributed by this runner.
"""
from pathlib import Path
import argparse,collections,hashlib,json,re,struct,subprocess,sys
from create_eud_archive101 import pack_files
from create_ums_fixtures89 import scenario,mpq,chunk
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sections(data):
    out={};at=0
    while at<len(data):
        if at+8>len(data):raise ValueError('Truncated CHK header')
        tag,n=struct.unpack_from('<4sI',data,at);at+=8
        if at+n>len(data):raise ValueError('Truncated CHK section')
        out[tag]=out.get(tag,b'')+data[at:at+n];at+=n
    return out

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--core',type=Path,required=True);p.add_argument('--classic',type=Path,required=True)
    p.add_argument('--engine',type=Path,default=ROOT/'native-engine')
    p.add_argument('--report',type=Path,default=ROOT/'validation/campaign-portraits144.json')
    p.add_argument('--skip-build',action='store_true');a=p.parse_args()
    out=ROOT/'build-native/campaign-portraits144';out.mkdir(parents=True,exist_ok=True)
    catalog=json.loads((ROOT/'missions.json').read_text());files={};census=[]
    for m in catalog:
        name=m['prefix']+'staredit/scenario.chk';path=a.classic/name;data=path.read_bytes();s=sections(data);files[name]=data
        rows=collections.Counter()
        for at in range(0,len(s[b'UNIT']),36):
            typ=struct.unpack_from('<H',s[b'UNIT'],at+8)[0];owner=s[b'UNIT'][at+16];rows[(owner,typ)]+=1
        census.append({'code':m['code'],'id':m['id'],'broodWar':m['game']=='broodwar','sha256':sha(path),'placedUnits':sum(rows.values()),
            'placedUnitTypesByOwner':[{'owner':o,'type':t,'count':n}for(o,t),n in sorted(rows.items())],
            'sectionNames':sorted(x.decode('ascii') for x in s),
            'usesUNIx':b'UNIx' in s,'hasMapPortraitField':False})
    assert len(census)==64 and sum(c['broodWar'] for c in census)==33
    maps=out/'owned-campaign-maps.mpq';maps.write_bytes(pack_files(files))
    # Standalone CC0 UMS fixture without active objectives or randomized triggers.
    s=sections(scenario('settings'));s[b'TRIG']=b''
    ums=out/'portrait-ums.scx';ums.write_bytes(mpq(b''.join(chunk(k.decode('ascii'),v)for k,v in s.items())))
    engine=a.engine.resolve()
    sourcepaths=[ROOT/'tests/native_campaign_portraits144.cpp',Path(__file__),ROOT/'tests/create_eud_archive101.py',ROOT/'tests/create_ums_fixtures89.py',ROOT/'missions.json',ROOT/'web/campaign_catalog.h',ROOT/'scripts/prepare_native.py',ROOT/'native/runtime.cpp',ROOT/'native/generated/wasm_backend.cpp',ROOT/'native/generated/wasm_main.cpp',ROOT/'patches/native-campaign-portraits144.patch']
    sourcepaths += [x for x in (ROOT/'native').rglob('*') if x.is_file() and x.suffix in {'.h','.hpp','.inc','.cpp','.c'}]
    sourcepaths=sorted(set(sourcepaths));sourcehash={str(x.relative_to(ROOT)):sha(x) for x in sourcepaths}
    enginehash={str(x.relative_to(engine)):sha(x)for x in sorted(engine.rglob('*'))if x.is_file() and x.suffix in {'.h','.hpp','.inc','.cpp','.c'}}
    # Keep the receipt portable; private game/tool paths are not source entries.
    report={'passed':False,'physicalAndroid':False,'scope':'Actual native selection queries across all64retail campaigns,33BroodWar missions; DAT overrides,owner matrix,guards,save/map reinit and custom/UMS replay. Not full campaign playthroughs.',
        'sourceSha256':sourcehash,'preparedEngineSha256':enginehash,
        'inputs':{'core':{x:sha(a.core/x)for x in ('STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq')},'unitsDat':sha(a.classic/'arr/units.dat')},
        'campaignMaps':census,'reference':'Retail setBuildingSelPortrait0x0045E320; GPTP commitce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/interface/status_display/unit_portrait.cpp',
        'limits':['No physical Android/controller/rendering test.','Imported original game bytes remain external.','Map UNIx contains unit stats/names but no portrait field; labels here use integer IDs.']}
    try:
        if not a.skip_build:
            subprocess.run(['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')],check=True)
            cmd=['g++','-std=c++17','-O0','-g0','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
            cmd+=['-I'+str(d)for d in [engine,engine/'ui',engine/'web']]
            cmd+=[str(ROOT/'tests/native_campaign_portraits144.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(out/'test')]
            build=subprocess.run(cmd,cwd=ROOT,text=True,capture_output=True);(out/'build.log').write_text(build.stdout+build.stderr)
            if build.returncode:raise RuntimeError((build.stdout+build.stderr)[-10000:])
            (out/'compiled-inputs.json').write_text(json.dumps({'sources':{k:v for k,v in sourcehash.items()if not k.endswith('.py')},'engine':enginehash},sort_keys=True))
        else:
            compiled=json.loads((out/'compiled-inputs.json').read_text())
            assert compiled=={'sources':{k:v for k,v in sourcehash.items()if not k.endswith('.py')},'engine':enginehash},'Compiled inputs are stale'
        run=subprocess.run([str(out/'test'),str(a.core.resolve()),str(maps),str(ums),str(out/'native-census.tsv')],cwd=ROOT,text=True,capture_output=True)
        (out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr,end='')
        report['nativeExitCode']=run.returncode;report['outputSha256']=hashlib.sha256((run.stdout+run.stderr).encode()).hexdigest()
        if run.returncode:raise RuntimeError((run.stdout+run.stderr)[-12000:])
        results=[x[7:]for x in run.stdout.splitlines()if x.startswith('RESULT ')];assert len(results)==1
        report['native']=json.loads(results[0]);report['nativeCensus']=(out/'native-census.tsv').read_text()
        assert sourcehash=={str(x.relative_to(ROOT)):sha(x)for x in sourcepaths},'Production/test inputs changed while running'
        report['passed']=True
    except Exception as e:
        report['error']=str(e);raise
    finally:
        a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    print('PASS',a.report)
if __name__=='__main__':main()
