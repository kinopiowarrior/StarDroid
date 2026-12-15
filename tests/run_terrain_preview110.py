#!/usr/bin/env python3
"""Compile real Java terrain preview classes and check native-recipe parity."""
from pathlib import Path
import argparse, hashlib, json, os, re, subprocess

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def table(header,kind,era):
    body=re.search(r'static const '+kind+r' '+('groups' if kind=='group' else 'megatiles')+'_'+str(era)+r'\[\] = \{(.*?)\n\};',header,re.S).group(1)
    return [[int(x) for x in re.findall(r'\d+',line)] for line in body.splitlines() if line.startswith('{')]

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--classic',type=Path,required=True,help='Caller-owned extracted cv5/vx4/vr4/wpe files for all eight tilesets')
    p.add_argument('--java-home',type=Path,default=Path(os.environ['JAVA_HOME']) if os.environ.get('JAVA_HOME') else None)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/terrain-preview110')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    generated=out/'src';classes=out/'classes';vectors=out/'vectors';vectors.mkdir(exist_ok=True)
    stubs={
      'android/util/Base64.java':'package android.util; public final class Base64 {public static final int DEFAULT=0; public static byte[] decode(String value,int flags){return java.util.Base64.getDecoder().decode(value);}}',
      'android/graphics/Bitmap.java':'package android.graphics; public final class Bitmap {public static final class Config {public static final Config ARGB_8888=new Config();} public int[] pixels; public int width,height; public static Bitmap createBitmap(int[] p,int w,int h,Config c){Bitmap b=new Bitmap();b.pixels=p.clone();b.width=w;b.height=h;return b;}}',
      'org/openbw/androidtest/NativeBridge.java':'package org.openbw.androidtest; import java.nio.file.*; final class NativeBridge {static Path root;static byte[] asset(int slot,String name){try{return Files.readAllBytes(root.resolve(name.substring(name.lastIndexOf(\'/\')+1)));}catch(Exception e){throw new RuntimeException(e);}}}',
      'org/openbw/androidtest/NativeArt.java':'package org.openbw.androidtest; final class NativeArt {static int u16(byte[] b,int p){return (b[p]&255)|((b[p+1]&255)<<8);}}',
      'org/openbw/androidtest/NativeMapInfo.java':'package org.openbw.androidtest; import java.util.*; final class NativeMapInfo {Map<String,byte[]> sections;int width,height;static NativeMapInfo parse(byte[] b){throw new UnsupportedOperationException();}}'
    }
    for name,code in stubs.items():
        path=generated/name;path.parent.mkdir(parents=True,exist_ok=True);path.write_text(code+'\n')
    header_path=ROOT/'native-engine/terrain_compat110.h';header=header_path.read_text()
    names=['badlands','platform','install','ashworld','jungle','desert','ice','twilight']
    inputs={}
    import struct
    for era,name in enumerate(names):
        files={ext:a.classic/(name+'.'+ext) for ext in ['cv5','vx4','vr4','wpe']}
        inputs.update({str(path.resolve()):sha(path) for path in files.values()})
        vf_path=a.classic/(name+'.vf4');inputs[str(vf_path.resolve())]=sha(vf_path)
        cv,vx,vr,wpe=[files[k].read_bytes() for k in ['cv5','vx4','vr4','wpe']]
        groups=table(header,'group',era);megas=table(header,'megatile',era)
        classic_groups=len(cv)//52;classic_megas=len(vx)//32
        def pixel(image):
            color=vr[(image//2)*64+55]
            return 0xff000000|(wpe[color*4]<<16)|(wpe[color*4+1]<<8)|wpe[color*4+2]
        base=[0xff000000]*32768
        for raw in range(classic_groups*16):
            mega=struct.unpack_from('<H',cv,raw//16*52+20+(raw%16)*2)[0]
            image=struct.unpack_from('<H',vx,mega*32)[0]
            base[raw]=pixel(image)
        expected=base.copy();positive=-1;empty=0
        if era!=2:
            for row in groups:
                group,flags,*indices=row
                assert len(indices)==16
                if group<classic_groups:empty=group*16
                for sub,mega in enumerate(indices):
                    image=megas[mega-classic_megas][16] if mega>=classic_megas else struct.unpack_from('<H',vx,mega*32)[0]
                    raw=group*16+sub;expected[raw]=pixel(image)
                    if positive<0 and group>=classic_groups and mega and not (era==7 and raw in [29687,30145,30388,30883,31122]):positive=raw
        (vectors/(name+'-base.bin')).write_bytes(struct.pack('<32768I',*base))
        (vectors/(name+'-modern.bin')).write_bytes(struct.pack('<32768I',*expected))
        (vectors/(name+'.txt')).write_text(f'{positive} 32 {empty}\n')
    vectors_before={str(p.resolve()):sha(p) for p in vectors.iterdir()}
    engine_version=int(re.search(r'constexpr uint32_t ENGINE=(\d+);',(ROOT/'native/replay.h').read_text()).group(1));assert engine_version==110
    production=[SRC/'NativeTerrain110.java',SRC/'NativeMapPreview.java']
    tests=[ROOT/'tests/TestTerrainPreview110.java',Path(__file__)]
    source_hashes={str(path.relative_to(ROOT)):sha(path) for path in production+tests+[header_path,ROOT/'native/replay.h']}
    javac=str(a.java_home/'bin/javac') if a.java_home else 'javac';java=str(a.java_home/'bin/java') if a.java_home else 'java'
    commands=[[javac,'-encoding','UTF-8','-d',str(classes),*[str(generated/name) for name in stubs],*[str(path) for path in production],str(tests[0])],
      [java,'-cp',str(classes),'org.openbw.androidtest.TestTerrainPreview110',str(a.classic.resolve()),str(vectors)]]
    logs=[]
    for command in commands:
        result=subprocess.run(command,text=True,capture_output=True)
        logs.append(result.stdout+result.stderr)
        if result.returncode:
            (out/'run.log').write_text('\n'.join(logs));raise SystemExit(result.stdout+result.stderr)
    (out/'run.log').write_text('\n'.join(logs));print(logs[-1],end='')
    receipt=json.loads(next(line[7:] for line in logs[-1].splitlines() if line.startswith('RESULT ')))
    receipt.update(scope='Actual Java map-preview classes with host Android stubs; native-recipe palette parity and mode/cache checks. Not physical Android testing.',production_and_tests_sha256=source_hashes,inputs_sha256=inputs,vector_sha256={p.name:sha(p) for p in vectors.iterdir()},run_log_sha256=sha(out/'run.log'))
    for path,value in source_hashes.items():assert sha(ROOT/path)==value,'Source changed during Java test'
    assert all(sha(Path(p))==v for p,v in inputs.items()),'Inputs changed during Java test'
    assert all(sha(Path(p))==v for p,v in vectors_before.items()),'Generated test vectors changed during Java test'
    receipt.update(build=110,testedBuild=110,subsystemOnly=True,sourceDeclaredEngineVersion=engine_version,sourceSha256=source_hashes,inputSha256=inputs,generatedInputSha256=vectors_before,commands=commands,sourcesUnchangedDuringRun=True,inputsUnchangedDuringRun=True,generatedInputsUnchangedDuringRun=True)
    dest=ROOT/'validation/terrain-preview110.json';dest.write_text(json.dumps(receipt,indent=2)+'\n')
    print(str(dest))

if __name__=='__main__':main()
