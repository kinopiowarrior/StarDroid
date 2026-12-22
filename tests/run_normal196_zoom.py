#!/usr/bin/env python3
"""Execute production zoom policy, translations and actual Surface settings/input regions.

UI/native/persistence boundaries are recorded host doubles, not Android rendering.
"""
from pathlib import Path
import hashlib,json,re,subprocess
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
OUT=ROOT/'build-native/normal196-zoom'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
    OUT.mkdir(parents=True,exist_ok=True)
    paths=[ROOT/'app/build.gradle',SRC/'ZoomPolicy196.java',SRC/'NativeSurface.java',SRC/'CameraPan.java',SRC/'PortText.java',ROOT/'app/src/main/assets/native/ui-languages.tsv',Path(__file__),ROOT/'tests/ZoomPolicy196Test.java',ROOT/'tests/ZoomSurface196Test.java.in',ROOT/'tests/ZoomGestureTest.java.in',ROOT/'tests/run_lobby_ui94.py']
    before={p.relative_to(ROOT).as_posix():sha(p) for p in paths}
    s=(SRC/'NativeSurface.java').read_text()
    start=s.index('    Map<String, ?> savedZoomSettings = prefs.getAll();')
    load=s[start:s.index('    getHolder().addCallback(this);',start)]
    start=s.index('      uiLine(c, "Minimum zoom"')
    row=s[start:s.index('      option(c, "Frame rate:',start)]
    start=s.index('        double dx = (lastX - midX)')
    pinch=s[start:s.index('\n      }\n      if (action == MotionEvent.ACTION_UP)',start)]
    wheel=re.search(r'float next=zoomRange.limit\(zoom\+amount\*\.1f\);\s*if\(next!=zoom\)\{[^}]+\}',s).group()
    gamepad=re.search(r'float next=zoomRange.limit\(zoom\+\(action==GamepadControls.ZOOM_IN\?\.25f:-\.25f\)\);.*?resizeWorld\(\);saveSettings\(\);',s,re.S).group()
    restore=re.search(r'zoom=zoomRange.limit\(\(float\)info.optDouble\("zoom",1\)\);',s).group()
    regions={'LOAD':load,'ROW':row,'METHODS':method(s,'setZoomRange')+'\n'+method(s,'saveSettings')+'\n'+method(s,'zoomAt'),'PINCH':pinch,'WHEEL':wheel,'GAMEPAD':gamepad,'RESTORE':restore}
    harness=(ROOT/'tests/ZoomSurface196Test.java.in').read_text()
    for key,value in regions.items():harness=harness.replace('/* '+key+' */',value)
    h=OUT/'ZoomSurface196Test.java';h.write_text(harness)
    start=s.index('    if (action == MotionEvent.ACTION_POINTER_DOWN\n        && e.getPointerCount() > 1')
    touch=s[start:s.index('    if (action == MotionEvent.ACTION_DOWN) {',start)]
    camera='\n'.join(method(s,n) for n in ('lx','ly','panCamera','resizeWorld','zoomAt'))
    gestures=(ROOT/'tests/ZoomGestureTest.java.in').read_text()
    g=OUT/'ZoomGestureTest.java'
    g.write_text(gestures.replace('/* METHODS */',camera).replace('/* TOUCH */',touch).replace('/* WHEEL */',wheel))
    regions.update(TOUCH=touch,CAMERA=camera)
    stub=OUT/'GameLocales149.java';stub.write_text('package org.openbw.androidtest; final class GameLocales149 { static String installedText(String text){return null;} }\n')
    java=ROOT/'.tools/jdk-17.0.21+9/bin'
    files=[SRC/'ZoomPolicy196.java',SRC/'CameraPan.java',SRC/'PortText.java',ROOT/'tests/ZoomPolicy196Test.java',h,g,stub]
    compiled=subprocess.run([str(java/'javac'),'--release','8','-encoding','UTF-8','-d',str(OUT/'classes'),*map(str,files)],capture_output=True,text=True)
    (OUT/'compile.log').write_text(compiled.stdout+compiled.stderr);compiled.check_returncode()
    results={}
    for name in ('ZoomPolicy196Test','ZoomSurface196Test','ZoomGestureTest'):
        result=subprocess.run([str(java/'java'),'-cp',str(OUT/'classes'),'org.openbw.androidtest.'+name,str(ROOT/'app/src/main/assets/native/ui-languages.tsv')],capture_output=True,text=True)
        (OUT/(name+'.log')).write_text(result.stdout+result.stderr)
        if result.returncode:print(result.stdout+result.stderr)
        result.check_returncode()
        results[name]=json.loads(next(line[7:] for line in result.stdout.splitlines() if line.startswith('RESULT ')))
    routing={
      'retiredUiAbsent':'"Allow zooming"' not in s and '"View zoom:' not in s,
      'retiredRuntimeGateAbsent':'allowZoom' not in s and 'ZoomPolicy113' not in s,
      'wheelRetainsDeviceAndEditorGuards':'desktopSettings.wheelZoom&&!profileEditing&&!chatEditing&&gamepadWorld(desktopX,desktopY)&&desktop.buttons==0' in method(s,'desktopWheel'),
      'pinchPanningRetained':'zoomAt(z, midX, midY, dx, dy);' in pinch and 'panCamera(dx, dy);' in pinch,
      'guideReflectsFixedRange':'zoomRange.canZoom() && controls.pinchZoom' in s,
      'pinchRestartsAfterOneFingerLift':'Arrays.asList("tap", "pan", "box", "place", "aim", "pinch").contains(gesture)' in s,
      'saveRestoreResizes':'zoom=zoomRange.limit((float)info.optDouble("zoom",1));' in s and 'resizeWorld();NativeBridge.command(6,1,0,0,0);' in s,
      'nativeViewportMathRetained':'Math.round(logicalWidth / zoom)' in method(s,'resizeWorld') and 'Math.round(480 / zoom)' in method(s,'resizeWorld'),
      'zoomResizeKeepsSimulationTime':'accumulator = 0;' not in method(s,'resizeWorld'),
    }
    assert all(routing.values()),routing
    assert all(sha(ROOT/p)==digest for p,digest in before.items()),'Sources changed during verification'
    gradle=(ROOT/'app/build.gradle').read_text()
    version=re.search(r"versionName '([^']+)'",gradle).group(1)
    build=int(re.search(r'versionCode (\d+)',gradle).group(1))
    report={'passed':True,'version':version,'build':build,'sourceSha256':before,'sourcesUnchangedDuringRun':True,'results':results,'sourceRoutingChecks':routing,'testedRegionSha256':{n:hashlib.sha256(v.encode()).hexdigest() for n,v in regions.items()},'physicalAndroidTested':False,'renderedPixels':False,'limits':['Production policy and translation loader execute directly on Java 8-compatible host bytecode.','Actual Surface loading, saving, settings row, callbacks, pinch zoom, wheel zoom, controller zoom and save zoom restoration execute with recorded preference/UI/native boundaries. Full Android event dispatch and graphics rendering are not exercised.','No phone, GPU, touchscreen, mouse hardware or controller hardware test was performed.']}
    (ROOT/'validation/normal196-zoom.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'results':results,'routing':routing}))
if __name__=='__main__':main()
