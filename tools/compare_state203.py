#!/usr/bin/env python3
"""Compare offline StarDroid state with SCRECBIN 0.1 observations from the same replay."""
import argparse
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import struct
import subprocess
import tempfile

from compare_native_recording198 import diagnostic_profile, recording, state_hash

NAMES = {1:'players', 2:'units', 3:'random', 5:'random-counters', 6:'locations', 7:'lists', 9:'triggers', 10:'eud', 11:'eud-hosts', 12:'ai'}
PLAYER = [('slot','B')] + [(key,'I') for key in ('minerals','gas','gatheredMinerals','gatheredGas')] + [
    (race+key,'I') for race in ('zerg','terran','protoss') for key in ('Provided','Used','Cap')]
UNIT = [
    ('slot','H'),('generation','B'),('type','H'),('owner','B'),('x','H'),('y','H'),
    ('exactX','i'),('exactY','i'),('hp','i'),('shields','i'),('energy','H'),('order','B'),
    ('orderState','B'),('orderTimer','B'),('targetSlot','H'),('targetX','i'),('targetY','i'),
    ('secondaryOrder','B'),('movementState','B'),('movementFlags','B'),('heading','B'),
    ('speed','i'),('status','I'),('unionKind','B'),('unionValue','Q'),('carrying','B'),('buildTime','H')]


def fields(sample, data):
    """Resolve a raw reference into stable field paths. Opaque sections retain byte offsets."""
    at = 0
    def read(fmt):
        nonlocal at
        value, = struct.unpack_from('<'+fmt, data, at)
        at += struct.calcsize('<'+fmt)
        return value
    if sample in (1,2):
        count = read('I')
        if count > (8 if sample==1 else 3400): raise ValueError('Invalid row count')
        yield 'count',count
        schema = PLAYER if sample==1 else UNIT
        previous = -1
        for row in range(count):
            slot = read(schema[0][1])
            if slot <= previous: raise ValueError('Unsorted row identifiers')
            previous = slot
            yield f'row[{row}].slot',slot
            for key, fmt in schema[1:]:
                yield f'slot[{slot}].{key}',read(fmt)
    elif sample==3:
        for name in ('seed','calls','enabled'): yield name,read('I')
    elif sample==5:
        for i in range(256): yield f'source[{i}]',read('I')
    elif sample==6:
        count = read('I')
        if count>255: raise ValueError('Invalid location count')
        yield 'count',count
        for i in range(count):
            for key,fmt in (('id','B'),('left','i'),('top','i'),('right','i'),('bottom','i'),('string','H'),('elevation','H')):
                yield f'location[{i+1}].{key}',read(fmt)
    elif sample==7:
        for group in ('visible','hidden'):
            count = read('I')
            if count > 3400: raise ValueError('Invalid list count')
            yield group+'.count',count
            for i in range(count): yield f'{group}[{i}]',read('H')
    else:
        for i in range(len(data)): yield f'byte[{i}]',read('B')
    if at != len(data): raise ValueError('Trailing raw field data')


def difference(sample, expected, observed):
    for (ekey,evalue),(okey,ovalue) in zip(fields(sample,expected),fields(sample,observed)):
        if ekey!=okey or evalue!=ovalue:
            return {'field':ekey, 'expected':evalue, 'observed':ovalue}
    if len(expected)!=len(observed):
        return {'field':'payloadLength','expected':len(expected),'observed':len(observed)}
    return None


def read_observations(path):
    with path.open('rb') as f:
        if f.read(8)!=b'SDSTATE1': raise ValueError('Invalid observation header')
        last = -1
        while head:=f.read(6):
            frame,n = struct.unpack('<IH',head)
            if frame<=last or n>16: raise ValueError('Invalid observation frame')
            last = frame
            samples = {}
            for _ in range(n):
                sample,length = struct.unpack('<HI',f.read(6))
                if not (1<=sample<=16 or sample in (0x8009,0x800A,0x800B,0x800C)) or sample in samples or length>16<<20: raise ValueError('Invalid sample header')
                raw = f.read(length)
                if len(raw)!=length: raise ValueError('Incomplete observation')
                samples[sample] = raw
            yield frame,samples


