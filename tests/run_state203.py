#!/usr/bin/env python3
"""Build the StarDroid host replay-state adapter; exercise raw and hash-only comparisons."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from compare_state203 import compare, difference, read_observations, run
from compare_native_recording198 import crc32c, state_hash


def build(out):
    cc=shlex.split(os.environ.get('CC','cc'))
    cxx=shlex.split(os.environ.get('CXX','c++'))
    flags=['-std=c++17','-O1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE',
           '-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
    def command(argv): subprocess.run(argv,cwd=ROOT,check=True)
    command([*cc,'-O1','-c','vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
    command([*cxx,*flags,'-c','native/generated/wasm_backend.cpp','-o',out/'backend.o'])
    exe=out/'state203'
    command([*cxx,*flags,'tests/state203.cpp',out/'backend.o',out/'smacker.o','-o',exe])
    return exe


def controls(out):
    # An artificial reference intentionally contains every kind of missing evidence.
    replay=out/'control.rep'; replay.write_bytes(b'comparison control only')
    def tlv(tag,data): return struct.pack('<HHI',tag,0,len(data))+data
    meta=b''.join((tlv(1,b'test'),tlv(2,bytes(32)),tlv(3,hashlib.sha256(replay.read_bytes()).digest()),
                   tlv(4,b'\x01'),tlv(5,b'\x01\x00')))
    header=bytearray(struct.pack('<8sHH5II',b'SCRECBIN',0,1,36+len(meta),0,1,len(meta),0,3)+meta)
    struct.pack_into('<I',header,28,crc32c(header))
    recording=bytearray(header)
    def chunk(seq,kind,payload):
        h=struct.pack('<HHIQ',kind,0,len(payload),seq)
        return h+struct.pack('<II',crc32c(h+bytes(4)+payload),0)+payload
    expected=struct.pack('<III',77,0,0)
    wrong=struct.pack('<III',76,0,0)
    observed=bytearray(b'SDSTATE1')
    for seq,(frame,tick,stable,status,stow) in enumerate(((1,1,1,0,0),(2,2,1,0,1),(3,2,1,0,0),(4,4,2,0,0),(6,6,1,1,2))):
        body=(expected if stow==0 else state_hash(3,expected)) if status==0 else b''
        payload=struct.pack('<QQIIIBBQI',frame,0,1,stable,3,stow,status,tick,len(body))+body
        recording+=chunk(seq,1,payload)
    for frame in range(1,7):
        observed+=struct.pack('<IHHI',frame,1,3,len(wrong))+wrong
    end=struct.pack('<QQQIIQQQIIQQ',5,1,6,0,0,1,1,1,1,0,5,5)
    recording+=chunk(5,2,end)
    ref=out/'control.screc';ref.write_bytes(recording)
    local=out/'control.bin';local.write_bytes(observed)
    report=compare(local,replay,ref,6)
    group=report['samples']['random']
    assert group['frames']=={'different':2,'stale':1,'unavailable':1,'unstable':1,'unrecorded':1},group
    assert group['firstDifference']=={'frame':1,'reference':'stored values','field':'seed','expected':77,'observed':76},group
    assert report['coverage']['missingFrames']==report['coverage']['tornFrames']==1
    # Start at frame 2 so a digest-only mismatch is the first difference.
    record_size = struct.calcsize('<IHHI') + len(wrong)
    local.write_bytes(observed[:8] + observed[8+record_size:8+2*record_size])
    unknown=compare(local,replay,ref,2,local)['samples']['random']['firstDifference']
    assert unknown=={'frame':2,'reference':'digest'},unknown
    independent=out/'verified-values.bin'
    independent.write_bytes(b'SDSTATE1'+struct.pack('<IHHI',2,1,3,len(expected))+expected)
    identified=compare(local,replay,ref,2,independent)['samples']['random']['firstDifference']
    assert identified['field']=='seed' and 'verified' in identified['reference'],identified
    corrupt=bytearray(recording);corrupt[-1]^=1;ref.write_bytes(corrupt)
    try: compare(local,replay,ref,6)
    except ValueError as e: assert 'checksum' in str(e)
    else: raise AssertionError('Corrupted reference admitted')
    local.write_bytes(observed[:-1])
    try: list(read_observations(local))
    except ValueError as e: assert 'Incomplete' in str(e)
    else: raise AssertionError('Short input admitted')
    assert difference(7,struct.pack('<IHHI',2,4,6,0),struct.pack('<IHHI',2,4,8,0))['field']=='visible[1]'
    return 'Passed raw/digest, stale, torn, missing frame, unavailable, malformed and first-field controls'


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--work',required=True,type=Path);p.add_argument('--driver',type=Path)
    p.add_argument('--core',type=Path);p.add_argument('--references',type=Path)
    p.add_argument('--independent',type=Path,help='Directory with INTERNAL_0000000N.bin checkpoints')
    p.add_argument('--frames',type=int,default=256)
    a=p.parse_args();out=a.work.resolve();out.mkdir(exist_ok=True,parents=True)
    with TemporaryDirectory(dir=out) as t: print(controls(Path(t)),flush=True)
    if a.core and a.references:
        driver=a.driver.resolve() if a.driver else build(out)
        hashes=json.loads((ROOT/'tests/replay198-inputs.json').read_text())
        results=[]
        for n in ('INTERNAL_00000001','INTERNAL_00000002'):
            key='replays/native/internal/'+n
            pair=[a.references/(key+x) for x in ('.rep','.screc')]
            for path in pair:
                assert hashlib.sha256(path.read_bytes()).hexdigest()==hashes[key+path.suffix],path
            independent=(a.independent/(n+'.bin')) if a.independent else None
            report=run(driver,a.core.resolve(),*pair,a.frames,True,independent)
            for group in ('players','units','random','random-counters','locations','lists','eud','eud-hosts'):
                row=report['samples'][group]
                assert row['frames'].get('equal',0)>0 and row['firstDifference'] is None, (n,group,row)
            results.append(report)
        (out/'state203.json').write_text(json.dumps(results,indent=2)+'\n')
