#!/usr/bin/env python3
"""Capture actual campaign splash art and test the production scrolling caption path."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, subprocess, sys

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ['classic-data','generation','java-home','json-jar','extractor','output']:
        p.add_argument('--'+name,type=Path,required=True)
    p.add_argument('--reuse-assets',action='store_true')
    p.add_argument('--report',type=Path,default=ROOT/'validation/story138.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    assert not out.is_relative_to(ROOT),'Private game artwork must stay outside source'
    raw=out/'complete-capture.json'
    raw.unlink(missing_ok=True)
    spec=importlib.util.spec_from_file_location('extract_story138',ROOT/'tests/run_lobby_ui94.py');extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
    surface=(SRC/'NativeSurface.java').read_text()
    template=ROOT/'tests/StoryLayout138Harness.java.in';harness=out/'StoryLayout138Harness.java.in'
    harness.write_text(template.read_text().replace('/* STORY138_SURFACE_COORDINATES */','\n'.join(extract.method(surface,n)for n in ['lx','ly','frontendBounds131'])))
    template_hash=sha(template)
    coordinate_hashes={n:hashlib.sha256(extract.method(surface,n).encode()).hexdigest() for n in ['lx','ly','frontendBounds131']}
    command=[sys.executable,str(ROOT/'tests/run_frontend_visual135.py'),'--harness',str(harness),'--tested-build','138','--report',str(raw)]
    for name in ['classic-data','generation','java-home','json-jar','extractor','output']:
        command += ['--'+name,str(getattr(a,name.replace('-','_')))]
    if a.reuse_assets:command.append('--reuse-assets')
    with (out/'capture.log').open('w') as log:
        run=subprocess.run(command,stdout=log,stderr=subprocess.STDOUT)
    if not raw.is_file():raise RuntimeError('Splash capture failed; see '+str(out/'capture.log'))
    capture=json.loads(raw.read_text())
    assert capture['result']['passed'] and capture['assetsVerifiedBeforeAndAfter'],'Production rendering or asset stability failed'
    # The retained adapter compiles the frontend as a unit. Bind the classes
    # this harness executes rather than unrelated menus being worked on elsewhere.
    used={'NativeArt','RemasteredArt','RemasteredFont','RemasteredStory','StoryLayout','FrontendViewport131','PortText','GameLanguage','ClassicFontCipher'}
    bound={n:h for n,h in capture['sourceSha256'].items() if Path(n).stem in used or n.startswith('tests/') or n.endswith('ui-languages.tsv')}
    assert all(sha(ROOT/n)==h for n,h in bound.items()),'An executed production input changed; rerun'
    surface=(SRC/'NativeSurface.java').read_text();draw=extract.method(surface,'drawStory');render=extract.method(surface,'renderCanvas');load=extract.method(surface,'loadStory')
    assert sha(template)==template_hash,'Capture template changed during execution'
    assert coordinate_hashes=={n:hashlib.sha256(extract.method(surface,n).encode()).hexdigest() for n in coordinate_hashes},'Executed input transform changed'
    checks={
        'hdStoryUsesFullPhysicalWidth':'if(RemasteredArt.enabled()&&page.equals("story"))\n      frontendWidth131=FrontendViewport131.storyWidth(c.getWidth()/scale);' in render,
        'clipUsesStoryViewport':'else c.clipRect(frontendBounds131());' in render,
        'classicRetainsOriginalLayout':'StoryLayout.fit(p.font, p.text, p.lower)' in draw,
        'fallbackGetsSameScrollbox':'new RemasteredStory.Caption(p.font,p.text,frontendWidth131)' in draw,
        'fallbackGetsSameFullArt':'RemasteredStory.drawArtwork(c,p.background,frontendWidth131)' in draw,
        'fallbackRemasteredColorOnly':'if(RemasteredArt.enabled())p.font=p.font.withColor(RemasteredStory.TEXT_COLOR);' in load,
        'readerCanSkip':'add(frontendBounds131(),this::nextStory,true)' in draw,
    }
    assert all(checks.values()),checks
    bound[str(Path(__file__).relative_to(ROOT))]=sha(Path(__file__))
    bound[str(template.relative_to(ROOT))]=template_hash
    report={'passed':True,'testedBuild':138,'result':capture['result'],'sourceSha256':bound,
      'extractedMethodSha256':{'app/src/main/java/org/openbw/androidtest/NativeSurface.java#'+n:hashlib.sha256(extract.method(surface,n).encode()).hexdigest() for n in ['drawStory','renderCanvas','loadStory','lx','ly','frontendBounds131']},
      'sourceRoutingChecks':checks,'assetSha256':capture['assetSha256'],'renders':capture['renders'],
      'physicalAndroidTested':False,'scope':'Production story parser, actual imported fonts and decoded story frames, whole-art aspect-fit geometry, fixed readable text, half-speed clipped scrolling and longer reading holds, page timing and reader skip. Four display aspect ratios; all installed English HD story scripts plus CJK/Cyrillic and long-caption stress cases.',
      'limits':['Host AWT Canvas adapter with actual artwork; decoding uses deterministic FFmpeg frames. Physical Android display and decoder handoff still require device confirmation.','Surface story dispatch and clipping are source-bound routing checks; story composition and lifecycle execute directly. Classic retains its existing branch and unchanged StoryLayout.']}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'result':report['result'],'report':str(a.report)}))
if __name__=='__main__':main()
