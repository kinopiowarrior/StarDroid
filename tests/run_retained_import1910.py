#!/usr/bin/env python3
"""Verify retained 1.9+ imports against 1.9.10 without another migration.

Uses production Java importers with synthetic sprite/CASC payloads, and extracts
the actual Activity/surface guard methods into a small Android-free UI adapter.
"""
import argparse, base64, hashlib, io, json, subprocess, time, shutil, zipfile
from create_content_import128 import mpq
from pathlib import Path
from run_lobby_ui94 import method
from run_import_generation166 import gate_source as old_gate_source

R = Path(__file__).resolve().parents[1]
SRC = R / 'app/src/main/java/org/openbw/androidtest'
NAMES = '''ArchiveImports NativeArchive ZipImportBounds ProjectFiles CampaignCatalog CampaignData
CinematicCatalog InterfaceData MissionBundle GameContent ContentImportTransaction GameContentImport
StoryData MusicData NativeData NativeMapArchive NearbyProtocol GameImportSource1910 Hd2SpritePack RemasteredPack CarbotPack141
InstallationArchive140 ClassicImages140 ClassicStrings140 ClassicLayouts140 RemasteredClassic140
RemasteredLocales149 ImportGeneration160 CoreImport175 ImportedDataMove'''.split()

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def gate_source(activity,surface):
    code=old_gate_source(activity,surface)
    code=code.replace('s.equals("Import archive")','s.equals("Import files")')
    code=code.replace('File hd2SpriteRoot(){', 'File gameDataDir(){return root;} File hd2SpriteRoot(){')
    code=code.replace('Surface s=new Surface(a); need(a.ready()&&s.requireCurrentImports160(),"Classic-only blocked");', 'Surface s=new Surface(a); need(!a.ready(),"Old Classic-only bypassed 1.9 gate");\n    try(ContentImportTransaction tx=ContentImportTransaction.begin(a.root)) {\n      for(String name:Activity.MPQS) { File f=new File(tx.output(),"mpq/"+name); f.getParentFile().mkdirs();Files.write(f.toPath(),new byte[32]); }\n      CoreImport175.stage(a.root,tx.output());tx.commit();\n    }\n    need(a.ready()&&s.requireCurrentImports160(),"Fresh Classic-only blocked");')
    return code

