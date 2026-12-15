#!/usr/bin/env python3
"""Test original BNUpdate record reconstruction without executing installers.

Synthetic cases are hand-computed. Optional oracle comparison reads a standalone
full 1.02 patch MPQ and the separate small 1.02 updater records. User-owned game
bytes remain outside the source distribution.
"""
from pathlib import Path
import argparse, datetime, hashlib, importlib.util, json, struct, subprocess, zlib
ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT/'scripts/bnupdate_delta119.py'
spec = importlib.util.spec_from_file_location('bnupdate_delta119', SOURCE)
delta = importlib.util.module_from_spec(spec);spec.loader.exec_module(delta)

def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def header(base, size, mode=0):
    return struct.pack('<HBBIIIQ',24,4,mode,zlib.crc32(base),len(base),size,0)
def record(base, size, control, adjustments=b''):
    return header(base,size)+struct.pack('<II',len(control),len(adjustments))+control+adjustments

def synthetic():
    cases=[]
    def yes(name, condition):
        assert condition, name;cases.append(dict(name=name,passed=True))
    def reject(name, data, base=b''):
        try:delta.apply(data,base)
        except ValueError:cases.append(dict(name=name,passed=True));return
        raise AssertionError('Accepted '+name)
    yes('direct',delta.apply(header(b'',3,1)+b'XYZ')==b'XYZ')
    base=b'abcdefghijklmnop'
    control=b'\x04\x40\x00\x02\x00XY\x02\x40\x7d\x02\xc0'
    yes('copy-literal-backward-seek-zero',delta.apply(record(base,10,control),base)==b'abcdXYde\0\0')
    base=struct.pack('<4H',10,12,15,21)
    yes('word-difference-copy',delta.apply(record(base,8,b'\x02\x00\x64\0\x06\x80\0'),base)==struct.pack('<4H',100,102,105,111))
    base=struct.pack('<4H',10,20,30,40)
    adjustments=b'\x7f\0\x02\0\x03\x04\x02\0\0'
    yes('negative-adjustment-and-positive-group-delta',delta.apply(record(base,8,b'\x08\x40\0',adjustments),base)==struct.pack('<4H',9,19,32,42))
    yes('word-addition-wrap',delta.apply(record(b'\xff\xff',2,b'\x02\x40\0',b'\x01\0\0\0'),b'\xff\xff')==b'\0\0')
    yes('last-byte-word-addition',delta.apply(record(b'\xff',1,b'\x01\x40\0',b'\x01\0\0\0'),b'\xff')==b'\0')
    yes('no-change-header',delta.apply(header(b'unchanged',9),b'unchanged')==b'unchanged')
    for name,raw,signed,expected in [
        ('one-positive',b'\x3f',True,63),('one-negative',b'\x7f',True,-1),
        ('two-positive',b'\x80\x01',True,64),('two-negative',b'\xbf\xff',True,-1),
        ('three-positive',b'\xc0\x01\0',True,32),('three-negative',b'\xdf\xff\xff',True,-1),
        ('four-positive',b'\xe0\x01\0\0',True,32),('four-negative',b'\xff\xff\xff\xff',True,-1),
        ('unsigned-high',b'\xff\xff\xff\xff',False,536870911)]:
        reader=delta.Reader(raw);yes('varint-'+name,reader.var(signed)==expected and reader.at==len(raw))
    valid=record(b'abc',3,b'\x03\x40\0')
    reject('wrong-source-size',valid,b'ab')
    reject('wrong-source-crc',valid,b'abd')
    reject('bad-header',b'bad')
    reject('unsupported-record-type',header(b'',0,2))
    reject('truncated-section-header',header(b'',0)+b'\0')
    reject('mismatched-section-length',header(b'',0)+struct.pack('<II',2,0))
    reject('truncated-control',record(b'',0,b'\x01'))
    reject('truncated-varint',record(b'abc',3,b'\x03\x40\x80'),b'abc')
    reject('negative-source-offset',record(b'a',1,b'\x01\x40\x7f'),b'a')
    reject('source-copy-overrun',record(b'a',2,b'\x02\x40\0'),b'a')
    reject('output-overrun',record(b'abc',1,b'\x02\x40\0'),b'abc')
    reject('short-output',record(b'abc',3,b'\x02\x40\0'),b'abc')
    reject('odd-differential-word-count',record(b'abc',3,b'\x02\0AB\x01\x80\0'),b'abc')
    reject('differential-without-previous-output-word',record(b'ab',2,b'\x02\x80\0'),b'ab')
    reject('adjustment-overrun',record(b'ab',2,b'\x02\x40\0',b'\x01\x02\0\0'),b'ab')
    reject('truncated-adjustments',record(b'ab',2,b'\x02\x40\0',b'\x01'),b'ab')
    reject('trailing-adjustments',record(b'ab',2,b'\x02\x40\0',b'\0\0\x05'),b'ab')
    reject('wrong-direct-length',header(b'',3,1)+b'XY')
    reject('empty-delta-resize',header(b'ab',3),b'ab')
    reject('oversized-output',header(b'',64*1024*1024+1))
    return cases

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--oracle-directory',type=Path,help='Directory of independent records/base/target triples produced from original 1.02 updaters')
    p.add_argument('--original-updater',type=Path)
    p.add_argument('--full-updater',type=Path)
    p.add_argument('--base-archive',type=Path)
    p.add_argument('--reference-decoder',type=Path,help='Original BNUpdate binary inspected statically; never executed')
    p.add_argument('--report',type=Path,default=ROOT/'validation/bnupdate-delta119.json')
    args=p.parse_args();before={str(SOURCE.relative_to(ROOT)):sha(SOURCE),str(Path(__file__).relative_to(ROOT)):sha(__file__)}
    cases=synthetic();oracle=[];inputs={}
    for path in (args.original_updater,args.full_updater,args.base_archive,args.reference_decoder):
        if path:inputs[str(path.resolve())]=sha(path)
    if args.oracle_directory:
        for rec in sorted(args.oracle_directory.glob('*.rec')):
            base=rec.with_suffix('.base');target=rec.with_suffix('.target')
            assert target.is_file(),target
            raw=rec.read_bytes();old_size=struct.unpack_from('<I',raw,8)[0]
            old=base.read_bytes() if old_size else b''
            actual=delta.apply(raw,old);expected=target.read_bytes()
            assert actual==expected,rec.name
            for path in (rec,base,target):
                if path.is_file():inputs[str(path.resolve())]=sha(path)
            oracle.append(dict(name=rec.stem,mode=raw[3],sourceBytes=len(old),sourceCrc32=f'{zlib.crc32(old):08x}',
                sourceSha256=hashlib.sha256(old).hexdigest(),recordSha256=sha(rec),targetBytes=len(expected),
                targetSha256=hashlib.sha256(expected).hexdigest(),byteIdentical=True))
        assert len(oracle)==12,'Expected all 12 selected neutral members present in the 1.02 updater'
    stable=before=={str(SOURCE.relative_to(ROOT)):sha(SOURCE),str(Path(__file__).relative_to(ROOT)):sha(__file__)}
    stable=stable and all(sha(path)==digest for path,digest in inputs.items())
    report=dict(build=119,passed=stable,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        sourceSha256=before,inputSha256=inputs,sourceAndInputsUnchanged=stable,syntheticCases=cases,oracleCases=oracle,
        scope='Independent Python implementation of the original type0/type1 record decoder; no installer execution. Source CRC32 and sizes are validated. The header has no target checksum; correctness is supported by hand-calculated cases and optional byte comparison of all12 selected records against the separate full1.02 updater archive. No original binaries or game data are distributed.',
        formatEvidence=dict(header='https://vl.bnetdocs.org/index.php?topic=17663.15',
          referenceDecoderSha256=sha(args.reference_decoder) if args.reference_decoder else None,
          staticInspection='Original full1.02 bnupdate.exe routines0x402d40 (control),0x402f30 (adjustments),0x403210 (variable integer),0x403290 (entry). Source reconstruction only, no copied executable code.'))
    args.report.parent.mkdir(exist_ok=True);args.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(dict(passed=stable,syntheticCases=len(cases),oracleCases=len(oracle))))
    assert stable
if __name__=='__main__':main()
