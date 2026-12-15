#!/usr/bin/env python3
"""Compare selected stable SCRECBIN 0.1 samples with a StarDroid replay observation."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib


def require(value, why):
    if not value:
        raise ValueError(why)


def make_crc_table():
    table=[]
    for value in range(256):
        for _ in range(8):
            value=(value>>1) ^ (0x82f63b78 if value&1 else 0)
        table.append(value)
    return table


CRC_TABLE = make_crc_table()
SIZES = {3:12, 5:1024, 6:4+255*21}


def crc32c(data):
    value=0xffffffff
    for byte in data:
        value=CRC_TABLE[(value^byte)&255]^(value>>8)
    return value ^ 0xffffffff


def state_hash(kind, data):
    return hashlib.sha256(b'SCREC-STATE'+struct.pack('<HHI',0,1,kind)+data).digest()


def recording(path, original, last_simulated, *, selected=None, observe=None):
    require(path.stat().st_size<=128<<20,'Reference exceeds 128 MiB')
    data=path.read_bytes()
    magic,major,minor,head,flags,count,meta_len,crc=struct.unpack_from('<8sHH5I',data)
    require((magic,major,minor,flags)==(b'SCRECBIN',0,1,0) and 1<=count<=16,'Unsupported SCRECBIN header')
    require(head==32+4*count+meta_len and head<=min(len(data),1<<20),'Invalid SCRECBIN header size')
    require(crc32c(data[:28]+bytes(4)+data[32:head])==crc,'SCRECBIN header checksum')
    ids=struct.unpack_from('<'+'I'*count,data,32)
    require(ids==tuple(sorted(set(ids))) and ids[0]>=1 and ids[-1]<=16,'Unsupported sample identifiers')
    pos=32+4*count; meta={}
    while pos<head:
        tag,bits,size=struct.unpack_from('<HHI',data,pos);pos+=8
        require(pos+size<=head and tag not in meta and (tag in range(1,10) or not bits&1),'Invalid reference metadata')
        meta[tag]=data[pos:pos+size];pos+=size
    require(meta.get(3)==hashlib.sha256(original).digest() and meta.get(4)==bytes([1]),'Loaded replay evidence disagrees')
    require(meta.get(5)==b'\x01\x00' and len(meta.get(2,b''))==32,'Missing external capture evidence')
    if selected is None: selected = SIZES
    samples={}; sequence=0; last=-1; first=None; torn=0; unavailable=0
    while pos<len(data):
        kind,flags,size,seq,crc,reserved=struct.unpack_from('<HHIQII',data,pos)
        start=pos+24;end=start+size
        require(seq==sequence and flags==reserved==0 and end<=len(data) and size<=64<<20,'Invalid reference chunk')
        require(crc32c(data[pos:pos+16]+data[pos+20:end])==crc,'Reference chunk checksum')
        payload=memoryview(data)[start:end]; pos=end;sequence+=1
        if kind==2:
            frames,earliest,latest,termination,quality,gaps,missing,torn_count,ranges,zero=struct.unpack_from('<QQQIIQQQII',payload)
            require(len(payload)==64+16*ranges and pos==len(data) and frames==seq and first==earliest and last==latest and
                    torn==torn_count and missing==unavailable and zero==0,'Reference END disagrees with observations')
            intervals=[struct.unpack_from('<QQ',payload,64+16*n) for n in range(ranges)]
            require(all(a<=b for a,b in intervals) and all(intervals[i][0]>intervals[i-1][1]+1 for i in range(1,ranges))
                    and sum(b-a+1 for a,b in intervals)==gaps,'Invalid missing ranges')
            expected=struct.unpack('<QQ',meta[9]) if 9 in meta else (None,None)
            return samples,{'capturedFrames':frames,'first':earliest,'last':latest,'expectedRange':expected,'missingFrames':gaps,
                            'missingRanges':len(intervals),'missingInWindow0to256':sum(max(0,min(256,b)-a+1) for a,b in intervals if a<=256),
                            'tornFrames':torn,'unavailableSamples':missing,'termination':termination,
                            'requirementsMet':bool(quality&1),'captureExecutableSha256':meta[2].hex(),
                            'captureProducer':meta[1].decode('utf-8')}
        require(kind==1 and size>=24,'Unsupported reference chunk')
        frame,elapsed,n,stable=struct.unpack_from('<QQII',payload)
        require(frame>last and n==count and stable in (0,1,2),'Invalid reference frame')
        if first is None:first=frame
        last=frame;torn+=int(stable==2);cursor=24
        for expected_id in ids:
            sample,storage,status,tick,length=struct.unpack_from('<IBBQI',payload,cursor);cursor+=18
            require(sample==expected_id and cursor+length<=size,'Invalid sample layout')
            if status==0:
                require(tick<=frame and ((storage==1 and length==32) or storage==0),'Malformed available sample')
                if frame<=last_simulated and tick==frame and stable==1 and sample in selected:
                    value=bytes(payload[cursor:cursor+length])
                    samples[frame,sample]=value if storage==1 else state_hash(sample,value)
            else:
                require(status in (1,2,3) and storage==2 and length==0,'Malformed unavailable sample')
                unavailable+=1
            if observe is not None and frame<=last_simulated and sample in selected:
                observe(frame, sample, stable, status, tick, storage, bytes(payload[cursor:cursor+length]))
            cursor+=length
        require(cursor==size,'Trailing sample data')
    raise ValueError('SCRECBIN END missing')


def diagnostic_profile(original):
    # The reviewed non-ladder pair changes only the build. The single pinned overflow
    # regression input also projects its GCFG flag for a negative diagnostic.
    data=bytearray(original);pos=struct.unpack_from('<I',data,16)[0];changed=0
    flag=34 if hashlib.sha256(original).hexdigest()=='ee4c0317f30005d9433f83137751142650d2caedc6f4519f0370bc6e339ded79' else 0
    while pos+8<=len(data):
        tag,size=struct.unpack_from('<4sI',data,pos);pos+=8
        require(pos+size<=len(data),'Invalid replay extension')
        if tag==b'GCFG':
            require(size==37 and data[pos+4:pos+12]==struct.pack('<II',1,25),'Unexpected GCFG encoding')
            config=data[pos+12:pos+size]
            require(zlib.crc32(config)^0xffffffff==struct.unpack_from('<I',data,pos)[0],'GCFG checksum differs')
            require(struct.unpack_from('<II',config)==(1,13515) and config[12:]==bytes([0,0,0,0,5,0,1,2,1,flag,0,0,0]),'Unsupported diagnostic profile')
            data[pos+33]=0
            struct.pack_into('<I',data,pos+16,10145)
            struct.pack_into('<I',data,pos,zlib.crc32(data[pos+12:pos+size])^0xffffffff)
            changed+=1
        pos+=size
    require(changed==1 and pos==len(data),'Missing experimental profile')
    return data


def run(driver,core,replay,reference,project_profile=False,frames=256):
    require(1<=frames<=8192,"Frame limit outside 1..8192")
    require(replay.stat().st_size<=128<<20,'Replay exceeds 128 MiB')
    raw=replay.read_bytes();ref,coverage=recording(reference,raw,frames)
    result={'replay':replay.name,'replaySha256':hashlib.sha256(raw).hexdigest(),'referenceSha256':hashlib.sha256(reference.read_bytes()).hexdigest(),'coverage':coverage}
    with tempfile.TemporaryDirectory() as t:
        t=Path(t);capture=t/'samples'
        def collect(path):
            return subprocess.run([driver,core,'capture',path,capture,str(frames)],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=180)
        production=collect(replay);result['productionAdmission']='admitted' if production.returncode==0 else production.stdout.strip().splitlines()[-1]
        if production.returncode:
            if not project_profile:return result
            require(result['productionAdmission']=='FAIL This Remastered game build/configuration is not yet supported.','Unexpected production rejection')
            input_file=t/'experimental.rep';input_file.write_bytes(diagnostic_profile(raw))
            result['comparisonProfile']='Test-only build 13515 to 10145, flags unchanged at 0 for the INTERNAL files; CWAL_00000004 also projects 0x22 to 0. No production support inferred.'
            p=collect(input_file)
            if p.returncode:
                result['diagnosticRejection']=p.stdout.strip().splitlines()[-1]
                return result
        else:result['comparisonProfile']='Unmodified file'
        out=capture.read_bytes();size=4+sum(SIZES.values());require(len(out)%size==0,'Invalid simulation capture')
        stats={k:{'compared':0,'equal':0,'firstDifference':None} for k in SIZES}
        for at in range(0,len(out),size):
            frame=struct.unpack_from('<I',out,at)[0];offset=at+4
            for k,n in SIZES.items():
                expected=ref.get((frame,k))
                if expected is not None and frame>0:
                    check=stats[k];check['compared']+=1
                    if state_hash(k,out[offset:offset+n])==expected:check['equal']+=1
                    elif check['firstDifference'] is None:check['firstDifference']=frame
                offset+=n
        result['comparedFrames']=[1,len(out)//size-1]; result['frame0']='Excluded: original recorder samples the loading screen before RNG and units are initialized.';result['samples']={name:stats[k] for k,name in [(3,'random'),(5,'randomCounters'),(6,'locations')]}
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for arg in ('driver','core','replay','reference'):p.add_argument(arg,type=Path)
    p.add_argument('--diagnostic-13515',action='store_true',help='Project the reviewed 13515 configuration for an offline diagnosis after production admission fails')
    p.add_argument('--frames',type=int,default=256)
    a=p.parse_args()
    print(json.dumps(run(a.driver.resolve(),a.core.resolve(),a.replay,a.reference,a.diagnostic_13515,a.frames),indent=2))
