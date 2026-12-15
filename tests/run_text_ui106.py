#!/usr/bin/env python3
"""Exercise production CHK text, native text-wire decoding and original-font pixels.

The Android graphics adapter uses AWT; this is not a physical-device test.
Original maps, extracted CHKs, fonts and images remain private build inputs.
"""
from pathlib import Path
import argparse,ast,hashlib,json,os,subprocess,time

ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',type=Path,required=True);p.add_argument('--original-map',type=Path,required=True)
    p.add_argument('--korean-map',type=Path)
    p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True)
    p.add_argument('--baseline-root',type=Path);p.add_argument('--native-text',type=Path,action='append',default=[]);p.add_argument('--compile-lock',type=Path)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/text-ui106');p.add_argument('--report',type=Path,default=ROOT/'validation/text-ui106.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assets=out/'assets';src=ROOT/'app/src/main/java/org/openbw/androidtest'
    a.report.unlink(missing_ok=True)
    for image in out.glob('*.png'):image.unlink()
    names=('NativeArt','NativeGlue','NativeResults','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','NativeMapInfo','NativeScenarioText','NativeCampaign','BriefingText','EudPlayerNames105')
    files=[src/(n+'.java')for n in names]+[src/'NativeSurface.java',src/'MainActivity.java',ROOT/'app/src/main/assets/native/ui-languages.tsv',Path(__file__),ROOT/'tests/ScenarioText106Test.java',ROOT/'tests/TextUi106Harness.java',ROOT/'tests/TextCharset106Test.java',ROOT/'tests/run_results46.py',ROOT/'tests/run_menu_recovery.py',ROOT/'tests/extract_interface46.cpp']
    # Bind all local native dependencies used by the real MPQ extractor too.
    files.extend(p for folder in ('native','native-engine','vendor')for p in (ROOT/folder).rglob('*')if p.is_file()and p.suffix in ('.c','.cc','.cpp','.cxx','.h','.hpp','.ipp','.inc','.inl'))
    before={str(x.relative_to(ROOT)):sha(x)for x in sorted(set(files))};inputs={str(a.original_map.resolve()):sha(a.original_map),str(a.json_jar.resolve()):sha(a.json_jar)}
    archives=[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]
    inputs.update({str(x.resolve()):sha(x)for x in archives});steps=[]
    def run(name,command,timeout=180):
        start=time.monotonic();r=subprocess.run(list(map(str,command)),cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout)
        log=out/(name+'.log');log.write_text(r.stdout);steps.append(dict(name=name,passed=r.returncode==0,exitCode=r.returncode,seconds=round(time.monotonic()-start,3),log=log.name,logSha256=sha(log)))
        print(name,'PASS'if r.returncode==0 else'FAIL',flush=True)
        if r.returncode:print(r.stdout[-6000:]);raise RuntimeError(name+' failed')
        return r.stdout
    extractor=out/'extract-interface';command=['g++','-std=c++17','-O0','-I'+str(ROOT/'native-engine'),ROOT/'tests/extract_interface46.cpp','-o',extractor]
    if a.compile_lock:command=['flock',a.compile_lock,*command]
    run('build-extractor',command,1200)
    chk=out/'single-dark-original.chk';run('extract-original',[extractor,a.original_map,'staredit/scenario.chk',chk])
    zombie='-'
    if a.korean_map:
        inputs[str(a.korean_map.resolve())]=sha(a.korean_map);zombie=out/'korean-zombie-original.chk';run('extract-korean',[extractor,a.korean_map,'staredit/scenario.chk',zombie])
    asset_names=['game/tfontgam.pcx','tileset/badlands.wpe','font/font.gid']
    asset_names += ['rez/glurdy'+r+'.bin'for r in ('z','t','p')]
    asset_names += ['glue/palr'+r+'/'+n+'.pcx'for r in ('z','t','p')for n in ('backgnd','tfont','teffect')]
    asset_names += [prefix+'font'+s+'.fnt'for prefix in ('font/','files/font/')for s in ('8','10','14','16','16x')]
    asset_hashes={}
    for slot,archive in enumerate(archives):
        for name in asset_names:
            target=assets/str(slot)/name;target.parent.mkdir(parents=True,exist_ok=True)
            result=subprocess.run([str(extractor),str(archive),name,str(target)],capture_output=True)
            if result.returncode:target.unlink(missing_ok=True)
            else:asset_hashes[str(target.relative_to(out))]=sha(target)
    tree=ast.parse((ROOT/'tests/run_results46.py').read_text())
    sources=next(ast.literal_eval(n.value)for n in tree.body if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='sources'for t in n.targets))
    # Reuse the repository's existing AWT graphics adapter without running its
    # unrelated menu test or copying any generated classes/assets.
    menu=ast.parse((ROOT/'tests/run_menu_recovery.py').read_text());active=False;env={'sources':sources}
    for node in menu.body:
        code=ast.get_source_segment((ROOT/'tests/run_menu_recovery.py').read_text(),node)or''
        if code.startswith("sources.pop('org/openbw/androidtest/Results46Harness.java')"):active=True
        if active:
            if code.startswith("sources['org/openbw/androidtest/NativeBridge.java']"):break
            exec(compile(ast.Module(body=[node],type_ignores=[]),'<retained AWT adapter>','exec'),env)
    sources['android/graphics/Canvas.java']=sources['android/graphics/Canvas.java'].replace('public void clipRect(float','public void clipRect(RectF r){clipRect(r.left,r.top,r.right,r.bottom);}public void clipRect(float')
    sources['org/openbw/androidtest/NativeBridge.java']=r'''package org.openbw.androidtest;
import android.graphics.*;import java.nio.file.*;import java.util.*;
final class NativeBridge{
 static Path root;static int frame,position=100;static boolean runtime,audio;static String wire="",events="",status="0\t0",namesWire="";static List<Integer> sounds=new ArrayList<>();
 static byte[] archiveText(String path){return null;}static byte[] asset(int slot,String path){if(slot<0){for(int n:new int[]{2,1,0}){byte[] b=asset(n,path);if(b!=null)return b;}return null;}try{return Files.readAllBytes(root.resolve(slot+"/"+path));}catch(Exception e){return null;}}
 static int value(int query,int arg){return query==8?frame:query==41?(runtime?1:0):query==19?position:-1;}
 static String text(int query){if(query==5){String s=events;events="";return s;}return query==16?wire:query==6?status:query==17?namesWire:"";}
 static boolean playing(int channel){return audio;}static int campaignSound(int id){sounds.add(id);audio=true;return1000;}static void campaignEffect(int id){sounds.add(id);}
 static void sound(byte[] b,int channel,boolean loop){audio=false;}static void seekSound(int channel,int at){position=at;}
 static int[] movieOpen(byte[]b,boolean audio){throw new UnsupportedOperationException();}static int[] movieOpenAsset(int s,String p,boolean a){throw new UnsupportedOperationException();}static void movieFrame(int i,double t,boolean l,Bitmap b){}static void movieClose(int i){}
}'''.replace('return1000','return 1000')
    surface=(src/'NativeSurface.java').read_text();start=surface.index('        if(!campaign.runtimeHint96.isEmpty())');end=surface.index('        String timer =',start)
    overlay='void drawRuntime(Canvas c){\n'+surface[start:end]+'\n}'
    start=surface.index('    NativeArt.Widget textBox = glue.layout.get(65526)');end=surface.index('    glue.label(c, 65535',start)
    briefing='void drawBriefingText(Canvas c){\n'+surface[start:end]+'\n}'
    start=surface.index('  private String liveNamesWire105=');end=surface.index('  private String scenarioPlayerName(',start)
    authored_names=surface[start:end]+'\nString[] namesForTest(){return authoredPlayerNames105();}\n'
    harness=(ROOT/'tests/TextUi106Harness.java').read_text().replace('/* PRODUCTION_RUNTIME_DRAW */',overlay).replace('/* PRODUCTION_BRIEFING_DRAW */',briefing).replace('/* PRODUCTION_AUTHORED_NAMES */',authored_names)
    activity=(src/'MainActivity.java').read_text()
    for contract in ('"custom-map-text-language", "auto"','"custom-map-text-language", codes[which]','GameLanguage.selectMapText(codes[which])','this::chooseMapTextLanguage'):
        assert contract in activity, 'Missing persistent custom-map text setting contract: '+contract
    assert 'GameLanguage.mapCharset()' in surface and 'new NativeCampaign(NativeBridge.chk(), mission.getInt("player"))' in surface, 'Custom/archive constructor policy changed'
    sources['org/openbw/androidtest/TextUi106Harness.java']=harness
    for name,code in sources.items():target=out/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_text(code)
    generated=[out/n for n in sources];classpath=os.pathsep.join(map(str,[out/'classes',a.json_jar]))
    run('javac',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-classpath',a.json_jar,'-d',out/'classes',*generated,*[src/(n+'.java')for n in names],ROOT/'tests/ScenarioText106Test.java',ROOT/'tests/TextCharset106Test.java'])
    native_files=[]
    for directory in a.native_text:
        native_files.extend(x for x in sorted(directory.glob('*.txt'))if x.read_text().startswith('EUD96\n'))
        inputs.update({str(x.resolve()):sha(x)for x in directory.glob('*manifest*.json')})
    inputs.update({str(x.resolve()):sha(x)for x in native_files})
    result=run('java',[a.java_home/'bin/java','-Djava.awt.headless=true','-classpath',classpath,'org.openbw.androidtest.TextUi106Harness',assets,out,ROOT/'app/src/main/assets/native/ui-languages.tsv',chk,'candidate',zombie,*native_files])
    if a.baseline_root:
        baseline=a.baseline_root/'app/src/main/java/org/openbw/androidtest';basefiles=[baseline/(n+'.java')if n in ('NativeMapInfo','NativeScenarioText')else src/(n+'.java')for n in names]
        inputs.update({str(x.resolve()):sha(x)for x in basefiles if x.parent==baseline})
        baseclass=out/'baseline-classes';run('baseline-javac',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-classpath',classpath,'-d',baseclass,*generated,*basefiles,ROOT/'tests/ScenarioText106Test.java'])
        run('baseline-java',[a.java_home/'bin/java','-Djava.awt.headless=true','-classpath',os.pathsep.join(map(str,[baseclass,out/'classes',a.json_jar])),'org.openbw.androidtest.TextUi106Harness',assets,out,ROOT/'app/src/main/assets/native/ui-languages.tsv',chk,'baseline'])
    stable=before=={p:sha(ROOT/p)for p in before};unchanged=all(sha(p)==h for p,h in inputs.items())
    report=dict(testedBuild=106,passed=stable and unchanged,physicalAndroid=False,sourcesUnchangedDuringRun=stable,inputsUnchangedDuringRun=unchanged,sourceSha256=before,inputSha256=inputs,assetSha256=asset_hashes,steps=steps,output=result,images=[x.name for x in sorted(out.glob('*.png'))],limits=['Production Java/font/layout code runs with the retained AWT graphics adapter; physical Android delivery is not simulated.','Native text snapshots are captured separately by the native106 regression; this runner does not synthesize map text.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
