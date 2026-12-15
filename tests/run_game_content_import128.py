#!/usr/bin/env python3
"""Exercise actual ZIP/RAR imports, content validation and journal recovery using authored fixtures."""
import argparse,hashlib,json,os,shutil,subprocess,tempfile,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
JAVA_NAMES=['ArchiveImports','NativeArchive','ZipImportBounds','ProjectFiles','CampaignCatalog','CampaignData','CinematicCatalog','InterfaceData','MissionBundle','GameContent','ContentImportTransaction','GameContentImport','StoryData','MusicData','NativeData','NativeMapArchive','NearbyProtocol']
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--jdk',type=Path,default=Path(os.environ['JAVA_HOME']) if os.environ.get('JAVA_HOME') else None)
    ap.add_argument('--json-jar',type=Path,required=True);ap.add_argument('--native-library',type=Path,required=True)
    ap.add_argument('--classic-data',type=Path,help='Optional caller-owned StarCraft.mpq and BroodWar.mpq; never copied into source')
    ap.add_argument('--output',type=Path,default=ROOT/'build-native/game-content128');ap.add_argument('--report',type=Path,default=ROOT/'validation/game-content-import128.json')
    a=ap.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    javac=str(a.jdk/'bin/javac') if a.jdk else shutil.which('javac');java=str(a.jdk/'bin/java') if a.jdk else shutil.which('java')
    if not javac or not java:ap.error('Supply --jdk or put Java tools on PATH')
    files=['app/src/main/java/org/openbw/androidtest/'+n+'.java' for n in JAVA_NAMES]
    files+=['tests/ContentImportTransaction128Harness.java','tests/GameContentImport128Harness.java','tests/create_content_import128.py','tests/run_game_content_import128.py']
    fixtures=ROOT/'tests/fixtures/content128';files += [str(p.relative_to(ROOT)) for p in sorted(fixtures.iterdir()) if p.is_file()]
    def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
    def snapshot():return {name:sha(ROOT/name) for name in files}
    before=snapshot();steps=[]
    def run(name,args):
        start=time.monotonic();p=subprocess.run(list(map(str,args)),cwd=ROOT,capture_output=True,text=True,timeout=1200)
        if p.returncode:raise RuntimeError(name+' failed:\n'+p.stdout[-5000:]+'\n'+p.stderr[-5000:])
        results=[json.loads(line[7:]) for line in p.stdout.splitlines() if line.startswith('RESULT ')]
        steps.append({'name':name,'seconds':round(time.monotonic()-start,3),'results':results})
        print(name,results or 'PASS',flush=True);return results[-1] if results else None
    classes=out/'classes';classes.mkdir(exist_ok=True)
    run('compile production importers',[javac,'-source','8','-target','8','-cp',a.json_jar,'-d',classes,*[ROOT/f for f in files if f.endswith('.java')]])
    prefix=[java,'-ea','-Djava.library.path='+str(a.native_library.resolve().parent),'-cp',str(classes)+os.pathsep+str(a.json_jar.resolve())]
    with tempfile.TemporaryDirectory(prefix='content128-',dir=out) as tmp:
        tmp=Path(tmp)
        transaction=run('rollback, process interruption and active-import recovery',prefix+['org.openbw.androidtest.ContentImportTransaction128Harness',tmp/'transaction'])
        integration=run('ZIP and real JNI RAR content imports',prefix+['org.openbw.androidtest.GameContentImport128Harness',fixtures,tmp/'synthetic',tmp/'cache',ROOT/'app/src/main/assets/missions'])
        real=None
        if a.classic_data:
            real_fixtures=tmp/'real-fixtures';real_fixtures.mkdir()
            for name in ('StarCraft.mpq','BroodWar.mpq'):(real_fixtures/name).symlink_to((a.classic_data/name).resolve())
            shutil.copyfile(fixtures/'StarDroid-Interface.zip',real_fixtures/'StarDroid-Interface.zip')
            (real_fixtures/'cases.json').write_text(json.dumps([
                {'name':'caller-owned StarCraft campaign MPQ','select':['StarCraft.mpq'],'success':True,'targets':['StarDroid-Terran01.zip','StarDroid-Music.zip','StarDroid-Story.zip','StarDroid-Cinematics.zip','StarDroid-Interface.zip'],'preserveInterface':True},
                {'name':'caller-owned BroodWar campaign MPQ','select':['BroodWar.mpq'],'success':True,'targets':['StarDroid-Expprotoss01.zip','StarDroid-Music-BroodWar.zip','StarDroid-Story-BroodWar.zip','StarDroid-Cinematics-BroodWar.zip']}]))
            real=run('caller-owned campaign MPQs through normalizer and transaction',prefix+['org.openbw.androidtest.GameContentImport128Harness',real_fixtures,tmp/'real',tmp/'cache',ROOT/'app/src/main/assets/missions'])
    if snapshot()!=before:raise RuntimeError('Import sources or fixtures changed during validation')
    report={'passed':True,'scope':'Actual Java normalizer and native RAR JNI through production content dispatch/validation/transaction. Authored fixtures; optional caller-owned full campaign MPQs are not redistributed.','sourceSha256':before,'nativeLibrarySha256':sha(a.native_library),'jsonJarSha256':sha(a.json_jar),'transaction':transaction,'integration':integration,'actualCampaignData':real,'steps':steps}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
