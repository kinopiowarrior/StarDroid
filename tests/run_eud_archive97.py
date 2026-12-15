#!/usr/bin/env python3
"""Check portable EUD archive metadata against original MPQs and unchanged decoder."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, re, struct, subprocess, sys

ROOT=Path(__file__).resolve().parents[1]
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-engine',type=Path,default=ROOT/'native-engine')
    p.add_argument('--corpus-dir',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'validation/eud-archive97.json')
    a=p.parse_args();out=ROOT/'build-native/eud97-archive';out.mkdir(parents=True,exist_ok=True)
    sources=[Path(__file__).resolve(),ROOT/'tests/native_eud_archive97.cpp',ROOT/'native-engine/web/eud_archive95.h',
             ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'tests/run_mpq92.py',ROOT/'tests/run_mpq97.py']
    baseline=sorted(a.baseline_engine.resolve().glob('*.h'))
    before={str(x):sha(x) for x in sources+baseline}
    manifest=json.loads((ROOT/'tests/eud_maps97_sources.json').read_text())
    maps=[];originals={}
    for entry in manifest:
        if not entry.get('id'):continue
        path=a.corpus_dir.resolve()/entry['filename'];digest=sha(path)
        assert digest==entry['sha256'],path
        originals[str(path)]=digest;maps.append((path,entry['id'],'original'))
    assert len(maps)==10
    sys.path.insert(0,str(ROOT/'scripts'));sys.path.insert(0,str(ROOT/'tests'))
    from rebuild_mission_mpq import cipher,hash_name
    from run_mpq92 import archive
    from run_mpq97 import protected as protected_archive
    for prefix in (0,512,1024):
        for protected in (False,True):
            path=out/f'fixture-{prefix}-{int(protected)}.mpq'
            path.write_bytes(archive(bytes(range(256))*41,True,True,prefix,prefix>0,
                                     shift=0xab03 if protected else 3,
                                     high_counts=0xf0000000 if protected else 0))
            maps.append((path,path.stem,'generated'))
    for before_file in (False,True):
        path=out/f'wrapped-{int(before_file)}.mpq';path.write_bytes(protected_archive(bytes(range(81)),before=before_file,compressed_size=0xffffffff));maps.append((path,path.stem,'generated'))
    exe=out/'verify';command=[os.environ.get('CXX','g++'),'-std=c++17','-O2','-I',str(a.baseline_engine.resolve()),
                             str(ROOT/'tests/native_eud_archive97.cpp'),'-o',str(exe)]
    subprocess.run(command,check=True);exe.chmod(exe.stat().st_mode|0o111)
    cmd=[str(exe),str(out),*[str(x[0]) for x in maps]]
    result=subprocess.run(cmd,text=True,capture_output=True,timeout=90)
    (out/'verify.log').write_text(result.stdout+result.stderr)
    assert result.returncode==0,result.stdout+result.stderr
    rows=[]
    for index,(path,name,kind) in enumerate(maps):
        raw=path.read_bytes();blob=(out/f'archive-{index}.bin').read_bytes()
        offset=struct.unpack_from('<Q',blob,24)[0]
        h=raw[offset:offset+32];hashoff,blockoff,hashcount,blockcount=struct.unpack_from('<IIII',h,16)
        hashcount&=0x0fffffff;blockcount&=0x0fffffff
        hashoff=(offset+hashoff)&0xffffffff;blockoff=(offset+blockoff)&0xffffffff
        expected_hash=bytes(cipher(raw[hashoff:hashoff+hashcount*16],hash_name('(hash table)',3)))
        expected_block=bytes(cipher(raw[blockoff:blockoff+blockcount*16],hash_name('(block table)',3)))
        assert blob[32:64]==h and blob[64:64+hashcount*16]==expected_hash and blob[64+hashcount*16:]==expected_block,name
        rows.append(dict(id=name,kind=kind,archiveSha256=sha(path),metadataSha256=hashlib.sha256(blob).hexdigest(),
                         archiveOffset=offset,metadataBytes=len(blob),hashCount=hashcount,blockCount=blockcount,
                         independentlyDecodedHeaderAndAllTableBytesMatch=True))
    unchanged=all(sha(Path(x))==v for x,v in before.items())
    originals_unchanged=all(sha(Path(x))==v for x,v in originals.items())
    report=dict(build=97,passed=unchanged and originals_unchanged,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                scope='Read-only virtual Storm metadata; exact original header and decrypted hash/block bytes, including freeze layout with block offset zero. No protected-map gameplay claim.',
                nativeChecks=int(re.search(r'PASS (\d+)',result.stdout).group(1)),
                nativeLog=result.stdout,independentPythonDecoderArchives=len(rows),
                originalArchivesUnchanged=originals_unchanged,sourceUnchangedDuringRun=unchanged,
                sourceSha256=before,inputSha256=originals,binarySha256=sha(exe),commands=[command,cmd],results=rows)
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({k:report[k]for k in ('passed','nativeChecks','independentPythonDecoderArchives','sourceUnchangedDuringRun','originalArchivesUnchanged')},indent=2))
    return 0 if report['passed'] else 1

if __name__=='__main__':raise SystemExit(main())
