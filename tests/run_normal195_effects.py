#!/usr/bin/env python3
"""Current shared-renderer regression, preserving all historical receipts."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import zipfile

ROOT=Path(__file__).resolve().parents[1]
BASE_SHA='89ae6812c635a7485254ef88f6d4410ca3768b27a8adbf371c4e8939adce5535'

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def inventory(root):
    return {str(p.relative_to(root)):sha(p) for folder in ('native','native-engine','vendor/libsmacker','patches')
            for p in (root/folder).rglob('*') if p.is_file() and not p.name.endswith(('.orig','.rej'))}
def run(label,command,work,env=None):
    result=subprocess.run(list(map(str,command)),cwd=ROOT,capture_output=True,text=True,env=env,timeout=900)
    log=work/(label+'.log');log.write_text(result.stdout+result.stderr)
    assert result.returncode==0,(label,(result.stdout+result.stderr)[-5000:])
    records=[json.loads(s[7:]) for s in result.stdout.splitlines() if s.startswith('RESULT ')]
    if records:assert records[-1]['passed'] is True
    return {'command':list(map(str,command)),'logSha256':sha(log),'result':records[-1] if records else None}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('baseline-root','baseline-source','include','ndk','core'):p.add_argument('--'+name,type=Path,required=True)
    a=p.parse_args();baseline=a.baseline_root.resolve()
    assert sha(a.baseline_source)==BASE_SHA
    with zipfile.ZipFile(a.baseline_source) as z:
        prefix='StarDroid-1.9.4/';manifest=json.loads(z.read(prefix+'NATIVE-BUILD.json'))
        originals={n[len(prefix):]:hashlib.sha256(z.read(n)).hexdigest() for n in z.namelist() if not n.endswith('/')}
    base_inputs=inventory(baseline)
    for n,h in base_inputs.items():
        expected=manifest['preparedEngineSources'][n.removeprefix('native-engine/')] if n.startswith('native-engine/') else originals[n]
        assert h==expected,('Baseline differs',n)
    sources=inventory(ROOT)
    test_names=('run_normal195_effects.py','native_normal195_effects.cpp','native_normal195_math.cpp',
                'native_effect_math179.cpp','native_gpu132.cpp','render165_fog.h','gpu132_egl.h',
                'run_classic_gpu169.py','run_classic_gpu_review169.py')
    sources.update({'tests/'+n:sha(ROOT/'tests'/n) for n in test_names})
    sources['scripts/prepare_native.py']=sha(ROOT/'scripts/prepare_native.py')
    work=ROOT/'build-native/normal195-effects';work.mkdir(parents=True,exist_ok=True)
    report=ROOT/'validation/normal195-effects.json';report.unlink(missing_ok=True)
    env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1');runs={}
    for name,source in (('baseline',baseline),('candidate',ROOT)):
        stage=work/name;stage.mkdir(exist_ok=True)
        if not (stage/'native').exists():(stage/'native').symlink_to(source/'native',target_is_directory=True)
        tests=stage/'tests';tests.mkdir(exist_ok=True)
        for unit in ('native_normal195_effects.cpp','native_normal195_math.cpp','native_effect_math179.cpp','native_gpu132.cpp','render165_fog.h','gpu132_egl.h'):
            shutil.copy2(ROOT/'tests'/unit,tests/unit)
        captures=stage/'captures';captures.mkdir(exist_ok=True)
        for old in captures.glob('*.rgba'):old.unlink()
        for kind in ('effects','math'):
            exe=stage/kind
            command=['g++','-std=c++17','-O2','-g0','-pthread','-DUSE_OZONE','-I'+str(a.include.resolve()),tests/('native_normal195_'+kind+'.cpp')]
            if kind=='effects':command.extend([source/'native/gpu_renderer.cpp','-l:libGL.so.1','-l:libEGL.so.1'])
            command.extend(['-o',exe]);run(name+'-'+kind+'-compile',command,work)
            row=run(name+'-'+kind,[exe],work,dict(env,NORMAL195_EFFECT_CAPTURES=str(captures)))
            row['binarySha256']=sha(exe);runs[name+'-'+kind]=row
    captures={name:{f.name:sha(f) for f in (work/name/'captures').glob('*.rgba')} for name in ('baseline','candidate')}
    assert captures['baseline'] and captures['baseline']==captures['candidate'],'Shared renderer pixels changed from 1.9.4'
    for name,command in (
        ('classic-unit',[sys.executable,ROOT/'tests/run_classic_gpu169.py','--include',a.include,'--report',work/'classic-unit.json']),
        ('classic-engine',[sys.executable,ROOT/'tests/run_classic_gpu_review169.py','--work',work/'classic-engine','--report',work/'classic-engine.json','--ndk',a.ndk,'--data',a.core])):
        row=run(name,command,work,env);focused=json.loads((work/(name+'.json')).read_text());assert focused['passed']
        for n,h in focused['sourceSha256'].items():
            assert n not in sources or sources[n]==h,('Conflicting source binding',n)
            sources[n]=h
        row['report']=focused;runs[name]=row
    assert all(sha(ROOT/n)==h for n,h in sources.items()),'Candidate sources changed during verification'
    assert base_inputs==inventory(baseline),'Baseline sources changed during verification'
    data=dict(passed=True,version='1.9.5',build=184,sourceSha256=sources,sourcesUnchangedDuringRun=True,
              baselineSourceSha256=BASE_SHA,unchanged194Captures=len(captures['candidate']),captureSha256=captures['candidate'],
              realGLES=True,fullClassicEngine=True,fullOwnedHdCapture=False,runs=runs,
              observations=['Mapped warp and all 256 white fade opacity values match the independent CPU oracle.',
                            'GLES composition includes mapped warp, white phase-in, unlit Web-style material suppression, additive, cloak and CPU/HD ownership.',
                            'Retained compact fog suite covers mixed ownership, shroud, density, clipping, later writes and destination readers.',
                            'Every captured synthetic candidate frame exactly matches separately compiled published 1.9.4 sources.',
                            'Full Classic engine runs against original core assets with exact CPU/GPU pixels and unchanged simulation/commands.'],
              physicalAndroidTested=False,limits=['Mesa software GLES is not a phone performance measurement.',
                  'Owned HD/Carbot animation packs are unavailable in this workspace; no fresh full authored HD animation capture is claimed. Historical live effect receipts remain unchanged.'])
    report.write_text(json.dumps(data,indent=2)+'\n')
    print(json.dumps({'passed':True,'unchanged194Captures':data['unchanged194Captures'],'realGLES':True,'fullClassicEngine':True}))

if __name__=='__main__':main()
