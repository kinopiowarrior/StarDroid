#!/usr/bin/env python3
"""Render timing buttons with production FONT/layout helpers through an AWT Canvas shim.

Uses the caller's original font/theme assets. This is not a complete Android
screen or device test; non-Western glyphs use the production Unicode fallback
with the shim's desktop font metrics.
"""
from pathlib import Path
import argparse, ast, datetime, hashlib, json, os, re, subprocess

ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data',type=Path,required=True)
    parser.add_argument('--java-home',type=Path,required=True)
    parser.add_argument('--json-jar',type=Path,required=True)
    parser.add_argument('--output',type=Path,default=ROOT/'build-native/eud-timing-ui102')
    parser.add_argument('--report',type=Path,default=ROOT/'validation/eud-timing-ui102.json')
    args=parser.parse_args();out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    assets=out/'assets';src=ROOT/'app/src/main/java/org/openbw/androidtest'
    production=['NativeArt','NativeGlue','NativeResults','ClassicFontCipher','GameLanguage','PortText','MenuLabels','MenuHotkeys','MatchSetup','ReplayPacing100']
    files=[src/(name+'.java')for name in production]
    translations=ROOT/'app/src/main/assets/native/ui-languages.tsv'
    tracked=files+[src/'NativeSurface.java',translations,ROOT/'tests/run_menu_recovery.py',ROOT/'tests/run_results46.py',
                   ROOT/'tests/extract_interface46.cpp',ROOT/'tests/EudTimingUi100Harness.java',Path(__file__)]
    def source_snapshot102():
        return augment_sources102(ROOT,{p.relative_to(ROOT).as_posix():sha(p)for p in tracked},__file__)
    before=source_snapshot102()
    inputs={str((args.data/name).resolve()):sha(args.data/name)for name in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']}
    inputs[str(args.json_jar.resolve())]=sha(args.json_jar)
    steps=[]
    def run(name,command):
        command=list(map(str,command));result=subprocess.run(command,capture_output=True,text=True,timeout=180)
        log=out/(name+'.log');log.write_text(result.stdout+result.stderr)
        steps.append(dict(name=name,exitCode=result.returncode,command=command,log=str(log),logSha256=sha(log)))
        if result.returncode:raise RuntimeError(log.read_text())
        return result.stdout
    extractor=out/'extract-interface'
    run('extractor-build',['g++','-std=c++17','-O0','-I'+str(ROOT/'native-engine'),ROOT/'tests/extract_interface46.cpp','-o',extractor])
    originals={}
    for name in ['font/font10.fnt','font/font14.fnt','font/font.gid','glue/palnl/tfont.pcx','glue/palnl/backgnd.pcx']:
        found=False
        for slot,archive in [(0,'StarDat.mpq'),(1,'BrooDat.mpq'),(2,'patch_rt.mpq')]:
            target=assets/str(slot)/name;target.parent.mkdir(parents=True,exist_ok=True)
            result=subprocess.run(list(map(str,[extractor,args.data/archive,name,target])),capture_output=True)
            if result.returncode==0:originals[target.relative_to(assets).as_posix()]=sha(target);found=True
            else:target.unlink(missing_ok=True)
        if not found and name!='font/font.gid':raise RuntimeError('Missing original test asset: '+name)
    # Reuse the established drawing shims, without executing the old runner's
    # builds, asset searches, menu tests or artifact writes.
    scope={'r':ROOT,'ast':ast}
    active=False
    for node in ast.parse((ROOT/'tests/run_menu_recovery.py').read_text()).body:
        if isinstance(node,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='tree'for t in node.targets):active=True
        if not active:continue
        if isinstance(node,ast.Assign)and any(isinstance(t,ast.Subscript)and isinstance(t.value,ast.Name)and t.value.id=='sources'
          and isinstance(t.slice,ast.Constant)and t.slice.value=='org/openbw/androidtest/MenuRecoveryTest.java'for t in node.targets):break
        exec(compile(ast.Module(body=[node],type_ignores=[]),'<existing Canvas shim>','exec'),scope)
    sources=scope['sources']
    sources['android/graphics/Color.java']=sources['android/graphics/Color.java'].replace(
        'public class Color{','public class Color{public static final int BLACK=0xff000000;')
    text=(src/'NativeSurface.java').read_text()
    methods=[]
    for name in ['uiLine','redBorder','redButton','mapSettingButton','replayButton']:
        matches=list(re.finditer(r'^  private void '+name+r'\(',text,re.M))
        if not matches:raise RuntimeError('Missing production rendering method: '+name)
        for match in matches:
            end=text.index('{',match.start())+1;depth=1
            while depth:
                if text[end]=='{':depth+=1
                elif text[end]=='}':depth-=1
                end+=1
            method=text[match.start():end]
            if name=='uiLine':method=method.replace('{','{ observedFont=font;observedCaption=label;observedWidth=width;',1)
            methods.append(method)
    harness=(ROOT/'tests/EudTimingUi100Harness.java').read_text().replace('/* PRODUCTION_BUTTON_METHODS */','\n'.join(methods))
    rate=re.search(r'replayActionButton\(c,ReplayPacing100\.label\(.*?\),x\+\d+,398,(\d+),21,',text)
    if not rate:raise RuntimeError('Missing production replay-rate button bounds')
    harness=harness.replace('/* PRODUCTION_REPLAY_RATE_WIDTH */40',rate.group(1))
    play=re.search(r'replayActionButton\(c,NativeBridge\.value\(46,0\)!=0\?"Play":"Pause",x\+6,398,(\d+),21,',text)
    if not play:raise RuntimeError('Missing production replay-play button bounds')
    harness=harness.replace('/* PRODUCTION_REPLAY_PLAY_WIDTH */92',play.group(1))
    sources['org/openbw/androidtest/EudTimingUi100Harness.java']=harness
    for name,body in sources.items():
        path=out/'src'/name;path.parent.mkdir(parents=True,exist_ok=True);path.write_text(body)
    run('compile',[args.java_home/'bin/javac','-encoding','UTF-8','--release','8','-cp',args.json_jar,
        '-d',out/'classes',*[out/'src'/name for name in sources],*files])
    output=run('render',[args.java_home/'bin/java','-Djava.awt.headless=true','-cp',str(out/'classes')+os.pathsep+str(args.json_jar),
        'org.openbw.androidtest.EudTimingUi100Harness',assets,out,translations])
    summary=json.loads(next(line[7:]for line in output.splitlines()if line.startswith('RESULT ')))
    stable=before==source_snapshot102()
    report=dict(build=102,passed=stable and all(sha(p)==h for p,h in inputs.items()),sourcesUnchangedDuringRun=stable,
        createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourceSha256=before,inputSha256=inputs,
        originalAssetSha256=originals,steps=steps,summary=summary,
        renders=[dict(path=str(p),sha256=sha(p))for p in sorted(out.glob('*.png'))],
        physicalAndroidTested=False,fullScreenRendered=False,
        scope='Production NativeArt FONT and extracted NativeSurface button helpers; AWT Canvas. Russian Unicode fallback uses desktop font metrics.')
    args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps(report,indent=2)+'\n')
    print(output,end='');return 0 if report['passed']else 1

# Candidate102 retains prior assertions and records all transitive native inputs.
from retained_sources102 import augment_sources102

if __name__=='__main__':raise SystemExit(main())
