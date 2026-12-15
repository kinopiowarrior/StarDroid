#!/usr/bin/env python3
"""Execute production map import state, worker, file handling and Activity routes.

Activity rendering/provider primitives are host doubles. Native MPQ admission is
tested by native suites; this harness tests Java routing and lifetime semantics.
"""
from pathlib import Path
import argparse, hashlib, json, os, re, shutil, subprocess
from run_map_details92 import method, extract_method

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
OUT=ROOT/'build-native/map-import92'

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--java-home',type=Path,default=Path(os.environ['JAVA_HOME']) if os.environ.get('JAVA_HOME') else None)
    args=p.parse_args();OUT.mkdir(parents=True,exist_ok=True)
    testdir=OUT/'org/openbw/androidtest';testdir.mkdir(parents=True,exist_ok=True)
    activity=(SRC/'MainActivity.java').read_text()
    selected=['pickNativeMap','watchMapImport','showMapImportMenu','onResume']
    methods='\n\n'.join(method(activity,name) for name in selected)
    refresh=extract_method(activity,re.search(r'^  private final Runnable mapImportRefresh',activity,re.M))+';'
    branch=extract_method(activity,re.search(r'^    if \(request == PICK_MAP\)',activity,re.M))
    template=(ROOT/'tests/MapImportActivity92Test.java.in').read_text()
    generated=testdir/'MapImportActivity92Test.java'
    generated.write_text(template.replace('/* ACTIVITY_METHODS */',methods).replace('/* REFRESH_FIELD */',refresh).replace('/* MAP_RESULT */',branch))
    routing={
        'pickerMapBranchNeverShowsOptions':'showHome()' not in branch,
        'creationRestoresMapImportFirst':'if(MapImportState.snapshot()!=null && ready())showMapImportMenu();' in method(activity,'onCreate'),
        'destructionCancelsRefresh':'root.removeCallbacks(mapImportRefresh);' in method(activity,'onDestroy'),
        'destructionLetsQueuedWorkerFinish':'io.shutdown();' in method(activity,'onDestroy') and 'shutdownNow' not in method(activity,'onDestroy'),
        'originStoredAcrossPickerRecreation':'map-import-multiplayer' in method(activity,'onSaveInstanceState') and 'map-import-expansion' in method(activity,'onSaveInstanceState'),
        'completionDoesNotDependOnUi':'GameDataOperation.finish(' in (SRC/'MapImportTask.java').read_text(),
    }
    if not all(routing.values()):raise RuntimeError('Activity lifetime route missing: '+repr(routing))
    production=[SRC/(n+'.java') for n in ['NativeMaps','GameDataOperation','MapImportState','MapImportTask']]
    fixtures=[ROOT/'tests/MapFiles92Test.java',ROOT/'tests/MapImport92Test.java',ROOT/'tests/MapImportActivity92Test.java.in']
    tracked=production+fixtures+[SRC/'MainActivity.java',Path(__file__),ROOT/'tests/run_map_details92.py']
    def hashes():return {str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in tracked}
    before=hashes()
    java=args.java_home/'bin/java' if args.java_home else Path(shutil.which('java'))
    javac=args.java_home/'bin/javac' if args.java_home else Path(shutil.which('javac'))
    classes=OUT/'classes';classes.mkdir(exist_ok=True)
    subprocess.run([str(javac),'-encoding','UTF-8','--release','8','-d',str(classes),*map(str,production),str(fixtures[0]),str(fixtures[1]),str(generated)],check=True)
    results=[]
    for name in ['MapImport92Test','MapImportActivity92Test']:
        run=subprocess.run([str(java),'-cp',str(classes),'org.openbw.androidtest.'+name],capture_output=True,text=True,timeout=120)
        print(run.stdout+run.stderr,end='',flush=True)
        results.append({'suite':name,'exitCode':run.returncode,'stdout':run.stdout,'stderr':run.stderr})
    after=hashes();unchanged=before==after
    report={'passed':unchanged and all(r['exitCode']==0 for r in results),'results':results,'sourceSha256':after,'inputsUnchangedDuringExecution':unchanged,'sourceRoutingChecks':routing,'limitations':['Host Java execution; no physical Android provider, Activity or keyboard session','MainActivity production methods execute with view/provider/executor doubles','Map admission validator uses deterministic fixture bytes; real MPQ/UMS admission belongs to native suites','Process death is distinct from Activity recreation; Java process-wide state survives recreation, not process termination']}
    (ROOT/'validation/map-import92.json').write_text(json.dumps(report,indent=2)+'\n')
    if not report['passed']:raise SystemExit(1)

if __name__=='__main__':main()