def compare(path, replay, reference, frames, independent=None):
    # A raw desktop projection can explain a hash only when it hashes to the exact
    # captured reference at the same frame. An independent mismatch never supplies evidence.
    observations = {}
    def observe(frame,sample,stable,status,tick,storage,data):
        observations[frame,sample] = (stable,status,tick,storage,data)
    _,coverage = recording(reference,replay.read_bytes(),frames,selected=NAMES,observe=observe)
    verification = dict(read_observations(independent)) if independent else {}
    stats = {i:Counter() for i in NAMES}
    first = {}
    semantic = {}
    for frame,samples in read_observations(path):
        if frame==0: continue  # Original recorder is still on its loading screen at zero.
        if frame>frames: break
        raw_reference = {}
        for sample in NAMES:
            ref = observations.get((frame,sample))
            if ref is None: continue
            stable,status,tick,store,data = ref
            if stable!=1 or status or tick!=frame: continue
            candidate = verification.get(frame,{}).get(sample)
            if store==0: raw_reference[sample]=data
            elif candidate is not None and state_hash(sample,candidate)==data: raw_reference[sample]=candidate
        if raw_reference and any(k >= 0x8000 for k in samples):
            from state203_extra import compare_extra
            for group,summary in compare_extra(raw_reference,samples).items():
                entry=semantic.setdefault(group,{'comparedFields':0,'differences':0,'firstDifference':None})
                entry['comparedFields']+=summary['compared']
                entry['differences']+=summary['differences']
                if summary['first'] is not None and entry['firstDifference'] is None:
                    entry['firstDifference']={'frame':frame,**summary['first']}
        for sample in NAMES:
            hist = stats[sample]
            ref = observations.get((frame,sample))
            if ref is None: hist['unrecorded']+=1; continue
            stable,status,tick,store,data = ref
            if stable!=1: hist['unstable']+=1;continue
            if status!=0: hist['unavailable']+=1;continue
            if tick!=frame: hist['stale']+=1;continue
            if sample not in samples: hist['unprojected']+=1;continue
            actual = samples[sample]
            expected_hash = data if store==1 else state_hash(sample,data)
            if state_hash(sample,actual)==expected_hash:
                hist['equal']+=1;continue
            hist['different']+=1
            if sample in first: continue
            why = {'frame':frame,'reference':'digest' if store==1 else 'stored values'}
            raw = verification.get(frame,{}).get(sample)
            if store==0: raw=data
            elif raw is not None and state_hash(sample,raw)==expected_hash:
                why['reference']='independent values verified against Windows digest'
            else: raw=None
            if raw is not None: why.update(difference(sample,raw,actual) or {})
            first[sample]=why
    return {'replay':replay.name,'replaySha256':sha256(replay.read_bytes()).hexdigest(),
            'referenceSha256':sha256(reference.read_bytes()).hexdigest(),'coverage':coverage,
            'semanticFields':semantic,'samples':{NAMES[i]:{'frames':dict(stats[i]),'firstDifference':first.get(i)} for i in NAMES}}


def run(driver,core,replay,reference,frames,project,independent=None):
    if not 1<=frames<=8192: raise ValueError('Frame window outside 1..8192')
    with tempfile.TemporaryDirectory() as temp:
        output=Path(temp)/'state'
        def collect(input_path):
            return subprocess.run([str(driver),str(core),str(input_path),str(output),str(frames)],
                                  capture_output=True,text=True,timeout=240)
        result=collect(replay)
        profile='original replay'
        if result.returncode:
            reason=result.stderr.strip().splitlines()[-1]
            if not project or reason!='This Remastered game build/configuration is not yet supported.':
                raise ValueError(reason)
            path=Path(temp)/'projected.rep'
            path.write_bytes(diagnostic_profile(replay.read_bytes()))
            result=collect(path)
            if result.returncode: raise ValueError(result.stderr.strip())
            profile='offline diagnostic build projection 13515 to 10145'
        report=compare(output,replay,reference,frames,independent)
        report['profile']=profile
        return report


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('driver','core','replay','reference'): p.add_argument(name,type=Path)
    p.add_argument('--frames',type=int,default=64)
    p.add_argument('--diagnostic-13515',action='store_true')
    p.add_argument('--independent-values',type=Path)
    args=p.parse_args()
    print(json.dumps(run(args.driver.resolve(),args.core.resolve(),args.replay,args.reference,
                         args.frames,args.diagnostic_13515,args.independent_values),indent=2))
