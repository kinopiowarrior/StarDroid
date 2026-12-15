#!/usr/bin/env python3
"""Execute production preference/menu callbacks; compare unaffected UI to delivered165."""
from pathlib import Path
import argparse,fcntl,hashlib,json,subprocess,zipfile
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'
BASE='1fe62fc7e1fcbf7d9fa071c3e64452a06d6a5231780305cb4eb77f575acb763d'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def block(s,start,end):
    assert s.count(start)==1 and s.count(end)==1
    return s.split(start,1)[1].split(end,1)[0]
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--baseline-source',type=Path,default=ROOT.parent/'deliverables165/StarDroid-1.8.23-source.zip');ap.add_argument('--development',action='store_true');a=ap.parse_args();assert sha(a.baseline_source)==BASE
    names=('NativeSurface','MainActivity','NativeBridge','FpsOverlay161','RendererSettings')
    paths=[JAVA/(n+'.java')for n in names]+[Path(__file__).resolve(),ROOT/'tests/Options166Harness.java.in',ROOT/'tests/run_lobby_ui94.py',ROOT/'native/runtime.cpp']
    bindings=lambda:{str(p.relative_to(ROOT)):sha(p)for p in paths};before=bindings()
    current={n:(JAVA/(n+'.java')).read_text()for n in names}
    with zipfile.ZipFile(a.baseline_source)as archive:
        prefix='StarDroid-1.8.23/';baseline={n:archive.read(prefix+'app/src/main/java/org/openbw/androidtest/'+n+'.java').decode()for n in names}
    surface=current['NativeSurface'];activity=current['MainActivity'];bridge=current['NativeBridge']
    removed=('renderer-test162','lighting-test163','Test optimizations','Test lighting optimization','setOptimizationTest162','setLightingTest163','setRenderTestEnabled162','setLightingTestEnabled163','RENDER_TEST_KEY162','LIGHTING_TEST_KEY163')
    for value in removed:assert value not in surface+activity+bridge,value
    assert surface.count('toggle(c, "Show FPS"')==1 and activity.count('setText(PortText.text("Show FPS"))')==1
    assert current['FpsOverlay161']==baseline['FpsOverlay161'] and current['RendererSettings']==baseline['RendererSettings']
    for n in ('setFpsOverlayEnabled161','fpsOverlayVisible161','rendererSettingsChanged','saveSettings'):
        assert method(surface,n)==method(baseline['NativeSurface'],n),'Unrelated settings method changed: '+n
    assert method(activity,'showFpsOverlay161')==method(baseline['MainActivity'],'showFpsOverlay161')
    old_sheets=next(s for s in baseline['NativeSurface'].splitlines()if 'boolean sheet = Arrays.asList('in s)
    new_sheets=next(s for s in surface.splitlines()if 'boolean sheet = Arrays.asList('in s)
    assert new_sheets==old_sheets.replace('"renderer-test162", "lighting-test163", ','')
    out=ROOT/'build-native/options166';out.mkdir(parents=True,exist_ok=True);results={}
    template=(ROOT/'tests/Options166Harness.java.in').read_text()
    for variant,source in [('baseline',baseline),('candidate',current)]:
        s=source['NativeSurface'];a_text=source['MainActivity'];fixed=variant=='candidate'
        methods=['loadGraphicsSettings','setFpsOverlayEnabled161','fpsOverlayVisible161','rendererSettingsChanged']
        if not fixed:methods+=['setRenderTestEnabled162','setLightingTestEnabled163']
        settings='\n'.join(method(s,n).replace('private ','',1)for n in methods)
        end='    } else if (modal.equals("network")) {' if fixed else '    } else if (modal.equals("renderer-test162")) {'
        video=block(s,'    } else if (modal.equals("video")) {',end)
        footer='    if (!modal.equals("menu")) menuButton(c, "Previous", left + (sheet ? 72 : 20), y + (modal.equals("video") ? 438 : sheet ? 290 : 252), 224, 28, this::modalBack, true);';assert footer in s
        back=method(s,'modalBack');back='void modalBack() {\n'+back[back.index('    if (modal.equals("tips"))'):]
        layout='void option(Canvas c, String label, float x, float y, float width, Runnable action) {'+block(s,'  private void option(Canvas c, String label, float x, float y, float width, Runnable action) {','  private void setWideMode(')
        start=s.index('  private void radio(Canvas c, String label, boolean on, float x, float y, int width, Runnable action) {');controls=s[start:s.index('\n  private void slider(',start)]
        keys=''if fixed else '\n'.join(line.strip()for line in s.splitlines()if line.strip().startswith(('static final String RENDER_TEST_KEY162','static final String LIGHTING_TEST_KEY163')))
        app='\n'.join(method(a_text,n)for n in ('showRendererSettings','showFpsOverlay161')).replace('android.content.SharedPreferences','Prefs')
        fps_line=next(line.strip()for line in s.splitlines()if line.strip()=='showFpsOverlay161 = prefs.getBoolean(FpsOverlay161.KEY, false);')
        body=template.replace('/* CANDIDATE */',str(fixed).lower()).replace('/* KEYS */',keys).replace('/* FPS_INITIALIZER */',fps_line).replace('/* SETTINGS_METHODS */',settings).replace('/* CONTROL_METHODS */',layout+'\n'+controls).replace('/* VIDEO_BODY */',video).replace('/* FOOTER */',footer).replace('/* BACK_METHOD */',back).replace('/* ACTIVITY_METHODS */',app)
        target=out/variant;target.mkdir(exist_ok=True);java=target/'Options166Harness.java';java.write_text(body);jdk=ROOT/'.tools/jdk-17.0.21+9/bin';captures=target/'records.txt'
        with open('/tmp/stardroid-compile166.lock','w')as lock:
            fcntl.flock(lock,fcntl.LOCK_EX)
            compile=subprocess.run([jdk/'javac','--release','8','-encoding','UTF-8','-d',target,java],text=True,capture_output=True);(target/'compile.log').write_text(compile.stdout+compile.stderr)
            if compile.returncode:raise RuntimeError(compile.stderr[-12000:])
            run=subprocess.run([jdk/'java','-cp',target,'org.openbw.androidtest.Options166Harness',captures],text=True,capture_output=True)
        (target/'run.log').write_text(run.stdout+run.stderr)
        if run.returncode:raise RuntimeError(run.stdout+run.stderr)
        result=json.loads(next(line[7:]for line in run.stdout.splitlines()if line.startswith('RESULT ')));results[variant]=result;print(variant,result)
    assert (out/'baseline/records.txt').read_bytes()==(out/'candidate/records.txt').read_bytes(),'Unaffected menu layout/state changed'
    assert results['candidate']['simulationCommands']==0
    if a.development:print('Development only; source changes:',[n for n,h in before.items()if sha(ROOT/n)!=h]);return
    runtime=(ROOT/'native/runtime.cpp').read_text()
    assert 'JNI(setOptimizationTest162)'not in runtime and 'JNI(setLightingTest163)'not in runtime
    assert 'optimization_test162.load'not in runtime and 'lighting_test163.load'not in runtime
    assert 'use_automatic_optimizations166('in runtime,'Native automatic policy missing'
    assert before==bindings(),'Sources changed during test; rerun after freeze'
    report={'passed':True,'build':166,'baselineSourceSha256':BASE,'sourceSha256':before,'sourceUnchangedDuringRun':True,'results':results,
      'normalMenusUnchanged':True,'comparisonRecords':results['candidate']['comparisonRecords'],'testOptionsRemoved':True,'legacyPreferencesRetired':True,'normalFpsPreserved':True,'ordinaryRendererEffectsPreserved':True,'noSimulationCommands':True,'nativePreferenceOverridesRemoved':True,'physicalAndroidTested':False,
      'scope':'Extracted actual NativeSurface graphics loader, FPS/renderer worker callbacks, Video page and hitboxes/back tail; actual MainActivity Renderer/FPS widget methods. Runs absent/false/true legacy preferences with normal FPS/effects/smoothing/renderer matrix, restarts, busy/live/no-game callbacks, and exact retained menu layout/state comparison to delivered165.',
      'limitations':['Host adapters replace Android widgets, Canvas and JNI; not a physical Android lifecycle/touch test.','Automatic renderer correctness and GPU fallback are covered by the separate render166 suite.']}
    (ROOT/'validation/options166.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