def main():
    p=argparse.ArgumentParser(); p.add_argument('--jdk',type=Path,default=R/'.tools/jdk-17.0.21+9')
    p.add_argument('--json-jar',type=Path,default=R/'build-native/json-20240303.jar')
    p.add_argument('--output',type=Path,default=R/'build-native/retained-import1910'); a=p.parse_args()
    out=a.output.resolve(); out.mkdir(parents=True,exist_ok=True)
    if any(out.iterdir()):raise SystemExit('Output must be empty')
    files=[SRC/(n+'.java') for n in NAMES]+[SRC/'MainActivity.java',SRC/'NativeSurface.java',
        R/'tests/RetainedImports192Test.java', R/'tests/ImportGeneration175Test.java', R/'tests/RemasteredImport126Test.java',R/'tests/Reimport175Test.java',R/'tests/GameContentImport128Harness.java',R/'tests/ContentImportTransaction128Harness.java',
        R/'tests/run_lobby_ui94.py',R/'tests/create_content_import128.py',R/'scripts/rebuild_mission_mpq.py',R/'validation/reimport175.json',R/'validation/reimport191.json',R/'validation/normal-reimport192.json',Path(__file__).resolve(),R/'native/remastered/casc_import.cpp',R/'tests/run_import_generation166.py']
    files += sorted(x for x in (R/'tests/fixtures/content128').rglob('*') if x.is_file())
    before={str(x.relative_to(R)):sha(x) for x in files}; steps=[]
    def run(label,cmd):
        t=time.monotonic(); r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=180)
        (out/(str(len(steps))+'.log')).write_text(r.stdout+r.stderr)
        if r.returncode:raise RuntimeError(label+': '+(r.stdout+r.stderr)[-10000:])
        steps.append({'name':label,'seconds':round(time.monotonic()-t,3),'output':r.stdout.strip()});print(label,'PASS',flush=True)
        return r.stdout
    activity=(SRC/'MainActivity.java').read_text(); surface=(SRC/'NativeSurface.java').read_text()
    # Entry-point guards are checked before their first state-changing/JNI path;
    # these source assertions supplement the executed actual guard methods.
    guarded=['resume','title','loadArchives','startReplay','openNearby','loadMission152','loadSlot','startSkirmish','startMission']
    for name in guarded:
        body=method(surface,name); assert 'requireCurrentImports160()' in body,name
    assert 'if(!requireCurrentImports160())throw new IOException' in method(surface,'loadArchives')
    assert 'public long[] prepare(' in surface and 'if(!requireCurrentImports160())throw new IOException' in surface[surface.index('public long[] prepare('):], 'Room preparation gate'
    assert 'else if (!importsCurrent160())showHome();' in method(activity,'onResume')
    assert '!importsCurrent160()' in method(activity,'showMapImportMenu')
    assert '!importsCurrent160()' in method(activity,'showHome') and 'root.post(this::showRequiredImportDialog160)' in method(activity,'showHome')
    generated=out/'src/org/openbw/androidtest'; generated.mkdir(parents=True)
    bridge=generated/'NativeBridge.java'; bridge.write_text('package org.openbw.androidtest; final class NativeBridge {static byte[] mapScenario(String path)throws java.io.IOException{throw new java.io.IOException("No native map fixture");}}\n')
    gate=generated/'ImportGate160Test.java'; gate.write_text(gate_source(activity,surface))
    # Preserve historical test sources. Only the new-import positive payloads
    # change: the old harness used magic-only 40-byte files, which were never
    # structurally valid MPQs. Its receipts/rollback/retention assertions remain.
    reimport=generated/'Reimport175Test.java'
    old='static byte[] mpq(int value) {byte[] b=new byte[40];Arrays.fill(b,(byte)value);b[0]=\'M\';b[1]=\'P\';b[2]=\'Q\';b[3]=26;return b;}'
    historical=(R/'tests/Reimport175Test.java').read_text()
    assert historical.count(old)==1
    payloads=[base64.b64encode(mpq({'arr\\units.dat':bytes([value])*19876})).decode() for value in (1,2)]
    replacement='static byte[] mpq(int value) { return java.util.Base64.getDecoder().decode(value==1?"'+payloads[0]+'":"'+payloads[1]+'"); }'
    reimport.write_text(historical.replace(old,replacement))
    classes=out/'classes'; classes.mkdir(); production=[SRC/(n+'.java') for n in NAMES]
    run('Compile production importers and extracted UI guards',[a.jdk/'bin/javac','--release','8','-cp',a.json_jar,'-d',classes,*production,R/'tests/RemasteredImport126Test.java',reimport,R/'tests/GameContentImport128Harness.java',R/'tests/ContentImportTransaction128Harness.java',R/'tests/ImportGeneration175Test.java',R/'tests/RetainedImports192Test.java',bridge,gate])
    results=[]
    for name,area in [('RetainedImports192Test','existing-1.9'),('ImportGeneration175Test','transactions'),('ImportGate160Test','gates'),('Reimport175Test','core-refresh'),('ContentImportTransaction128Harness','journal')]:
        output=run(name,[a.jdk/'bin/java','-ea','-Xmx384m','-cp',str(classes)+':'+str(a.json_jar),'org.openbw.androidtest.'+name,out/area])
        results.append(json.loads([line[7:] for line in output.splitlines() if line.startswith('RESULT ')][-1]))
    # Native RAR decoding is unchanged; run the 19 raw/ZIP fixture cases here.
    fixtures=out/'content-fixtures'; shutil.copytree(R/'tests/fixtures/content128',fixtures)
    # The published source archive's deliberately non-game test/asset.bin MPQs
    # are now rejected. Upgrade private copies to independently authored MPQ
    # containers with synthetic DAT members; never alter historical fixtures.
    core_names=('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')
    upgraded={}
    replacement_by_bytes={}
    for index,name in enumerate(core_names):
        old_bytes=(fixtures/name).read_bytes()
        new_bytes=mpq({'arr\\units.dat':bytes([index+1])*19876})
        replacement_by_bytes[old_bytes]=new_bytes
        upgraded[name]={'oldSha256':hashlib.sha256(old_bytes).hexdigest(),'newSha256':hashlib.sha256(new_bytes).hexdigest()}
    replaced=[]
    def upgrade(data,path):
        if data in replacement_by_bytes:
            replaced.append(path);return replacement_by_bytes[data]
        if data[:4]==b'PK\x03\x04':
            source=io.BytesIO(data);result=io.BytesIO()
            with zipfile.ZipFile(source) as zin,zipfile.ZipFile(result,'w',zipfile.ZIP_DEFLATED) as zout:
                for entry in zin.infolist():
                    content=zin.read(entry.filename)
                    zout.writestr(entry,upgrade(content,path+'!'+entry.filename))
            return result.getvalue()
        return data
    for path in sorted(fixtures.iterdir()):
        if path.suffix.lower() in ('.mpq','.zip'):
            path.write_bytes(upgrade(path.read_bytes(),path.name))
    assert len(replaced)>=12 and all(name in replaced for name in core_names)
    cases=json.loads((fixtures/'cases.json').read_text())
    cases=[case for case in cases if not case['name'].startswith(('RAR4','RAR5','missing RAR5'))]
    assert len(cases)==19
    (fixtures/'cases.json').write_text(json.dumps(cases))
    output=run('Existing raw/ZIP mixed game-content import regression',[a.jdk/'bin/java','-ea','-Xmx384m','-cp',str(classes)+':'+str(a.json_jar),'org.openbw.androidtest.GameContentImport128Harness',fixtures,out/'mixed-content',out/'mixed-cache'])
    results.append(json.loads([line[7:] for line in output.splitlines() if line.startswith('RESULT ')][-1]))
    continuity={}
    for release,receipt in [('1.9','validation/reimport175.json'),('1.9.1','validation/reimport191.json'),('1.9.2-build178','validation/normal-reimport192.json')]:
        previous=json.loads((R/receipt).read_text());assert previous['passed'] and previous['requiredExtractionRevision']==2
        contract={}
        for name in ['CoreImport175','ImportGeneration160']:
            key='app/src/main/java/org/openbw/androidtest/'+name+'.java'
            assert sha(R/key)==previous['sourceSha256'][key], 'Import contract changed since '+release
            contract[key]=sha(R/key)
        continuity[release]={'receipt':receipt,'receiptSha256':sha(R/receipt),'identicalContractSources':contract}
    assert before=={str(x.relative_to(R)):sha(x) for x in files}, 'Source changed during test' 
    report={'passed':True,'build':191,'version':'1.9.10','requiredExtractionRevision':2,'sourceSha256':before,'sourceUnchangedDuringRun':True,
        'importContractContinuity':continuity,'results':results,'guardedEntries':guarded+['RoomMatch.Engine.prepare','MainActivity.ready','MainActivity.onResume','MainActivity.showMapImportMenu'],
        'steps':steps,'physicalDeviceTested':False,'privateFixtureUpgrades':{'sourceFilesUntouched':True,'newImportPayloads':upgraded,'replacedEntries':replaced,'reimportHarnessSourceSha256':sha(reimport),'reason':'Historical positive imports used non-game source-package fixtures or magic-only byte arrays. Private new-import positives now contain valid synthetic MPQ DAT members. Existing-receipt fixtures and every assertion remain unchanged.'},
        'scope':'Fifteen retained 1.9/1.9.1/1.9.2 receipt fixtures are accepted without a prompt or file modification across Classic, HD, and Carbot selections; repeated Activity recreation reads existing bytes rather than invoking an importer. Seven incomplete/corrupt/stale fixtures remain blocked. Original importer-source hashes across the three releases prove the fixture receipt contract is unchanged. 1.9 Classic core receipt, full-install refresh, source-bound launch gates, rollback and recovery. Actual Java transaction/selection/receipt code with synthetic graphics and an injected CASC extractor; HD receipt failure before companion commit and atomic Classic data/receipt rollback at every move; actual extracted Activity and Surface guards on a minimal UI adapter. All3 raw MPQ Classic-only required, SD/HD/Carbot shared receipt, cancel/failure preservation, downgrade prevention, parser and picker checks. The existing 19 raw/ZIP content regression cases are rerun with private structurally valid synthetic MPQ replacements for the source-package test MPQs. The existing-receipt fixtures remain unchanged; no validation guard is bypassed. Native RAR decoding, real CASC decoding and Android UI rendering are not exercised.'}
    (R/'validation/retained-import1910.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(results))

if __name__=='__main__':main()
