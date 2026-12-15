#!/usr/bin/env python3
"""Exercise the production offline RAR reader against synthetic, redistributable fixtures.
No proprietary game data or RAR encoder is required. Malformed archives are mutations
of stored synthetic fixtures, not an implementation of RAR compression.
"""
from pathlib import Path
import argparse,hashlib,importlib.util,json,os,shutil,struct,subprocess,tempfile,zlib
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def rar4_files(data):
    out=[];pos=7
    while pos<len(data):
        kind=data[pos+2];flags,size=struct.unpack_from('<HH',data,pos+3)
        packed=struct.unpack_from('<I',data,pos+7)[0] if flags&0x8000 else 0
        if kind==0x74:out.append((pos,size,data[pos+32:pos+32+struct.unpack_from('<H',data,pos+26)[0]]))
        pos+=size+packed
    return out
def mutate4(data,old,new,field=None):
    data=bytearray(data)
    for pos,size,name in rar4_files(data):
        if name!=old:continue
        if new is not None:
            assert len(old)==len(new);data[pos+32:pos+32+len(old)]=new
        if field:field(data,pos)
        struct.pack_into('<H',data,pos,zlib.crc32(data[pos+2:pos+size])&65535)
        return bytes(data)
    raise AssertionError(old)
def vint(data,pos):
    value=shift=0;start=pos
    while True:
        x=data[pos];pos+=1;value|=(x&127)<<shift
        if not x&128:return value,pos
        shift+=7;assert shift<64

