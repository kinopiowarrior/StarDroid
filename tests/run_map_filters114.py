#!/usr/bin/env python3
"""Validate real Blood Bath, disjoint UMS/EUD filters and installed113 cache migration.

The caller supplies unmodified maps; original map bytes stay in ignored build
output and are never embedded in the source distribution.
"""
from pathlib import Path
import argparse, hashlib, json, re, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--blood-bath',type=Path,required=True)
    p.add_argument('--eud-map',type=Path,required=True)
    p.add_argument('--java-home',type=Path)
    p.add_argument('--extractor',type=Path)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/map-filters114')
    p.add_argument('--report',type=Path,default=ROOT/'validation/map-filters114.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);a.report.unlink(missing_ok=True)
    assert re.search(r'versionCode\s+114\b',(ROOT/'app/build.gradle').read_text()),'Expected app114'
    src=ROOT/'app/src/main/java/org/openbw/androidtest'
    files=[src/(n+'.java')for n in ('GameLanguage','NativeMapInfo','NativeMapCheck','NativeMapCatalog113','NativeMaps')]+[ROOT/'tests/MapCatalog114Test.java',ROOT/'tests/UmsMapInfo89Test.java',ROOT/'tests/native_mission_extract.cpp',ROOT/'tests/map_filters114_sources.json',Path(__file__)]
    before={str(f.relative_to(ROOT)):sha(f)for f in files};inputs={str(f.resolve()):sha(f)for f in (a.blood_bath,a.eud_map)};steps=[]
    def run(name,args):
        start=time.monotonic();r=subprocess.run(list(map(str,args)),capture_output=True,text=True);log=out/(name+'.log');log.write_text(r.stdout+r.stderr);steps.append(dict(name=name,exitCode=r.returncode,seconds=round(time.monotonic()-start,3),logSha256=sha(log)));print(r.stdout+r.stderr,end='');r.check_returncode();return r.stdout
    extractor=a.extractor
    if extractor is None:
        extractor=out/'extract-map';run('compile-extractor',['g++','-std=c++17','-O0','-I',ROOT/'native-engine',ROOT/'tests/native_mission_extract.cpp','-o',extractor])
    inputs[str(extractor.resolve())]=sha(extractor)
    blood=out/'blood-bath.chk';eud=out/'eud.chk'
    run('extract-blood-bath',[extractor,a.blood_bath,r'staredit\scenario.chk',blood]);run('extract-eud',[extractor,a.eud_map,r'staredit\scenario.chk',eud])
    expected=json.loads((ROOT/'tests/map_filters114_sources.json').read_text())['bloodBath']
    assert sha(a.blood_bath)==expected['mapSha256'] and sha(blood)==expected['chkSha256'],'Blood Bath reference fixture differs'
    bridge=out/'NativeBridge.java';bridge.write_text('package org.openbw.androidtest; final class NativeBridge {static byte[] archiveText(String p){return null;}}\n')
    exe=lambda n:a.java_home/'bin'/n if a.java_home else n
    run('javac',[exe('javac'),'--release','8','-encoding','UTF-8','-d',out/'classes',bridge,*files[:7]])
    result=run('catalog',[exe('java'),'-Xmx256m','-cp',out/'classes','org.openbw.androidtest.MapCatalog114Test',blood,eud])
    retained=run('retained-metadata89',[exe('java'),'-cp',out/'classes','org.openbw.androidtest.UmsMapInfo89Test'])
    catalog=json.loads(next(line[len('CATALOG_RESULT '):]for line in result.splitlines()if line.startswith('CATALOG_RESULT ')))
    stable=all(sha(ROOT/n)==v for n,v in before.items());inputsStable=all(sha(n)==v for n,v in inputs.items())
    report=dict(build=114,passed=catalog['passed'] and stable and inputsStable,sourceSha256=before,inputSha256=inputs,sourcesUnchangedDuringRun=stable,inputsUnchangedDuringRun=inputsStable,physicalAndroid=False,bloodBath=expected,extractedScenarioSha256={'bloodBath':sha(blood),'eud':sha(eud)},catalog=catalog,retainedMetadata=retained.strip(),steps=steps,limits=['Actual Blood Bath archive is unchanged and is a reference copy, not proof of every user-edited variant.','Production metadata, import, persistent catalog, sorting and deletion execute on the host JVM. No physical Android or map-playthrough claim.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');assert report['passed']
if __name__=='__main__':main()
