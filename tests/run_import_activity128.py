#!/usr/bin/env python3
"""Execute production import Activity routes with deterministic lifecycle/provider doubles."""
from pathlib import Path
import argparse, hashlib, json, re, shutil, subprocess
from run_map_details92 import method, extract_method
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/import-activity128.json');args=p.parse_args()
 out=args.output.resolve();assert not out.is_relative_to(ROOT);out.mkdir(parents=True,exist_ok=True)
 for name in ['classes','work']:
  if(out/name).exists():shutil.rmtree(out/name)
  (out/name).mkdir()
 activity=(SRC/'MainActivity.java').read_text()
 names=['onActivityResult','importRemasteredGraphics','graphicsChangesAllowed133','archiveProgress','busy','onResume','onDestroy','showMapImportMenu','watchMapImport','pickData','pickReplay','pickNativeMap']
 methods=[]
 for name in names:
  if name=='pickNativeMap':
   # Select the overload carrying the originating map-menu mode.
   start=activity.index('  void pickNativeMap(boolean multiplayer,boolean expansion)')
   methods.append(method(activity[start:],name))
  else:methods.append(method(activity,name))
 template=ROOT/'tests/ImportActivity128Test.java.in';generated=out/'ImportActivity128Test.java';generated.write_text(template.read_text().replace('/* METHODS */','\n\n'.join(methods)).replace('/* OPERATION_REFRESH */',extract_method(activity,re.search(r'^  private final Runnable operationRefresh',activity,re.M))+';'))
 stub=out/'NativeArchive.java';stub.write_text((ROOT/'tests/ArchiveImports128NativeStub.java.in').read_text())
 production=[SRC/(name+'.java') for name in ['ArchiveImports','ZipImportBounds','ImportDocuments','GameDataOperation','NativeMaps','MapImportState','MapImportTask','NativeReplays','NativeReplayImport']]
 tests=[ROOT/'tests/ImportDocuments128Test.java',ROOT/'tests/ArchiveImports128Test.java',*sorted((ROOT/'tests/import_documents128').rglob('*.java'))]
 tracked=production+tests+[template,SRC/'MainActivity.java',ROOT/'tests/ArchiveImports128NativeStub.java.in',Path(__file__),ROOT/'tests/run_map_details92.py']
 hashes=lambda:{str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in tracked}
 before=hashes()
 routing={
  'graphicsStatusIsUnderInstalledContent': re.search(r'text\(installed,.*\"Remastered graphics\"',method(activity,'showHome')) is not None,
  'installedGraphicsCountIsReused': 'int installedSprites = showBattlefieldSprites(panel);' in method(activity,'showHome') and method(activity,'showBattlefieldSprites').count('Hd2SpritePack.installedCount(')==1 and 'return count;' in method(activity,'showBattlefieldSprites'),
  'remasteredPickerAllowsMultiple': 'EXTRA_ALLOW_MULTIPLE' in method(activity,'pickRemasteredGraphics'),
  'remasteredPickerMentionsRar': 'ZIP or RAR' in method(activity,'pickRemasteredGraphics'),
  'remasteredUsesSharedArchiveSource': 'RemasteredPack.archiveSource(ImportDocuments.sources(' in method(activity,'importRemasteredGraphics'),
  'dataUsesSharedExtractorAndValidatedInstaller': 'ArchiveImports.prepare(' in method(activity,'importContent') and 'GameContentImport.install(' in method(activity,'importContent'),
  'creationRestoresMapImportFirst': 'if(MapImportState.snapshot()!=null && ready())showMapImportMenu();' in method(activity,'onCreate'),
  'busyHomeReturnsBeforeInstalledReaders': method(activity,'showHome').index('if(GameDataOperation.busy()) {') < method(activity,'showHome').index('showPatchVersion118(panel)') and 'return;' in method(activity,'showHome').split('if(GameDataOperation.busy()) {',1)[1].split('showPatchVersion118(panel)',1)[0],
  'recoveryFailureBlocksReady': '!dataRecoveryIssue.isEmpty()' in method(activity,'ready'),
  'onCreateSkipsDataLanguageReadWhileBusy': 'dataRecoveryIssue.isEmpty() && !GameDataOperation.busy()' in method(activity,'onCreate'),
  'mapOriginSavedAcrossPickerRecreation': 'map-import-multiplayer' in method(activity,'onSaveInstanceState') and 'map-import-expansion' in method(activity,'onSaveInstanceState'),
 }
 assert all(routing.values()),routing
 c=subprocess.run([str(args.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-d',str(out/'classes'),*map(str,production+tests),str(generated),str(stub)],capture_output=True,text=True)
 (out/'compile.log').write_text(c.stdout+c.stderr)
 if c.returncode:raise RuntimeError(c.stdout+c.stderr)
 r=subprocess.run([str(args.java_home/'bin/java'),'-Xmx256m','-cp',str(out/'classes'),'org.openbw.androidtest.ImportActivity128Test',str(out/'work')],capture_output=True,text=True,timeout=120)
 (out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr,end='');r.check_returncode();assert before==hashes(),'Source changed during validation'
 result=json.loads(next(line[7:] for line in r.stdout.splitlines() if line.startswith('RESULT ')))
 report={**result,'sourceSha256':before,'inputsUnchangedDuringExecution':True,'sourceRoutingChecks':routing,'testCases':[line[5:] for line in r.stdout.splitlines() if line.startswith('PASS ')],'scope':'Unmodified production MainActivity import dispatch, workers, pickers, progress and lifetime methods executed on host; production URI/grant, map/replay imports and ownership/state classes. UI/executor/provider primitives, native game validators, general game-data/Remastered consumers and RAR decoder are deterministic doubles. Dedicated suites validate those consumers and actual native decoder.','limitations':['No physical Android provider or Activity lifecycle session.','Activity recreation/destroyed completion simulated; process termination is not Activity recreation.','Data transaction recovery is source-checked and separately tested by the game-data transaction suite.'],'physicalAndroidTested':False}
 args.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
