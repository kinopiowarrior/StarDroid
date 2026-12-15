#!/usr/bin/env python3
"""Test classic MPQ prefixes, protected headers, bounds and relative encryption.

Generated archives contain only original deterministic bytes. Optional scmscx
corpus/game archives stay outside the source distribution and remain unchanged.
"""
from pathlib import Path
import argparse, hashlib, json, os, struct, subprocess, sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'scripts'))
from rebuild_mission_mpq import cipher, hash_name


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def crypt_tail(data, key):
    n = len(data) // 4 * 4
    return bytes(cipher(data[:n], key & 0xffffffff, True)) + data[n:]


def archive(raw, packed=False, encrypted=False, prefix=0, fake=False, shift=3, high_counts=0):
    name = 'test\\original.bin'
    data_offset = 32 + 8*16 + 16
    key = ((hash_name('original.bin', 3) + data_offset) ^ len(raw)) & 0xffffffff
    sector = 512 << (shift & 0xff)
    pieces = [raw[p:p+sector] for p in range(0, len(raw), sector)]
    pieces = [crypt_tail(x, key+i) if encrypted else x for i, x in enumerate(pieces)]
    if packed:
        positions = [(len(pieces)+1)*4]
        for piece in pieces:
            positions.append(positions[-1]+len(piece))
        table = struct.pack('<'+'I'*len(positions), *positions)
        if encrypted:
            table = crypt_tail(table, key-1)
        wire = table + b''.join(pieces)
    else:
        wire = b''.join(pieces)
    flags = 0x80000000 | (0x200 if packed else 0) | (0x30000 if encrypted else 0)
    hashes = bytearray(b'\xff' * (8*16))
    slot = hash_name(name, 0) & 7
    struct.pack_into('<IIHHI', hashes, slot*16, hash_name(name,1), hash_name(name,2), 0,0,0)
    blocks = struct.pack('<IIII', data_offset, len(wire), len(raw), flags)
    header = struct.pack('<4sIIHHIIII', b'MPQ\x1a', 32, data_offset+len(wire), 0, shift,
                         32, 32+8*16, 8|high_counts, 1|high_counts)
    padding = bytearray(prefix)
    if fake:
        for pos in range(0, prefix, 512):
            padding[pos:pos+32] = struct.pack('<4sIIHHIIII', b'MPQ\x1a', 16, 0xffffffff,
                                             0xffff, 0xffff, 0xffffffff, 0xffffffff,
                                             0xffffffff, 0xffffffff)
    return bytes(padding) + header + bytes(cipher(hashes,hash_name('(hash table)',3),True)) + bytes(cipher(blocks,hash_name('(block table)',3),True)) + wire


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--engine-dir', type=Path, default=ROOT/'native-engine')
    parser.add_argument('--baseline-engine', type=Path)
    parser.add_argument('--corpus-dir', type=Path)
    parser.add_argument('--data', type=Path)
    args = parser.parse_args()
    stage = args.engine_dir.resolve()
    work = ROOT/'build-native/mpq92-tests'
    work.mkdir(parents=True,exist_ok=True)
    inputs = [ROOT/'tests/native_mission_extract.cpp', Path(__file__).resolve(),
              ROOT/'patches/native-mpq92.patch', *sorted(stage.glob('*.h'))]
    before = {os.path.relpath(p, ROOT): digest(p) for p in inputs if p.exists()}
    binaries = {}
    for label, engine in [('candidate',stage), ('baseline',args.baseline_engine)]:
        if not engine:
            continue
        exe = work/('extract-'+label)
        subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O1','-I',str(engine),
                        str(ROOT/'tests/native_mission_extract.cpp'),'-o',str(exe)],check=True)
        exe.chmod(exe.stat().st_mode | 0o111)
        binaries[label] = exe
    checks=[]
    def run(path,name,label='candidate'):
        target=work/('result-'+label+'.bin')
        target.unlink(missing_ok=True)
        p=subprocess.run([str(binaries[label]),str(path),name,str(target)],capture_output=True,text=True,timeout=30)
        return p,(target.read_bytes() if p.returncode==0 else None)
    def success(label, raw, expected, negative=False):
        path=work/(label+'.mpq');path.write_bytes(raw)
        p,data=run(path,'test/original.bin')
        assert p.returncode==0 and data==expected,(label,p.stdout,p.stderr)
        row={'case':label,'passed':True,'inputSha256':digest(path)}
        if negative and 'baseline' in binaries:
            old,_=run(path,'test/original.bin','baseline')
            assert old.returncode!=0,(label,'baseline unexpectedly passed')
            row['baselineRejected']=True
        checks.append(row)
    def rejection(label, raw):
        path=work/(label+'.mpq');path.write_bytes(raw)
        p,_=run(path,'test/original.bin')
        assert p.returncode!=0,(label,'invalid input accepted')
        checks.append({'case':label,'passed':True,'expectedRejection':p.stderr.strip(),'inputSha256':digest(path)})
    raw=bytes((i*37+19)%256 for i in range(12293))
    for prefix in [0,512,1024,4096]:
        for packed in [False,True]:
            for encrypted in [False,True]:
                label=f'prefix{prefix}-packed{int(packed)}-encrypted-fixkey{int(encrypted)}'
                success(label,archive(raw,packed,encrypted,prefix),raw,negative=prefix>0)
    success('two-fake-small-headers',archive(raw,True,True,1024,True),raw,negative=True)
    success('count-overflow-high-bits',archive(raw,True,True,1024,True,high_counts=0xf0000000),raw,negative=True)
    success('sector-high-byte-ignored',archive(raw,True,True,512,False,shift=0xab03),raw,negative=True)
    success('huge-sector-small-file',archive(b'original small file',False,False,0,False,shift=22),b'original small file')
    for field,value in [(4,0xdadadada),(8,0x12345678)]:
        data=bytearray(archive(raw,True,True,512));struct.pack_into('<I',data,512+field,value)
        success('ignored-header-field-'+str(field),data,raw,negative=True)
    data=bytearray(archive(raw,True,True,512));struct.pack_into('<H',data,512+12,0x5fd2)
    success('ignored-classic-version',data,raw,negative=True)
    # A signature with out-of-file tables is a fake candidate, not permission to
    # seek or allocate from hostile values. Continue to the actual aligned header.
    data=bytearray(archive(raw,True,True,512));data[:32]=struct.pack('<4sIIHHIIII',b'MPQ\x1a',32,0,0,3,0xfffffff0,0xfffffff0,0x1000000,0x1000000)
    success('fake-out-of-file-table-header',data,raw,negative=True)
    for field,value in [(16,0xfffffff0),(20,0xfffffff0),(24,0x0fffffff),(28,0x0fffffff)]:
        data=bytearray(archive(raw));struct.pack_into('<I',data,field,value)
        rejection('invalid-table-'+str(field),data)
    for shift in [23,31,255,0xffff]:
        data=bytearray(archive(raw));struct.pack_into('<H',data,14,shift)
        rejection('invalid-sector-shift-'+str(shift),data)
    for length in [0,3,7,16,31,70,159,175]:
        rejection('truncated-'+str(length),archive(raw)[:length])
    # Invalid file offsets/lengths are validated independently of valid tables.
    for index,value in [(0,0xfffffff0),(1,0xfffffff0)]:
        data=bytearray(archive(raw));blocks=bytearray(cipher(data[160:176],hash_name('(block table)',3)))
        struct.pack_into('<I',blocks,index*4,value);data[160:176]=cipher(blocks,hash_name('(block table)',3),True)
        rejection('invalid-file-span-'+str(index),data)
    # A real compressed bundled map exercises decompression after a prefix.
    original=ROOT/'app/src/main/assets/native/weave.scx';p,expected=run(original,'staredit/scenario.chk')
    assert p.returncode==0,p.stderr
    for prefix in [512,1024]:
        path=work/f'weave-prefixed-{prefix}.scx';path.write_bytes(bytes(prefix)+original.read_bytes())
        p,actual=run(path,'staredit/scenario.chk');assert p.returncode==0 and actual==expected,p.stderr
        checks.append({'case':f'bundled-compressed-map-prefix{prefix}','passed':True,'inputSha256':digest(path)})
    external=[]
    if args.corpus_dir:
        manifest=json.loads((ROOT/'tests/ums_corpus92_sources.json').read_text())
        for item in manifest['maps']:
            path=args.corpus_dir/'maps'/item['filename'];initial=digest(path)
            assert initial==item['sha256'],item['filename']
            p,data=run(path,'staredit/scenario.chk')
            assert p.returncode==0 and hashlib.sha256(data).hexdigest()==item['siteChkSha256'],(item['filename'],p.stderr)
            assert digest(path)==initial
            external.append({'map':item['filename'],'sourceUrl':item['sourceUrl'],'sha256':initial,'chkSha256':hashlib.sha256(data).hexdigest(),'passed':True})
    core=[]
    if args.data and 'baseline' in binaries:
        for name in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']:
            path=args.data/name;initial=digest(path)
            for asset in ['arr/units.dat','arr/weapons.dat']:
                p,data=run(path,asset);old,expected=run(path,asset,'baseline')
                assert (p.returncode==0)==(old.returncode==0),(name,asset,p.stderr)
                if p.returncode==0:assert data==expected,(name,asset)
                core.append({'archive':name,'asset':asset,'passed':True,'present':p.returncode==0})
            assert digest(path)==initial
    after={os.path.relpath(p,ROOT):digest(p) for p in inputs if p.exists()}
    assert before==after,'Source changed during MPQ validation'
    report={'passed':True,'checks':len(checks),'syntheticAndBundledCases':checks,'corpusExtractions':external,'coreRegression':core,
            'scope':'Production classic MPQ reader; synthetic original fixtures, bundled map and optional caller-owned data. Extraction parity is not scenario playability.',
            'sourceUnchangedDuringRun':True,'sourceSha256':before,'binarySha256':{k:digest(v) for k,v in binaries.items()}}
    (ROOT/'validation/mpq92.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps({'passed':True,'cases':len(checks),'corpusExtractions':len(external),'coreComparisons':len(core)}))


if __name__=='__main__':main()
