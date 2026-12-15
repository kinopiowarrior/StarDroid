#!/usr/bin/env python3
"""Run PC-save inventory, Windows reference comparisons and replay/observer presentation checks."""
import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import shlex
import statistics
import struct
import tempfile
import subprocess
import sys
from run_observer199 import verify as verify_current_observer

ROOT=Path(__file__).resolve().parents[1]
JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'
PUBLIC='https://github.com/fogofwarlabs/sc4j-scr/tree/e7bbdc79f995dbec0dd1da5e634983cca6f2b830/scr-game/src/test/resources'
def load(name):
    spec=importlib.util.spec_from_file_location(name,ROOT/'tools'/(name+'.py'))
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    return module

def run(args):
    p=subprocess.run([str(a) for a in args],cwd=ROOT,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if p.returncode:raise RuntimeError(p.stdout[-3500:])
    return p.stdout

def compile_native(work):
    cxx=shlex.split(os.environ.get('CXX','c++'));cc=shlex.split(os.environ.get('CC','cc'))
    flags=['-std=c++17','-O1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
    run([*cc,'-O1','-c','vendor/libsmacker/smacker.c','-o',work/'smacker.o'])
    run([*cxx,*flags,'-c','native/generated/wasm_backend.cpp','-o',work/'backend.o'])
    executable=work/'native-observer198'
    run([*cxx,*flags,'tests/native_observer198.cpp',work/'backend.o',work/'smacker.o','-o',executable])
    return executable

def checksum_controls(work, resources, save_reader, comparator):
    save = resources/'saves/INTERNAL_00000001.snx'
    replay = resources/'replays/native/internal/INTERNAL_00000001.rep'
    original_save = bytearray(save.read_bytes())
    original_save[original_save.index(0x1a)+5] ^= 1
    reference = bytearray(replay.with_suffix('.screc').read_bytes())
    reference[28] ^= 1
    reasons = []
    with tempfile.TemporaryDirectory(dir=work) as temp:
        sample = Path(temp)/'checksum-control'
        for payload, read, expected in (
            (original_save, lambda: save_reader.inspect(sample), 'Save section checksum mismatch'),
            (reference, lambda: comparator.recording(sample, replay.read_bytes(), 0), 'SCRECBIN header checksum')
        ):
            sample.write_bytes(payload)
            try:
                read()
            except ValueError as exc:
                if str(exc) != expected:
                    raise
                reasons.append(expected)
            else:
                raise AssertionError('Checksum control accepted')
    return reasons


def executable_profile(path):
    image = path.read_bytes()
    header = struct.unpack_from('<I', image, 0x3c)[0]
    if image[:2] != b'MZ' or image[header:header+4] != b'PE\0\0':
        raise ValueError('Invalid PE header')
    machine = struct.unpack_from('<H', image, header+4)[0]
    label = 'VS_VERSION_INFO'.encode('utf-16-le')
    resource = image.index(label)
    fixed = image.index(bytes.fromhex('bd04effe'), resource+len(label), resource+len(label)+20)
    high, low = struct.unpack_from('<II', image, fixed+8)
    return {'machine':hex(machine), 'fileVersion':'.'.join(map(str,(high>>16, high&65535, low>>16, low&65535))),
            'sha256':hashlib.sha256(image).hexdigest()}


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--work',type=Path,required=True)
    ap.add_argument('--core',type=Path,required=True,help='Directory with the three original Classic MPQs')
    ap.add_argument('--references',type=Path,required=True,help='Pinned sc4j-scr/scr-game/src/test/resources')
    ap.add_argument('--java-home',type=Path,help='JDK directory')
    ap.add_argument('--windows-exe',type=Path,help='Optional locally supplied executable to identify offline')
    ap.add_argument('--driver',type=Path,help='Optional precompiled tests/native_observer198.cpp')
    a=ap.parse_args();work=a.work.resolve();work.mkdir(parents=True,exist_ok=True);core=a.core.resolve()
    resources=a.references.resolve();driver=a.driver.resolve() if a.driver else compile_native(work)
    files=json.loads((ROOT/'tests/replay198-inputs.json').read_text())
    for name,digest in files.items():
        if hashlib.sha256((resources/name).read_bytes()).hexdigest()!=digest:raise ValueError('Reference changed: '+name)
    save_reader=load('inspect_pc_save198');comparator=load('compare_native_recording198')
    controls=checksum_controls(work,resources,save_reader,comparator)
    saves=[save_reader.inspect(resources/n)for n in files if n.endswith(('.snx','.mlx'))]
    checks=[]
    for name in ('INTERNAL_00000001','INTERNAL_00000002','CWAL_00000004'):
        source=resources/'replays/native'/name.split('_')[0].lower()/(name+'.rep')
        item=comparator.run(driver,core,source,source.with_suffix('.screc'),True,8192)
        if name.startswith('CWAL'):
            assert item.get('diagnosticRejection')=='FAIL Deferred replay command has no independent command boundary.'
        else:
            expected=2553 if name.endswith('01') else 2563
            assert all(r['compared']==r['equal']==expected and r['firstDifference'] is None for r in item['samples'].values()), item
        checks.append(item)
    jdk=a.java_home.resolve()/'bin' if a.java_home else None
    def j(name):return jdk/name if jdk else name
    observer=verify_current_observer(work/'observer',a.java_home)
    run([j('javac'),'--release','8','-d',work,ROOT/'tests/ReplayPresent198Test.java',JAVA/'ReplayPresent198.java'])
    pacing_check=run([j('java'),'-cp',work,'org.openbw.androidtest.ReplayPresent198Test']).strip()
    java=[observer,pacing_check]
    fixture=ROOT/'tests/fixtures/ums-same-force-build195.rep'
    assert 'PASS' in run([driver,core,'apm',fixture]).splitlines()
    rows=[l.split() for l in run([driver,core,'pacing',fixture]).splitlines() if l.startswith('PACE ')]
    assert len(rows)==4 and [int(r[2])for r in rows]==[128,64,64,128] and len({(r[4],r[5])for r in rows})==1
    pacing={'simulatedFrames':128,'capture':'Host runtime with actual CPU world rendering, same replay, four interleaved passes; excludes loading.',
            'presentCounts':[int(r[2])for r in rows],'milliseconds':[float(r[3])for r in rows],
            'fullMedianMs':statistics.median(float(r[3]) for r in rows if r[2]=='128'),
            'throttledMedianMs':statistics.median(float(r[3]) for r in rows if r[2]=='64'),
            'finalSimulationChecksum':rows[0][4],'finalRng':rows[0][5]}
    capture={'newWindowsCapture':False, 'blocker':'No matching x86-64 Remastered 1.23.10.13515 installation on a Windows capture host. Used three existing Windows-recorded pairs and produced fresh StarDroid observations for two.',
             'requiredRecorderProfile':{'machine':'0x8664','version':'1.23.10.13515'}, 'pairs':checks,
             'samplesCompared':['RNG state, total and settled gate','256 per-source RNG counters','255 map locations and metadata']}
    if a.windows_exe:
        capture['suppliedExecutable']=executable_profile(a.windows_exe)
    report={'suiteOriginBuild':198,'automatedChecksPassed':True,'checksumControls':controls,'nativeWindowsReferenceSource':PUBLIC,'run':'python3 tests/run_replay198.py --work OUT --core CORE --references SC4J_SCR_TEST_RESOURCES --java-home JDK [--windows-exe EXE]','54':{'pcSaves':saves,'matrix':'docs/pc-save-assessment198.md','import':'Assessment only; original file is never applied to a live game.'},
            '66':{'apmSources':'Record-time game speed and original recorded player commands, including preserved deferred-command buffers. Display updates on replay seek.', 'nativeChecks':'Counted gameplay vs ignored pause, warm-up, exponential decay, seek backward, new session, separate local-player action classification and reset. Default-off solo practice alert is disabled during replay, UMS, multiplayer and observer play.'},
            '67':pacing,'73':capture,
            '89':{'checks':java,'deviceInstrumentation':'docs/observer-device198.md','deviceTouchVerified':False,'scope':'Existing Statistics modal and role gates; the optional nonmodal controls were removed. Host Canvas/JNI checks on the current source.'}}
    (work/'replay-current.json').write_text(json.dumps(report,indent=2)+'\n')
    print('PASS four PC saves, two projected native comparisons, one bounded overflow rejection, native APM, Statistics modal and pacing logic')
if __name__=='__main__':main()
