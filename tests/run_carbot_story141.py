#!/usr/bin/env python3
"""Verify shared Cartooned/Remastered splash playback against caller-owned scripts/art."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, re, subprocess

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ['generation','carbot-view','classic-data','extractor','java-home','json-jar','output']:
        p.add_argument('--'+name,type=Path,required=True)
    p.add_argument('--report',type=Path,default=ROOT/'validation/carbot-story141.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    assert not out.is_relative_to(ROOT),'Keep caller-owned assets outside source'
    generation=a.generation.resolve();carbot_view=a.carbot_view.resolve();assets=out/'assets';assets.mkdir(exist_ok=True)
    marker=carbot_view/'carbot-ready141';assert marker.read_bytes()==b'StarDroid Cartooned presentation 141\n'
    spec=importlib.util.spec_from_file_location('methods',ROOT/'tests/run_lobby_ui94.py')
    helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
    def method(source,name):
        try:return helper.method(source,name)
        except RuntimeError:
            starts=list(re.finditer(r'^  static [^{}\n;]+\b'+name+r'\(',source,re.M))
            if not starts:raise
            return '\n\n'.join(helper.extract_method(source,m) for m in starts)
    source_files=[SRC/n for n in ['RemasteredStory.java','NativeSurface.java','RemasteredArt.java','CarbotPack141.java']]
    source_files += [ROOT/'tests/CarbotStory141Harness.java.in',Path(__file__),ROOT/'tests/run_lobby_ui94.py']
    before={str(f.relative_to(ROOT)):sha(f) for f in source_files}
    scripts=[];needed=set();bound={};view_bound={'carbot-ready141':sha(marker)};illustrations={}
    for path in sorted((generation/'classic/rez').glob('est*.txt')):
        if not re.fullmatch(r'est[tzp][0-9t]+[ab]?x?\.txt',path.name):continue
        name='rez/'+path.name;scripts.append(name);text=path.read_text(encoding='utf-8-sig')
        (assets/'rez').mkdir(exist_ok=True);(assets/name).write_bytes(path.read_bytes())
        bound[str(path.relative_to(generation))]=sha(path)
        for n in re.findall(r'</(?:BACKGROUND|FONTCOLOR) ([^>]+)>',text):needed.add(n.replace('\\','/').lower())
        for n in re.findall(r'</BACKGROUND ([^>]+)>',text):
            normal='hd2/'+n.replace('\\','/').lower().replace('.pcx','.dds')
            if normal.endswith('/blank.dds'):continue
            skin=generation/normal.replace('hd2/','hd2/carbot/',1);base=generation/normal
            assert skin.is_file() and base.is_file(),normal
            b=skin.read_bytes();assert b[:4]==b'DDS ' and len(b)>128,normal
            height=int.from_bytes(b[12:16],'little');width=int.from_bytes(b[16:20],'little')
            assert width>0 and height>0,normal
            illustrations[normal]={'carbotSha256':sha(skin),'remasteredSha256':sha(base),'sharedArtwork':sha(skin)==sha(base),'width':width,'height':height}
            bound[str(skin.relative_to(generation))]=sha(skin);bound[str(base.relative_to(generation))]=sha(base)
            assert sha(carbot_view/normal)==sha(skin),'Normalized Carbot view lost illustration '+normal
            view_bound[normal]=sha(carbot_view/normal)
    assert scripts and len(illustrations)==18
    for n in sorted(needed):
        destination=assets/n;destination.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run([str(a.extractor),str(a.classic_data/'StarDat.mpq'),n,str(destination)],check=True,capture_output=True)
        assert destination.read_bytes()[:1]==b'\x0a',n
    # Bind every normal-HD script/movie touched by the production open() lookup.
    for name in scripts:
        pth=generation/'locales/enus/assets'/name.replace('.txt','_hd.txt')
        if not pth.is_file():continue
        bound[str(pth.relative_to(generation))]=sha(pth)
        assert sha(carbot_view/pth.relative_to(generation))==sha(pth),'Normalized view changed story script'
        view_bound[str(pth.relative_to(generation))]=sha(pth)
        for name in re.findall(r'</VIDEO(?:AUTOPROCEED)? ([^>]+)>',pth.read_text(encoding='utf-8-sig')):
            file=generation/name.replace('\\','/').lower();assert file.is_file(),name
            bound[str(file.relative_to(generation))]=sha(file)
            assert sha(carbot_view/file.relative_to(generation))==sha(file),'Normalized view lost shared story movie'
            view_bound[str(file.relative_to(generation))]=sha(file)
    (out/'scripts.json').write_text(json.dumps(scripts))
    story_source=(SRC/'RemasteredStory.java').read_text();surface=(SRC/'NativeSurface.java').read_text()
    selected={'RemasteredStory.'+n:method(story_source,n) for n in ['open','parse','locale','asset']}
    selected.update({'NativeSurface.'+n:method(surface,n) for n in ['loadStory','loadStoryPages','refreshStoryArtwork141']})
    harness=(ROOT/'tests/CarbotStory141Harness.java.in').read_text().replace('/* STORY_METHODS */','\n'.join(v for k,v in selected.items() if k.startswith('RemasteredStory.'))).replace('/* SURFACE_METHODS */','\n'.join(v for k,v in selected.items() if k.startswith('NativeSurface.')))
    target=out/'CarbotStory141Harness.java';target.write_text(harness)
    commands=[[a.java_home/'bin/javac','--release','8','-cp',a.json_jar,'-d',out/'classes',target],
              [a.java_home/'bin/java','-cp',str(out/'classes')+':'+str(a.json_jar),'org.openbw.androidtest.CarbotStory141Harness',assets,generation,out/'scripts.json',carbot_view]]
    for command in commands:
        run=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=120)
        assert run.returncode==0,run.stdout+run.stderr
    result=json.loads(next(line[7:] for line in run.stdout.splitlines() if line.startswith('RESULT ')))
    assert before=={str(f.relative_to(ROOT)):sha(f) for f in source_files},'Source changed during check'
    assert all(sha(generation/n)==h for n,h in bound.items()),'Caller-owned assets changed during check'
    assert all(sha(carbot_view/n)==h for n,h in view_bound.items()),'Normalized Carbot assets changed during check'
    report={'passed':True,'testedBuild':141,'result':result,'sourceSha256':before,
        'extractedMethodSha256':{n:hashlib.sha256(s.encode()).hexdigest() for n,s in selected.items()},
        'generatedHarnessSha256':sha(target),'assetSha256':bound,'carbotViewAssetSha256':view_bound,'illustrations':illustrations,
        'classicArchiveSha256':sha(a.classic_data/'StarDat.mpq'),'jsonJarSha256':sha(a.json_jar),
        'physicalAndroidTested':False,'scope':'Exact production story selection, original-page parser and static artwork refresh execute with caller-owned installed English scripts and original PCX resources. All18 illustrated paths resolve to real DDS assets in the Carbot namespace; this installation shares those illustrations with normal HD. Carbot and normal Remastered retain identical HD story scripts/video choices, page content/timing and smooth green static captions. Classic retains original scripts. Capability admission, DDS pixel drawing and Android decoding are covered separately.',
        'limits':['This gate uses host adapters for fonts and bitmaps; it does not claim screenshot/pixel fidelity or physical Android testing.','Authored Blank.pcx pages remain black text pages. The supplied Carbot chapter illustrations are shared with normal HD; no distinct cartoon illustration is claimed.']}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'result':result,'report':str(a.report)}))
if __name__=='__main__':main()