def main():
    p=argparse.ArgumentParser();p.add_argument('--work',type=Path,required=True);p.add_argument('--java-home',type=Path);args=p.parse_args();work=args.work.resolve();work.mkdir(parents=True,exist_ok=True)
    fixtures=ROOT/'tests/fixtures/rar128'
    inputs=['native/archive/rar_extract.cpp','native/archive/rar_extract.h','native/archive/rar_jni.cpp','native/archive/unicode_fold.h','native/archive/exports.map','app/src/main/java/org/openbw/androidtest/NativeArchive.java','patches/native-rar-bounded128.patch','third_party/unrar/BUILD.json','third_party/unrar/LICENSE.txt','scripts/build_unrar.py','tests/native_rar128.cpp','tests/run_native_rar128.py']
    inputs += [str(x.relative_to(ROOT)) for x in sorted(fixtures.rglob('*')) if x.is_file()]
    before={n:sha(ROOT/n) for n in inputs}
    spec=importlib.util.spec_from_file_location('unrar',ROOT/'scripts/build_unrar.py');mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod);headers,library=mod.build_unrar('host',output=work/'unrar')
    exe=work/'rar128';command=['g++','-std=c++17','-O2','-I'+str(headers),'-I'+str(ROOT/'native/archive'),str(ROOT/'tests/native_rar128.cpp'),str(ROOT/'native/archive/rar_extract.cpp'),str(library),'-o',str(exe)];subprocess.run(command,check=True)
    if args.java_home:
        command=['g++','-std=c++17','-O2','-fPIC','-shared','-fvisibility=hidden','-I'+str(headers),'-I'+str(args.java_home/'include'),'-I'+str(args.java_home/'include/linux'),str(ROOT/'native/archive/rar_extract.cpp'),str(ROOT/'native/archive/rar_jni.cpp'),str(library),'-Wl,--version-script='+str(ROOT/'native/archive/exports.map'),'-o',str(work/'libstardroid_archive.so')];subprocess.run(command,check=True)
    passed=[];results=[];sequence=0
    def run(label,volumes,expect=True,options=(),error=None,selected=None,env=None,output=None):
        nonlocal sequence
        sequence+=1;out=output or work/('output-'+str(sequence))
        if output is None and out.exists():shutil.rmtree(out)
        out.mkdir(exist_ok=True)
        proc=subprocess.run([str(exe),str(out),*[str(x)for x in volumes],*map(str,options)],capture_output=True,text=True,timeout=60,env=env)
        lines=[x for x in proc.stdout.splitlines()if x.startswith('RESULT\t')];assert lines,(label,proc.stdout,proc.stderr);fields=lines[-1].split('\t');success=fields[1]=='1'
        assert success==expect,(label,lines[-1],proc.stderr)
        if error:assert error.lower() in fields[-1].lower(),(label,fields[-1],error)
        if expect and selected is not None:
            actual={str(x.relative_to(out)):sha(x)for x in out.rglob('*')if x.is_file()};assert actual==selected,(label,actual,selected)
        if not expect and output is None:assert not list(out.iterdir()),(label,'partial output survived')
        passed.append(label);results.append({'test':label,'success':success,'error':fields[-1],'expandedBytes':int(fields[6]),'writtenBytes':int(fields[7]),'progressPolls':int(fields[8])})
        return out,fields
    manifest=json.loads((fixtures/'manifest.json').read_text());expected={k:v['sha256']for k,v in manifest['payloads'].items()}
    for archive in manifest['archives']:
        paths=[fixtures/x for x in archive['volumes']];assert all(sha(fixtures/x)==h for x,h in archive['sha256'].items())
        run(archive['name']+' exact payloads',paths,selected=expected)
    solid=[fixtures/x for x in next(x for x in manifest['archives']if x['name']=='rar5-solid-volume')['volumes']]
    run('solid selective streaming verifies discarded entries',solid,options=['--select','.sc'],selected={k:v for k,v in expected.items()if '.sc' in k})
    for cutoff in [0,1,16001]:run('cancel at '+str(cutoff),solid,False,['--cancel-at',cutoff],error='cancelled')
    run('declared file bound',[fixtures/'rar5.rar'],False,['--max-file',100],error='limit')
    run('aggregate expanded bound',[fixtures/'rar5.rar'],False,['--max-file',16000,'--max-expanded',16050],error='limit')
    run('entry-count bound',[fixtures/'rar5.rar'],False,['--max-entries',2],error='too many')
    run('ignored oversized file still bounded',[fixtures/'rar5.rar'],False,['--select','.sc','--max-file',100],error='limit')
    run('missing final volume',solid[:-1],False,error='Missing RAR part')
    run('missing middle volume',[solid[0],*solid[2:]],False,error='Missing RAR part')
    run('missing first volume',solid[1:],False,error='first RAR part')
    run('extra unrelated volume',[fixtures/'rar5.rar',fixtures/'rar4.rar'],False,error='do not belong')
    safety=json.loads((fixtures/'safety-manifest.json').read_text())
    for archive in safety['archives']:
        assert sha(fixtures/archive['file'])==archive['sha256']
        if archive['name'] in ['stored-seed','hierarchy-seed','large-dictionary']:continue
        run(archive['name'],[fixtures/archive['file']],False)
    mutations=work/'mutations';mutations.mkdir(exist_ok=True)
    def mutated(name,data):
        p=mutations/(name+'.rar');p.write_bytes(data);return[p]
    seed=(fixtures/'stored-seed.rar').read_bytes()
    for name,path in [('traversal',b'../x.scx'),('absolute',b'/abc.scx'),('drive',b'C:/x.scx'),('repeat-slash',b'a//x.scx'),('dot-component',b'./xx.scx'),('backslash-traversal',b'..\\x.scx')]:
        run(name,mutated(name,mutate4(seed,b'safe.scx',path)),False)
    run('NUL filename rejected',mutated('nul-name',mutate4(seed,b'safe.scx',b'bad\0.scx')),False)
    for kind,mode in [('device',0o020600),('socket',0o140600),('fifo',0o010600)]:
        run(kind,mutated(kind,mutate4(seed,b'safe.scx',None,lambda d,p:struct.pack_into('<I',d,p+28,mode))),False,error='special')
    hierarchy=(fixtures/'hierarchy-seed.rar').read_bytes()
    conflict=mutate4(hierarchy,b'Topx',b'Fold')
    run('file ancestor conflict even ignored',mutated('ancestor',conflict),False,['--select','.scx'],error='conflict')
    # Move the stored file blocks to put the parent file after its child.
    blocks=rar4_files(conflict);start=blocks[0][0];chunks=[]
    for pos,size,name in blocks:
        packed=struct.unpack_from('<I',conflict,pos+7)[0]
        if struct.unpack_from('<I',conflict,pos+28)[0]&0o170000!=0o040000:chunks.append(conflict[pos:pos+size+packed])
    end=blocks[-1][0]+blocks[-1][1]+struct.unpack_from('<I',conflict,blocks[-1][0]+7)[0]
    reversed_conflict=conflict[:start]+b''.join(reversed(chunks))+conflict[end:]
    run('file ancestor conflict reverse order',mutated('ancestor-reversed',reversed_conflict),False,['--select','.scx'],error='conflict')
    corrupt=bytearray(seed);where=corrupt.index(b'RAR128-CRC-PAYLOAD');corrupt[where]^=1
    run('stored payload CRC failure',mutated('crc',corrupt),False,error='checksum')
    run('ignored payload CRC failure',mutated('crc-ignored',corrupt),False,['--select','.rep'],error='checksum')
    for base in ['rar4.rar','rar5.rar','rar4-solid.rar','rar5-solid.rar']:
        data=(fixtures/base).read_bytes()
        for cut in [1,7,100]:run(base+' truncated '+str(cut),mutated(base+'cut'+str(cut),data[:-cut]),False)
    run('SFX rejected',mutated('sfx',b'MZ'+b'\0'*128+seed),False,error='Self-extracting')
    run('invalid archive magic',mutated('notrar',b'not a RAR file'),False,error='plain RAR')
    # Increase the RAR5 compression-header dictionary exponent, keeping the
    # integer byte width unchanged and correcting the header CRC only.
    data=bytearray((fixtures/'large-dictionary.rar').read_bytes());pos=8
    while pos<len(data):
        size,after=vint(data,pos+4);end=after+size;kind,at=vint(data,after);flags,at=vint(data,at);extra=packed=0
        if flags&1:extra,at=vint(data,at)
        if flags&2:packed,at=vint(data,at)
        if kind==2:
            fileflags,at=vint(data,at);_,at=vint(data,at);_,at=vint(data,at)
            if fileflags&2:at+=4
            if fileflags&4:at+=4
            info,tail=vint(data,at);info=(info&~(31<<10))|(12<<10);encoded=[]
            while info>127:encoded.append((info&127)|128);info>>=7
            encoded.append(info);assert len(encoded)==tail-at
            data[at:tail]=bytes(encoded);struct.pack_into('<I',data,pos,zlib.crc32(data[pos+4:end]));break
        pos=end+packed
    run('512MiB dictionary rejected before decode',mutated('dictionary',data),False,error='dictionary')
    sentinel=work/'sentinel';sentinel.mkdir(exist_ok=True);(sentinel/'keep').write_bytes(b'keep')
    run('nonempty output untouched',[fixtures/'rar5.rar'],False,error='empty',output=sentinel);assert(sentinel/'keep').read_bytes()==b'keep'
    symlink=work/'symlink-output'
    if symlink.is_symlink():symlink.unlink()
    symlink.symlink_to(sentinel,target_is_directory=True)
    run('symlink output untouched',[fixtures/'rar5.rar'],False,error='links',output=symlink);assert(sentinel/'keep').read_bytes()==b'keep'
    inputlink=work/'symlink.rar'
    if inputlink.is_symlink():inputlink.unlink()
    inputlink.symlink_to(fixtures/'rar5.rar');run('symlink input rejected',[inputlink],False,error='links')
    fault=work/'fault.c';fault.write_text('#include <errno.h>\n#include <unistd.h>\nint fsync(int fd){errno=EIO;return -1;}\n');subprocess.run(['cc','-shared','-fPIC',str(fault),'-o',str(work/'fault.so')],check=True)
    run('fsync failure leaves no partial files',[fixtures/'rar5.rar'],False,error='saving',env={**os.environ,'LD_PRELOAD':str(work/'fault.so')})
    assert before=={n:sha(ROOT/n)for n in inputs},'Sources changed during verification'
    report={'passed':True,'tests':len(passed),'testCases':passed,'results':results,'sourceSha256':before,'dependencyArchiveSha256':json.loads((ROOT/'third_party/unrar/BUILD.json').read_text())['sha256'],'scope':'Actual production C++ RAR4/RAR5 stream extraction, solid/selected/discarded CRC, volume completeness, Unicode/case/hierarchy paths, encryption and links, decoded-byte/dictionary/count limits, cancellation, corruption, truncation, and durable-write failure cleanup. Synthetic redistributable archives only; JNI/provider integration validated separately.'}
    (ROOT/'validation/native-rar128.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':True,'tests':len(passed),'hostJni':str(work/'libstardroid_archive.so')}))
if __name__=='__main__':main()
