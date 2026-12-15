#!/usr/bin/env python3
"""Exercise protected map envelopes, native scenario parity and physical bounds."""
from pathlib import Path
import argparse, hashlib, json, os, struct, subprocess, sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
from rebuild_mission_mpq import cipher,hash_name
MASK=0xffffffff

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def crypt(data,key):
    n=len(data)//4*4
    return bytes(cipher(data[:n],key&MASK,True))+data[n:]
def make(mode='raw',base=0,wrapped=False,protected=True,crc=False,high=0,hn=8,locale=0,platform=0,exists=True):
    # The body is an authored minimal scenario; no game data is distributed.
    raw=b'DIM '+struct.pack('<IHH',4,32,32)+b'MTXM'+struct.pack('<I',1031)+bytes((i*19+7)%251 for i in range(1031))
    if 'empty' in mode:raw=bytes(512)+raw[512:]
    ht=32 if wrapped else base+32;bt=ht+hn*16;start=max(base+32,bt+16)+19
    if wrapped:start=max(start,1024)
    relative=(start-base)&MASK;encrypted='encrypted' in mode;fix='fix' in mode;single='single' in mode;compressed='sector' in mode
    flags=(0x80000000 if exists else 0)|(0x10000 if encrypted else 0)|(0x20000 if fix else 0)|(0x1000000 if single else 0)|(0x200 if compressed else 0)|(0x4000000 if crc else 0)
    key=hash_name('scenario.chk',3)
    if fix:key=((key+relative)^len(raw))&MASK
    if compressed:
        parts=[raw[i:i+512] for i in range(0,len(raw),512)];offsets=[4*(len(parts)+1+int(crc))];payload=b''
        for i,part in enumerate(parts):
            stored=b'' if 'empty' in mode and not any(part) else crypt(part,key+i) if encrypted else part
            payload+=stored;offsets.append(offsets[-1]+len(stored))
        if crc:payload+=b'\0'*(len(parts)*4);offsets.append(offsets[-1]+len(parts)*4)
        table=struct.pack('<'+'I'*len(offsets),*offsets)
        wire=(crypt(table,key-1) if encrypted else table)+payload
    else:
        padded=raw+(b'\0'*(-len(raw)%4) if encrypted else b'')
        if encrypted:
            wire=crypt(padded,key) if single else b''.join(crypt(padded[i:i+512],key+i//512) for i in range(0,len(padded),512))
        else:wire=padded
    header=struct.pack('<IIIHHIIII',0x1a51504d,32,0 if protected else start+len(wire)-base,0,0,(ht-base)&MASK,(bt-base)&MASK,hn|high,1|high)
    hashes=bytearray(b'\xff'*(hn*16));slot=hash_name('staredit\\scenario.chk',0)%hn
    struct.pack_into('<IIHHI',hashes,slot*16,hash_name('staredit\\scenario.chk',1),hash_name('staredit\\scenario.chk',2),locale,platform,high)
    block=struct.pack('<IIII',relative,len(wire),len(raw),flags)
    blob=bytearray(start+len(wire));blob[base:base+32]=header
    blob[ht:ht+len(hashes)]=cipher(hashes,hash_name('(hash table)',3),True)
    blob[bt:bt+16]=cipher(block,hash_name('(block table)',3),True);blob[start:]=wire
    return blob,raw,dict(base=base,ht=ht,bt=bt,start=start,flags=flags,size=len(raw),relative=relative,hn=hn,key=key)
def block_edit(blob,m,index,value):
    b=bytearray(cipher(blob[m['bt']:m['bt']+16],hash_name('(block table)',3)))
    struct.pack_into('<I',b,index*4,value);blob[m['bt']:m['bt']+16]=cipher(b,hash_name('(block table)',3),True)
def hash_edit(blob,m,offset,value):
    b=bytearray(cipher(blob[m['ht']:m['ht']+m['hn']*16],hash_name('(hash table)',3)))
    slot=hash_name('staredit\\scenario.chk',0)%m['hn'];struct.pack_into('<I',b,slot*16+offset,value)
    blob[m['ht']:m['ht']+len(b)]=cipher(b,hash_name('(hash table)',3),True)
def hash_candidates(blob,m,entries):
    b=bytearray(b'\xff'*(m['hn']*16));first=hash_name('staredit\\scenario.chk',0)%m['hn']
    for i,(locale,platform,index) in enumerate(entries):
        at=((first+i)%m['hn'])*16
        struct.pack_into('<IIHHI',b,at,hash_name('staredit\\scenario.chk',1),hash_name('staredit\\scenario.chk',2),locale,platform,index)
    blob[m['ht']:m['ht']+len(b)]=cipher(b,hash_name('(hash table)',3),True)
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True);p.add_argument('--baseline-root',type=Path,required=True);p.add_argument('--javac',default='javac');p.add_argument('--java',default='java');a=p.parse_args()
    out=a.output.resolve();assert not out.exists(),'Use an empty output path';(out/'fixtures').mkdir(parents=True)
    source_paths=[Path(__file__),ROOT/'tests/MapArchive1911Test.java',ROOT/'tests/native_mission_extract.cpp',ROOT/'scripts/rebuild_mission_mpq.py']
    names=['NativeData.java','NativeMapArchive.java','NearbyProtocol.java']
    source_paths += [ROOT/'app/src/main/java/org/openbw/androidtest'/n for n in names]
    headers=set()
    def include(path):
        path=path.resolve()
        if path in headers:return
        headers.add(path)
        import re
        for name in re.findall(r'^#include "([^\"]+)"',path.read_text(),re.M):include(path.parent/name)
    include(ROOT/'native-engine/data_loading.h');source_paths+=sorted(headers)
    before={str(p.relative_to(ROOT)):sha(p) for p in source_paths}
    baseline={n:sha(a.baseline_root/'app/src/main/java/org/openbw/androidtest'/n) for n in names}
    cases=[];rows=[]
    def add(name,b,raw,m,valid=True,whole=True,old=False,limit=1024*1024,native=True):
        path=out/'fixtures'/(name+'.scx');path.write_bytes(b)
        rows.append('\t'.join(map(str,[name,str(valid).lower(),str(whole).lower(),limit,str(old).lower()])))
        cases.append(dict(name=name,valid=valid,whole=whole,baselineAccepts=old,limit=limit,native=native,sha256=sha(path),scenarioSha256=hashlib.sha256(raw).hexdigest()))
    for mode in ['raw','raw-encrypted','raw-encrypted-fix','single','single-encrypted-fix','sector','sector-encrypted','sector-encrypted-fix']:
        for wrapped in (False,True):
            b,raw,m=make(mode,base=512 if wrapped else 0,wrapped=wrapped)
            add(mode+('-wrapped' if wrapped else ''),b,raw,m)
    for crc in (False,True):
        b,raw,m=make('sector-encrypted-fix',crc=crc);block_edit(b,m,1,MASK)
        add('ignored-packed-'+str(crc),b,raw,m)
        for encrypted in (False,True):
            b,raw,m=make('sector-empty-encrypted-fix' if encrypted else 'sector-empty',crc=crc)
            add('empty-sector-'+str(crc)+'-'+str(encrypted),b,raw,m)
    b,raw,m=make('sector',protected=False);block_edit(b,m,1,0);add('zero-packed-sector',b,raw,m,old=True)
    # Fake signatures are skipped, while the real original header remains intact.
    for field,value in [(4,16),(16,0xfffffff0),(24,0x0fffffff)]:
        b,raw,m=make('sector-encrypted-fix',base=512);b[:32]=b[512:544];struct.pack_into('<I',b,field,value)
        add('skip-fake-'+str(field),b,raw,m)
    b,raw,m=make('sector',base=512);struct.pack_into('<I',b,512+4,0xdadadada);struct.pack_into('<H',b,512+12,0xffff);struct.pack_into('<H',b,512+14,0xffe0)
    add('protected-header-fields',b,raw,m)
    b,raw,m=make('raw',hn=6,high=0xf0000000);add('nonpower-count-highbits-index',b,raw,m)
    b,raw,m=make('sector',exists=False);add('scenario-without-exists-flag',b,raw,m)
    b,raw,m=make('sector',exists=False,protected=False);add('ordinary-header-missing-exists',b,raw,m,old=True)
    b,raw,m=make('raw',locale=0x411,platform=0xab00);add('localized-reserved-platformbyte',b,raw,m)
    for label,entries in [('english-over-neutral',[(0,0,1),(0x409,0,0)]),('last-neutral',[(0,0,1),(0,0,0)]),('first-localized',[(0x411,0,0),(0x412,0,1)]),('deleted-chain',[(0,0,0xfffffffe),(0x409,0,0)])]:
        b,raw,m=make('raw');hash_candidates(b,m,entries);add('hash-'+label,b,raw,m)
    b,raw,m=make('raw');b+=b'opaque EUD trailer\0\xff';add('opaque-trailer',b,raw,m)
    b,raw,m=make('sector');add('exact-whole-limit',b,raw,m,limit=len(b)+36)
    add('whole-over-limit',b,raw,m,valid=False,limit=len(b)+35,native=False)
    # Ordinary archives retain the existing sparse envelope path.
    b,raw,m=make('sector-encrypted-fix',protected=False);add('ordinary-sparse',b,raw,m,whole=False,old=True)
    for label,field,value in [('hash-offset',16,0xfffffff0),('block-offset',20,0xfffffff0),('hash-count',24,0x0fffffff),('block-count',28,0x0fffffff),('sector-shift',14,31)]:
        b,raw,m=make('sector');struct.pack_into('<H' if field==14 else '<I',b,field,value);add('bad-'+label,b,raw,m,valid=False)
    for length in (0,3,16,31,70,175):
        b,raw,m=make('sector');add('truncated-'+str(length),b[:length],raw,m,valid=False)
    for index,value in [(0,0xfffffff0),(1,0xfffffff0),(2,64*1024*1024+1),(2,0)]:
        b,raw,m=make('raw');block_edit(b,m,index,value);add('bad-raw-field-'+str(index)+'-'+str(value),b,raw,m,valid=False,native=index!=2)
    b,raw,m=make('raw');hash_edit(b,m,12,1);add('bad-scenario-index',b,raw,m,valid=False)
    b,raw,m=make('raw');hash_edit(b,m,12,0xfffffffe);add('deleted-scenario',b,raw,m,valid=False)
    b,raw,m=make('raw');hash_edit(b,m,8,1<<16);add('wrong-platform',b,raw,m,valid=False)
    b,raw,m=make('single-encrypted-fix');block_edit(b,m,1,MASK);add('bad-single-packed',b,raw,m,valid=False)
    for encrypted in (False,True):
        for fault in ('overlap','outside','descending','checksum-outside'):
            b,raw,m=make('sector-encrypted-fix' if encrypted else 'sector',crc=fault=='checksum-outside')
            count=(m['size']+511)//512+1+int(fault=='checksum-outside');n=count*4
            table=bytearray(cipher(b[m['start']:m['start']+n],(m['key']-1)&MASK) if encrypted else b[m['start']:m['start']+n])
            pos=0 if fault=='overlap' else (count-1)*4 if fault=='checksum-outside' else 4
            value=1 if fault=='overlap' else 0xffffffff if 'outside' in fault else 0
            struct.pack_into('<I',table,pos,value);b[m['start']:m['start']+n]=crypt(table,m['key']-1) if encrypted else table
            add('bad-sector-'+fault+'-'+str(encrypted),b,raw,m,valid=False)
    (out/'cases.tsv').write_text('\n'.join(rows)+'\n')
    steps=[]
    def run(name,cmd,valid=True):
        r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=90)
        (out/(name+'.log')).write_text(r.stdout+r.stderr)
        if (r.returncode==0)!=valid:raise AssertionError((name,r.returncode,r.stdout,r.stderr))
        steps.append(dict(name=name,passed=True,exitCode=r.returncode,logSha256=sha(out/(name+'.log'))));return r.stdout
    results={}
    for label,root in [('baseline',a.baseline_root),('candidate',ROOT)]:
        classes=out/(label+'-classes');classes.mkdir()
        run(label+'-compile',[a.javac,'-cp',a.json_jar,'-d',classes,*[root/'app/src/main/java/org/openbw/androidtest'/n for n in names],ROOT/'tests/MapArchive1911Test.java'])
        results[label]=json.loads(run(label+'-java',[a.java,'-cp',str(classes)+os.pathsep+str(a.json_jar),'org.openbw.androidtest.MapArchive1911Test',out,label]))
    native=out/'native-extract';run('native-compile',['g++','-std=c++17','-O1','-I',ROOT/'native-engine',ROOT/'tests/native_mission_extract.cpp','-o',native])
    native_checks=0
    for case in cases:
        if not case['native']:continue
        name=case['name'];target=out/(name+'.chk')
        run('native-'+name,[native,out/'fixtures'/(name+'.scx'),'staredit/scenario.chk',target],case['valid'])
        if case['valid']:
            assert sha(target)==case['scenarioSha256'];native_checks+=1
            run('restored-native-'+name,[native,out/'restored'/(name+'.scx'),'staredit/scenario.chk',target])
            assert sha(target)==case['scenarioSha256'];native_checks+=1
    assert all(sha(ROOT/n)==h for n,h in before.items())
    assert all(sha(a.baseline_root/'app/src/main/java/org/openbw/androidtest'/n)==h for n,h in baseline.items())
    report=dict(passed=True,version='1.9.11',build=192,sourceSha256=before,sourcesUnchangedDuringRun=True,baselineSourceSha256=baseline,
                results=results,nativeScenarioChecks=native_checks,cases=cases,steps=steps,
                physicalAndroidTested=False,limits=['Generated boundary fixtures; original Poker maps and actual lobby/save adapters are checked by separate current reports.','No decompression is performed by the Java envelope validator; native decoding independently validates the selected scenario.'])
    path=ROOT/'validation/map-archive1911.json';path.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({k:report[k] for k in ('passed','results','nativeScenarioChecks')}))
if __name__=='__main__':main()
