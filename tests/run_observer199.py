#!/usr/bin/env python3
"""Exercise the existing Statistics route and ensure the map has no observer overlay controls."""
import argparse
import hashlib
import json
import zipfile
from pathlib import Path
import subprocess
from run_lobby_ui94 import method

ROOT=Path(__file__).resolve().parents[1]
JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'

def verify(work,jdk=None):
    work=Path(work);work.mkdir(exist_ok=True,parents=True)
    source=(JAVA/'NativeSurface.java').read_text()
    for retired in ('drawObserverPanes198','observerPaneButton198','observerPane198'):
        if retired in source:raise AssertionError('Retired overlay remains: '+retired)
    required={'draw':['drawReplayControls(c)','drawObserverControls159(c)'],'drawModal':['drawObserverStatistics159(c)'],
              'drawClassicMenu':['this::openObserverStatistics159'],'touch':['buttons.get(i)','b.rect.contains(x, y)'],
              'desktopPrimary':['gamepadWorld(desktopX,desktopY)']}
    for name, calls in required.items():
        body=method(source,name)
        for call in calls:
            if call not in body:raise AssertionError('Missing production route '+name+' '+call)
    names=('gamepadWorld','localObserver159','defeatedObserver169','spectating159','observerView159',
           'openObserverStatistics159','refreshObserverStatistics159','drawObserverControls159',
           'drawReplayControls','observerProductionName159','observerPlayerName159','drawObserverStatistics159')
    harness=work/'ObserverPanes198Harness.java'
    harness.write_text((ROOT/'tests/ObserverPanes198Harness.java.in').read_text().replace('/* METHODS */','\n'.join(method(source,n) for n in names)))
    def binary(n):return str(Path(jdk)/'bin'/n) if jdk else n
    subprocess.run([binary('javac'),'--release','8','-encoding','UTF-8','-d',work,harness,JAVA/'ObserverStats159.java'],check=True)
    return subprocess.check_output([binary('java'),'-cp',work,'org.openbw.androidtest.ObserverPanes198Harness'],text=True).strip()

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--work',type=Path,required=True);p.add_argument('--java-home',type=Path)
    p.add_argument('--report',type=Path,help='Optional JSON report of this run')
    p.add_argument('--instrumentation',type=Path,help='Optional compiled observer test APK to inspect')
    a=p.parse_args();summary=verify(a.work,a.java_home)
    report={'passed':True,'observerUi':summary,'widths':[640,768,960],
            'method':'Production replay HUD, observer HUD, map hit testing, eligibility and Statistics modal methods executed against host Canvas and native-state adapters.',
            'apkRuntimeExecution':False,
            'touchAndMouse':'Android test source dispatches touch events and desktop primary input. Physical and emulated device runs were unavailable.'}
    if a.instrumentation:
        with zipfile.ZipFile(a.instrumentation) as apk:
            dex=apk.read('classes.dex')
            if b'NativeReplayObserver198Instrumentation' not in dex:raise ValueError('Missing test class in DEX')
            if 'AndroidManifest.xml' not in apk.namelist():raise ValueError('Missing Android manifest')
        report['compiledTestApkSha256']=hashlib.sha256(a.instrumentation.read_bytes()).hexdigest()
    report['productionMethodsSha256']=hashlib.sha256(('\n'.join(method((JAVA/'NativeSurface.java').read_text(),n) for n in
        ('gamepadWorld','drawReplayControls','drawObserverControls159','openObserverStatistics159','drawObserverStatistics159'))).encode()).hexdigest()
    if a.report:a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(summary)
