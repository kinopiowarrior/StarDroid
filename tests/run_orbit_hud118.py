#!/usr/bin/env python3
"""Composite recorded native Orbit frames/text using production Android HUD code.

Uses the existing host AWT Android primitive adapter, original imported assets,
verbatim NativeSurface message/timer methods, NativeCampaign and NativeHud.
No game text is synthesized; fixtures must come from the current native run.
"""
from pathlib import Path
import argparse, ast, hashlib, json, os, subprocess
from run_cjk_ui116 import method

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True)
    p.add_argument('--data',type=Path,required=True);p.add_argument('--extractor',type=Path,required=True)
    p.add_argument('--chk',type=Path,required=True);p.add_argument('--captures',type=Path,required=True)
    p.add_argument('--map',type=Path,required=True);p.add_argument('--producer',type=Path,default=ROOT/'validation/orbit118.json')
    p.add_argument('--development',action='store_true',help='Render candidates without issuing a passing release receipt')
    p.add_argument('--output',type=Path,default=ROOT/'build-native/orbit-hud118')
    p.add_argument('--report',type=Path,default=ROOT/'validation/orbit-hud118.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    names=['NativeArt','NativeHud','GameMessageLayout113','NativeCampaign','NativeMapInfo','NativeScenarioText','GameLanguage','PortText','ClassicFontCipher','CommandHint','CommandSlots','MenuLabels','MenuHotkeys','MapExpansion116','NativeResults','NativeGlue','BriefingText']
    files=[SRC/(n+'.java')for n in names]+[SRC/'NativeSurface.java',ROOT/'native/runtime.cpp',ROOT/'native-engine/web/eud_text96.h',ROOT/'tests/OrbitHud118Test.java.in',ROOT/'tests/OrbitBriefing118Test.java.in',ROOT/'tests/run_ui113.py',ROOT/'tests/run_results46.py',ROOT/'tests/run_menu_recovery.py',ROOT/'tests/run_cjk_ui116.py',ROOT/'app/src/main/assets/native/ui-languages.tsv',ROOT/'app/src/main/assets/native/commands.json',Path(__file__)]
    before={str(f.relative_to(ROOT)):sha(f)for f in files}
    fixture_rows=json.loads(a.captures.read_text());assert fixture_rows
    inputs=[a.java_home/'bin/java',a.java_home/'bin/javac',a.json_jar,a.extractor,a.chk,a.captures,a.map]+[a.data/name for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]
    inputs += [Path(row[key]) for row in fixture_rows for key in ('frame','wire','metadata')]
    inputs_before={str(f.resolve()):sha(f)for f in inputs}
    for row in fixture_rows:
        metadata=json.loads(Path(row['metadata']).read_text())
        assert metadata.get('mapSha256')==sha(a.map),'Capture must identify the same delivered SCX bytes'
        zoom=metadata['zoom'];assert zoom in (.5,1,2,3)
        assert metadata['worldWidth']==max(160,int(metadata['logicalWidth']/zoom+.5))
        assert metadata['worldHeight']==max(160,int(480/zoom+.5))
    producer=None
    if not a.development:
        proof=json.loads(a.producer.read_text());assert proof.get('passed') is True and proof.get('build',proof.get('testedBuild'))==118
        captured={str(a.captures.resolve()):sha(a.captures)}
        captured.update({str(Path(row[key]).resolve()):sha(row[key])for row in fixture_rows for key in ('frame','wire','metadata')})
        assert proof.get('hudCaptureSha256')==captured,'Native producer must pin exactly the consumed capture manifest and snapshots'
        producer=dict(path=str(a.producer.resolve().relative_to(ROOT)),sha256=sha(a.producer))
        inputs_before[str(a.producer.resolve())]=producer['sha256']
    # Execute only the retained adapter-construction statements, not its tests.
    adapter=(ROOT/'tests/run_ui113.py').read_text()
    start=adapter.index(" tree=ast.parse(");end=adapter.index(" spec=importlib.util.spec_from_file_location",start)
    import textwrap
    env={'ROOT':ROOT,'SRC':SRC,'ast':ast};exec(compile(textwrap.dedent(adapter[start:end]),'<retained UI113 Android adapter>','exec'),env)
    sources=env['sources'];sources.pop('org/openbw/androidtest/NativeScenarioText.java',None)
    # Production parser receives exact native exports. Other bridge values are
    # recorded metadata, with absent selected-unit/video/minimap output empty.
    bridge=sources['org/openbw/androidtest/NativeBridge.java']
    bridge=bridge.replace('static java.util.List<int[]>commands=', 'static boolean playing(int channel){return false;}static int campaignSound(int id){return 0;}static void campaignEffect(int id){}static void sound(byte[] data,int channel,boolean loop){}static void seekSound(int channel,int position){}static java.util.List<int[]>commands=')
    sources['org/openbw/androidtest/NativeBridge.java']=bridge
    surface=(SRC/'NativeSurface.java').read_text()
    assert 'case 16:return g_campaign?g_campaign->eud96_text_view96():"";' in (ROOT/'native/runtime.cpp').read_text()
    assert 'runtimeRows96(NativeBridge.text(16),textCharset)' in (SRC/'NativeCampaign.java').read_text()
    assert 'drawGameMessage113(c, campaign.message)' in method(surface,'draw')
    timer_start=surface.index('        String timer = NativeBridge.text(7);')
    timer_end=surface.index('        drawScenarioLeaderboard(c);',timer_start)
    timer='void drawTimer(Canvas c){\n'+surface[timer_start:timer_end]+'\n}'
    hint_start=surface.index('        if(!campaign.runtimeHint96.isEmpty())')
    hint_end=surface.index('        if (!campaign.message.isEmpty())',hint_start)
    hint='void drawHint(Canvas c){\n'+surface[hint_start:hint_end]+'\n}'
    harness=(ROOT/'tests/OrbitHud118Test.java.in').read_text().replace('@@METHODS@@','\n'.join(method(surface,n)for n in ('drawGameMessage113','drawMessage203','controlGroupScale','controlGroupRows'))).replace('@@TIMER@@',timer).replace('@@HINT@@',hint)
    sources['org/openbw/androidtest/OrbitHud118Test.java']=harness
    brief_start=surface.index('    NativeArt.Widget textBox = glue.layout.get(65526)');brief_end=surface.index('    glue.label(c, 65535',brief_start)
    brief='void drawBriefingText(Canvas c){\n'+surface[brief_start:brief_end]+'\n}'
    sources['org/openbw/androidtest/OrbitBriefing118Test.java']=(ROOT/'tests/OrbitBriefing118Test.java.in').read_text().replace('@@DRAW@@',brief).replace('@@LIMIT@@',method(surface,'briefScrollLimit'))
    generated=[]
    for name,code in sources.items():target=out/'src'/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_text(code);generated.append(target)
    assets=out/'assets';targets={'game/'+r+n+'.pcx'for r in 'ztp'for n in ('console','conover','pbrempt','pbrfull')}|{'unit/cmdbtns/ticon.pcx','game/tfontgam.pcx','unit/cmdbtns/cmdicons.grp','arr/portdata.dat','arr/portdata.tbl','game/icons.grp','font/font.gid','rez/stat_txt.tbl','rez/statdata.bin','tileset/badlands.wpe','tileset/platform.wpe'}
    targets|={'unit/cmdbtns/'+r+'cmdbtns.grp'for r in 'ztp'}|{'dlgs/'+r+'.grp'for r in ('zerg','terran','protoss')}|{'rez/statbtn'+r+'.bin'for r in 'ztp'}
    targets|={prefix+'font'+size+'.fnt'for prefix in ('font/','files/font/')for size in ('8','10','12','14','16','16x','32','50')}
    targets|={'rez/glurdyt.bin'}|{'glue/palrt/'+name+'.pcx'for name in ('backgnd','tfont','teffect')}
    extracted={}
    for name in sorted(targets):
        for slot,archive in enumerate(('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')):
            dest=assets/str(slot)/name;dest.parent.mkdir(parents=True,exist_ok=True)
            result=subprocess.run([str(a.extractor),str(a.data/archive),name,str(dest)],capture_output=True)
            if result.returncode:dest.unlink(missing_ok=True)
            else:extracted[str(dest)]=sha(dest)
    steps=[]
    def run(name,command):
        command=list(map(str,command));result=subprocess.run(command,cwd=ROOT,capture_output=True,text=True,timeout=240)
        log=out/(name+'.log');log.write_text(result.stdout+result.stderr)
        steps.append(dict(name=name,command=command,exitCode=result.returncode,log=str(log),logSha256=sha(log)))
        if result.returncode:raise RuntimeError(log.read_text())
        return result.stdout
    classes=out/'classes'
    run('extract-delivered-map',[a.extractor,a.map,'staredit/scenario.chk',out/'delivered-map.chk'])
    assert sha(out/'delivered-map.chk')==sha(a.chk),'Consumed CHK must match the delivered SCX'
    run('javac',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',a.json_jar,'-d',classes,*generated,*[SRC/(n+'.java')for n in names]])
    output=run('java',[a.java_home/'bin/java','-Xmx512m','-Djava.awt.headless=true','-cp',str(classes)+os.pathsep+str(a.json_jar),'org.openbw/androidtest.OrbitHud118Test',assets,a.chk,a.captures,out,ROOT/'app/src/main/assets/native/ui-languages.tsv',ROOT/'app/src/main/assets/native/commands.json'])
    summary=json.loads(next(line[7:]for line in output.splitlines()if line.startswith('RESULT ')))
    stable=before=={str(f.relative_to(ROOT)):sha(f)for f in files};inputs_stable=all(sha(f)==value for f,value in inputs_before.items())
    report=dict(build=118,passed=not a.development and summary['passed']and stable and inputs_stable,developmentOnly=a.development,nativeProducerReport=producer,physicalAndroid=False,sourceSha256=before,inputSha256=inputs_before,sourceUnchangedDuringRun=stable,inputsUnchangedDuringRun=inputs_stable,generatedAdapterSha256={str(f):sha(f)for f in generated},executableSha256={str(f):sha(f)for f in sorted(classes.rglob('*.class'))},fixtureSha256=extracted,steps=steps,result=summary,images=[dict(path=str(f),sha256=sha(f))for f in sorted(out.glob('*.png'))],limits=['Original NativeHud/NativeArt bitmap fonts and exact NativeSurface message/hint/timer/briefing code, running through retained AWT Android primitives; no physical Android GPU/device claim.','Frames and text exports come from the native map producer. Release receipts require exact capture manifest/snapshot hashes and the delivered SCX.','Native selected-unit command cards are rendered from captured queries; animated portraits, unit wireframe bitmaps, minimap, control-group buttons and scenario leaderboard are not reconstructed.','World zoom affects the native framebuffer; description UI size is independent and tested at100/125/150 percent.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps(dict(passed=report['passed'],checks=summary['checks'],snapshots=summary['nativeSnapshots'],renders=summary['renders'],report=str(a.report))))
    raise SystemExit(0 if (a.development or report['passed']) else 1)

if __name__=='__main__':main()
