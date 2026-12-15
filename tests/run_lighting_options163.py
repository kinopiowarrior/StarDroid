#!/usr/bin/env python3
"""Exercise the actual experimental-renderer preference and options callbacks."""
from pathlib import Path
import argparse,hashlib,json,subprocess,zipfile
from run_lobby_ui94 import method

ROOT=Path(__file__).resolve().parents[1]
JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def block(s,start,end):
    assert s.count(start)==1 and s.count(end)==1
    return s.split(start,1)[1].split(end,1)[0]

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--baseline-source',type=Path,required=True);a=ap.parse_args()
    sources=[JAVA/(n+'.java')for n in ('NativeSurface','MainActivity','NativeBridge')]+[ROOT/'native/runtime.cpp',Path(__file__).resolve(),ROOT/'tests/RenderOptions163Test.java.in',ROOT/'tests/run_lobby_ui94.py']
    before={str(p.relative_to(ROOT)):sha(p)for p in sources}
    surface=sources[0].read_text();activity=sources[1].read_text();runtime=(ROOT/'native/runtime.cpp').read_text()
    methods='\n'.join(method(surface,n).replace('private ','',1)for n in ('loadGraphicsSettings','setRenderTestEnabled162','setLightingTestEnabled163'))
    video=block(surface,'    } else if (modal.equals("video")) {','    } else if (modal.equals("renderer-test162")) {')
    test=block(surface,'    } else if (modal.equals("renderer-test162")) {','    } else if (modal.equals("lighting-test163")) {')
    lighting=block(surface,'    } else if (modal.equals("lighting-test163")) {','    } else if (modal.equals("network")) {')
    assert 'float x = (logicalWidth - (sheet ? 368 : 264)) / 2f' in surface
    assert 'y = modal.equals("video") ? 4 : 32;' in surface
    footer='    if (!modal.equals("menu")) menuButton(c, "Previous", left + (sheet ? 72 : 20), y + (modal.equals("video") ? 438 : sheet ? 290 : 252), 224, 28, this::modalBack, true);'
    assert footer in surface
    back=method(surface,'modalBack');back=back[back.index('    if (modal.equals("tips"))'):]
    back='void modalBack() {\n'+back
    renderer=method(activity,'showRendererSettings');app=renderer[renderer.index('    button(panel, "Test optimizations: "'):renderer.index('    button(panel, "Test lighting optimization: "')]
    lighting_app=renderer[renderer.index('    button(panel, "Test lighting optimization: "'):renderer.rfind('\n  }')]
    layout_methods=block(surface,'  private void option(Canvas c, String label, float x, float y, float width, Runnable action) {','  private void setWideMode(')
    layout_methods='void option(Canvas c, String label, float x, float y, float width, Runnable action) {'+layout_methods
    # Include the real toggle/radio/option geometry, with only Canvas drawing and
    # the menu dispatch boundary replaced by host adapters.
    start=surface.index('  private void radio(Canvas c, String label, boolean on, float x, float y, int width, Runnable action) {')
    end=surface.index('\n  private void slider(',start)
    controls=surface[start:end]
    assert controls.count('private void toggle(')==2
    key=next(line.strip()for line in surface.splitlines()if line.strip().startswith('static final String RENDER_TEST_KEY162 ='))
    key+='\n'+next(line.strip()for line in surface.splitlines()if line.strip().startswith('static final String LIGHTING_TEST_KEY163 ='))
    body=(ROOT/'tests/RenderOptions163Test.java.in').read_text().replace('/* PREFERENCE_KEY */',key).replace('/* SETTINGS_METHODS */',methods).replace('/* CONTROL_METHODS */',layout_methods+'\n'+controls).replace('/* VIDEO_BODY */',video).replace('/* TEST_BODY */',test).replace('/* FOOTER */',footer).replace('/* BACK_METHOD */',back).replace('/* APP_BODY */',app).replace('/* LIGHTING_BODY */',lighting).replace('/* LIGHTING_APP_BODY */',lighting_app)
    out=ROOT/'build-native/lighting-options163';out.mkdir(parents=True,exist_ok=True);java=out/'RenderOptions163Test.java';java.write_text(body)
    jdk=ROOT/'.tools/jdk-17.0.21+9/bin'
    compile=subprocess.run([jdk/'javac','--release','8','-encoding','UTF-8','-d',out,java],capture_output=True,text=True);(out/'compile.log').write_text(compile.stdout+compile.stderr)
    if compile.returncode:raise RuntimeError(compile.stderr)
    run=subprocess.run([jdk/'java','-cp',out,'org.openbw.androidtest.RenderOptions163Test'],capture_output=True,text=True);(out/'run.log').write_text(run.stdout+run.stderr)
    if run.returncode:raise RuntimeError(run.stdout+run.stderr)
    result=json.loads(next(x[7:]for x in run.stdout.splitlines()if x.startswith('RESULT ')));print(result)
    assert 'static native void setOptimizationTest162(boolean enabled);' in (JAVA/'NativeBridge.java').read_text()
    assert 'static std::atomic<bool> optimization_test162{false};' in runtime
    native=runtime[runtime.index('JNI(setOptimizationTest162)'):runtime.index('JNI(setOptimizationTest162)')+400]
    assert 'optimization_test162.store(enabled == JNI_TRUE, std::memory_order_relaxed);' in native
    frame=runtime[runtime.index('JNI(nativeFrameGpu)'):runtime.index('JNI(nativeFrameGpu)')+2400]
    assert frame.index('stardroid::gpu::set_optimization_test(')<frame.index('SceneScope scope')<frame.index('openbw_render(time)')
    assert 'static_cast<float>(g_ui->minimap_scale)' in frame
    assert 'static native void setLightingTest163(boolean enabled);' in (JAVA/'NativeBridge.java').read_text()
    assert 'static std::atomic<bool> lighting_test163{false};' in runtime
    native_light=method(runtime,'NOT_A_JAVA_METHOD') if False else runtime[runtime.index('JNI(setLightingTest163)'):runtime.index('JNI(setLightingTest163)')+300]
    assert 'lighting_test163.store(enabled == JNI_TRUE, std::memory_order_relaxed);' in native_light
    assert frame.index('set_lighting_test163(')<frame.index('SceneScope scope')
    unchanged=['native/save_state.h','native/multiplayer.h','native/replay.h','native-engine/web/campaign_ai.h']
    with zipfile.ZipFile(a.baseline_source)as z:
      prefix=z.namelist()[0].split('/')[0]+'/'
      for name in unchanged[:-1]:assert z.read(prefix+name)==(ROOT/name).read_bytes(),name
      manifest=json.loads(z.read(prefix+'NATIVE-BUILD.json'))
      assert sha(ROOT/unchanged[-1])==manifest['preparedEngineSources']['web/campaign_ai.h'],'AI source changed'
    assert '.putBoolean(LIGHTING_TEST_KEY163' not in method(surface,'saveSettings')
    assert '.putBoolean(RENDER_TEST_KEY162' not in method(surface,'saveSettings'),'Unrelated save overwrites queued renderer choice'
    assert before=={str(p.relative_to(ROOT)):sha(p)for p in sources},'Sources changed during integration test; rerun after freeze'
    report=dict(passed=True,build=163,sourceSha256=before,baselineSourceSha256=sha(a.baseline_source),result=result,
        unchangedSimulationFiles={name:sha(ROOT/name)for name in unchanged},
        scope='Actual preference loader/render-worker setter, MainActivity test button callback, Video/Test Optimization page bodies, toggle/radio/action hitbox methods and shared back-navigation tail. Verifies default-off, immediate persistence, queued JNI order, FPS reset, restart, busy button, both display widths, no intersecting controls, explicit GPU/resolution explanation, return to Video, render-frame JNI placement and unchanged save/sync/replay/AI inputs.',
        limitations=['Host adapters replace Android Canvas/widgets/JNI dispatch; no physical touch, GPU or Android lifecycle execution.','Native renderer correctness and workload measurements are tested separately; this suite verifies only its UI integration and simulation separation.'])
    (ROOT/'validation/lighting-options163.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
