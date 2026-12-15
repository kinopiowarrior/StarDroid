#!/usr/bin/env python3
"""Bounded native zlib/mixed MPQ checks against independent Python codecs."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, random, re, runpy, struct, subprocess, sys, zlib
from create_mpq_zlib100 import archive, implode_literals
from create_eud_save95 import make
from check_puff100 import verify as verify_puff

ROOT=Path(__file__).resolve().parents[1]
def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--map',type=Path,required=True)
    p.add_argument('--data',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/mpq-zlib102')
    p.add_argument('--report',type=Path,default=ROOT/'validation/mpq-zlib102.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    # Track the complete header dependency closure without unrelated simulation
    # files, so independent game development cannot invalidate a codec-only run.
    headers=set()
    def include(path):
        path=path.resolve()
        if path in headers:return
        headers.add(path)
        for name in re.findall(r'^#include "([^\"]+)"',path.read_text(),re.M):
            include(path.parent/name)
    include(ROOT/'native-engine/data_loading.h')
    sources=sorted(headers)
    sources += [ROOT/'tests'/n for n in ('run_mpq_zlib102.py','native_mpq_zlib100.cpp','create_mpq_zlib100.py','check_puff100.py','create_eud_save95.py','create_ums_fixtures89.py','adpcm_regression.cpp','native_archive.cpp')]
    sources += sorted((ROOT/'vendor/puff').iterdir())
    sources += [ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'native-engine/web/scdat.py',ROOT/'app/src/main/assets/native/puff-license.txt',ROOT/'docs/MPQ_ZLIB100.md']
    before={p.relative_to(ROOT).as_posix():sha(p) for p in sources}
    provenance=verify_puff()
    inputs={str(a.map.resolve()):sha(a.map),str((a.data/'StarDat.mpq').resolve()):sha(a.data/'StarDat.mpq')}
    cases=[];groups={};steps=[]
    def add(group,mode,valid,data,capacity,expected=b'',padding=False):
        groups[group]=groups.get(group,0)+1
        cases.append(struct.pack('<BBBIII',mode,bool(valid),bool(padding),capacity,len(data),len(expected))+data+expected)
    rng=random.Random(100)
    samples=[b'',b'x',bytes(range(256)),b'a'*8192,bytes(range(256))*130,
             (b'StarDroid bounded zlib and mixed MPQ sectors.\0'*500),
             bytes(rng.randrange(256) for _ in range(12001))]
    for size in (2,7,31,257,511,512,4095,4096,4097,32768,65537):
        samples.append(bytes(rng.randrange(32) for _ in range(size)))
    streams=[]
    for data in samples:
        for strategy in (zlib.Z_DEFAULT_STRATEGY,zlib.Z_FIXED,zlib.Z_HUFFMAN_ONLY,zlib.Z_RLE):
            for level in (0,1,6,9):
                c=zlib.compressobj(level,zlib.DEFLATED,15,8,strategy)
                stream=c.compress(data)+c.flush()
                assert zlib.decompress(stream)==data
                streams.append((stream,data))
                add('valid-zlib',0,True,stream,len(data),data)
                add('valid-spare-output',0,True,stream,len(data)+7,data)
                if data: add('short-output',0,False,stream,len(data)-1)
        c=zlib.compressobj();mid=len(data)//2
        stream=c.compress(data[:mid])+c.flush(zlib.Z_SYNC_FLUSH)+c.compress(data[mid:])+c.flush()
        add('multiple-blocks',0,True,stream,len(data),data)
    # Truncated headers, DEFLATE blocks and trailers are all rejected, even if
    # enough decoded bytes were produced before the missing checksum arrives.
    for stream,data in streams[::17]:
        for end in sorted(set([*range(min(12,len(stream))),len(stream)//2,*range(max(0,len(stream)-8),len(stream))])):
            add('truncation',0,False,stream[:end],len(data)+1)
        for count in (1,2,3):
            add('cipher-padding',0,True,stream+bytes(count),len(data),data,True)
            add('unpermitted-padding',0,False,stream+bytes(count),len(data))
        add('excess-padding',0,False,stream+bytes(4),len(data),padding=True)
        add('nonzero-padding',0,False,stream+b'\x01',len(data),padding=True)
        add('concatenated-stream',0,False,stream+zlib.compress(b''),len(data),padding=True)
        for at in (0,1,len(stream)-1,len(stream)-3):
            corrupt=bytearray(stream);corrupt[at]^=1
            add('header-checksum-corruption',0,False,bytes(corrupt),len(data))
    # Independently reject malformed trees, lengths and backward distances.
    for _ in range(1000):
        stream,data=rng.choice(streams)
        if len(stream)<8: continue
        corrupt=bytearray(stream)
        for __ in range(rng.randrange(1,4)):
            corrupt[rng.randrange(2,len(stream)-4)]^=1<<rng.randrange(8)
        try: zlib.decompress(corrupt)
        except zlib.error: add('independent-invalid-deflate',0,False,bytes(corrupt),len(data)+16)
    dictionary=b'StarDroid dictionary';c=zlib.compressobj(zdict=dictionary)
    add('unsupported-dictionary',0,False,c.compress(dictionary*20)+c.flush(),400)
    for data in samples[:6]:
        packed=implode_literals(data)
        add('bounded-pkware',1,True,packed,len(data)+5,data)
        if data:add('bounded-pkware-overflow',1,False,packed,len(data)-1)
        add('bounded-pkware-truncated',1,False,packed[:-2],len(data)+5)
    chk=make()
    for encrypted in (False,True):
        for mixed in (False,True):
            for crc in (False,True):
                for sector in (512,4096):
                    blob=archive(chk,mixed,encrypted,crc,sector)
                    add('mpq-zlib-mixed-encrypted-crc',2,True,blob,len(chk),chk)
    # Tail size is deliberately non-sector-aligned. Raw incompressible sectors
    # coexist with zlib/mixed ones and must not be mistaken for codec masks.
    raw=samples[6]+b'compressible-tail'*500
    for encrypted in (False,True):
        add('mpq-raw-compressed-tail',2,True,archive(raw,True,encrypted),len(raw),raw)
    from create_ums_fixtures89 import cipher, hash_name
    original=archive(chk)
    first=176+struct.unpack_from('<I',original,176)[0]
    for flag in (0,4,16,32):
        broken=bytearray(original);broken[first]=flag
        add('mpq-unknown-mask',2,False,bytes(broken),len(chk))
    for delta in (-1,1):
        broken=bytearray(original)
        block=bytearray(cipher(broken[160:176],hash_name('(block table)',3),False))
        struct.pack_into('<I',block,8,len(chk)+delta)
        broken[160:176]=cipher(block,hash_name('(block table)',3),True)
        add('mpq-final-size-mismatch',2,False,bytes(broken),len(chk)+1)
    regression=out/'zlib-mixed100.scx'
    fixture=out/'cases.bin';fixture.write_bytes(struct.pack('<I',len(cases))+b''.join(cases))
    def run(name,cmd,timeout=180):
        # This sandbox uses ptrace; LeakSanitizer cannot inspect its threads.
        # Address and undefined-behavior instrumentation remain enabled.
        cmd=list(map(str,cmd));env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0','UBSAN_OPTIONS':'halt_on_error=1:print_stacktrace=1'}
        r=subprocess.run(cmd,capture_output=True,text=True,timeout=timeout,env=env)
        log=out/(name+'.log');log.write_text(r.stdout+r.stderr)
        steps.append(dict(name=name,exitCode=r.returncode,command=cmd,log=str(log),logSha256=sha(log)))
        if r.returncode:raise RuntimeError(log.read_text()[-8000:])
        return r.stdout
    binary=out/'native-mpq-zlib100'
    run('regression-map-generation',[sys.executable,ROOT/'tests/create_mpq_zlib100.py',regression])
    assert regression.read_bytes()==archive(chk,True,True,True)
    run('build',['g++','-std=c++17','-O1','-g','-fno-omit-frame-pointer','-fsanitize=address,undefined',
        '-I'+str(ROOT/'native-engine'),ROOT/'tests/native_mpq_zlib100.cpp','-o',binary])
    summary=json.loads(run('fixtures',[binary,fixture]).split('RESULT ')[1])
    regression_chk=out/'regression-native.chk'
    run('regression-map-extraction',[binary,'--extract',regression,regression_chk])
    assert regression_chk.read_bytes()==chk
    reference=runpy.run_path(str(ROOT/'native-engine/web/scdat.py'),run_name='independent_mpq_reference')
    MPQ=reference['MPQ'];explode=reference['explode'];masks={}
    def decode(chunk,want):
        mask,body=chunk[0],chunk[1:];masks[mask]=masks.get(mask,0)+1
        if mask==8: decoded=explode(body,want)
        elif mask==2: decoded=zlib.decompress(body)
        elif mask==10: decoded=zlib.decompress(explode(body))
        else:raise ValueError('Unsupported independent reference mask '+str(mask))
        assert len(decoded)==want
        return decoded
    MPQ._decomp=staticmethod(decode)
    native_chk=out/'original-native.chk';run('original-extraction',[binary,'--extract',a.map,native_chk])
    independent=MPQ(a.map).extract('staredit\\scenario.chk')
    assert native_chk.read_bytes()==independent
    (out/'original-independent.chk').write_bytes(independent)
    for name,source,args in [('adpcm-retained','adpcm_regression.cpp',[]),('archive-retained','native_archive.cpp',[a.data/'StarDat.mpq'])]:
        exe=out/name
        run(name+'-build',['g++','-std=c++17','-O1','-g','-fno-omit-frame-pointer','-fsanitize=address,undefined',
            '-I'+str(ROOT/'native-engine'),ROOT/'tests'/source,'-o',exe])
        run(name,[exe,*args])
    stable=all(sha(ROOT/n)==h for n,h in before.items()) and all(sha(n)==h for n,h in inputs.items())
    report=dict(build=102,passed=stable,sourceSha256=before,inputSha256=inputs,sourcesUnchangedDuringRun=stable,
        createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),summary=summary,caseGroups=groups,provenance=provenance,
        binarySha256=sha(binary),fixtureSha256=sha(fixture),steps=steps,
        originalMap=dict(path=str(a.map.resolve()),sha256=sha(a.map),decodedBytes=len(independent),decodedSha256=sha(native_chk),
                         nativeEqualsIndependentPython=True,sectorCompressionMasks=masks),
        regressionMap=dict(path=str(regression),sha256=sha(regression),license='CC0-1.0',
                           decodedSha256=sha(regression_chk),nativeExtractEqualsGeneratedScenario=True),
        sanitizers=['address','undefined'],leakSanitizer=False,
        leakSanitizerReason='Execution sandbox uses ptrace, unsupported by LeakSanitizer',
        systemZlibLinked=False,physicalAndroidTested=False)
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({k:report[k]for k in ('passed','summary','caseGroups','originalMap')}))
    return 0 if stable else 1


# Candidate102 retains prior assertions and records all transitive native inputs.
from retained_sources102 import augment_sources102

if __name__=='__main__':raise SystemExit(main())
