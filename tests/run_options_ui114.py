#!/usr/bin/env python3
"""Exercise and render the real EUD/map-language popup methods with original fonts.

Caller game assets stay in the ignored output directory. Android Canvas and
lobby/native delivery are host adapters, not physical-device coverage.
"""
from pathlib import Path
import argparse, ast, hashlib, importlib.util, json, os, re, subprocess, time

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',type=Path,required=True)
    p.add_argument('--original-map',type=Path,required=True)
    p.add_argument('--java-home',type=Path,required=True)
    p.add_argument('--json-jar',type=Path,required=True)
    p.add_argument('--compile-lock',type=Path)
    p.add_argument('--extractor',type=Path,help='Optional pinned existing asset extractor; no native engine execution is implied')
    p.add_argument('--output',type=Path,default=ROOT/'build-native/options-ui114')
    p.add_argument('--report',type=Path,default=ROOT/'validation/options-ui114.json')
    a=p.parse_args();assert re.search(r'versionCode\s+114\b',(ROOT/'app/build.gradle').read_text()), 'Expected current app114';out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assets=out/'assets'
    a.report.unlink(missing_ok=True)
    for image in out.glob('*.png'):image.unlink()
    names=['NativeTerrain110','NativeArt','NativeGlue','NativeResults','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','MatchSetup','NativeMaps','NativeMapInfo','NativeMapCheck','NativeMapPreview','MapDetailsLayout','MapImportState','GameDataOperation','NativeScenarioText','NativeCampaign','NativeScenarioChain112']
    tracked=[SRC/(n+'.java')for n in names]+[SRC/'NativeSurface.java',SRC/'MainActivity.java',ROOT/'app/src/main/assets/native/ui-languages.tsv',Path(__file__),ROOT/'tests/OptionsUi114Harness.java',ROOT/'tests/LobbyUi94Harness.java.in',ROOT/'tests/lobby_ui94_methods.json',ROOT/'tests/run_lobby_ui94.py',ROOT/'tests/run_results46.py',ROOT/'tests/run_menu_recovery.py',ROOT/'tests/extract_interface46.cpp']
    tracked += [ROOT/'app/build.gradle']
    if not a.extractor:
        tracked += [x for x in (ROOT/'native-engine').rglob('*')if x.is_file() and x.suffix in ('.h','.hpp','.cpp','.c','.inc','.ipp','.inl')]
    before={str(x.relative_to(ROOT)):sha(x)for x in sorted(set(tracked))}
    archives=[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]
    inputs={str(x.resolve()):sha(x)for x in archives+[a.original_map,a.json_jar,a.java_home/'bin/java',a.java_home/'bin/javac']+([a.extractor]if a.extractor else[])};steps=[]
    def run(name,cmd,timeout=180):
        start=time.monotonic();r=subprocess.run(list(map(str,cmd)),cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,encoding='utf-8',errors='replace',timeout=timeout)
        log=out/(name+'.log');log.write_text(r.stdout);steps.append(dict(name=name,passed=r.returncode==0,seconds=round(time.monotonic()-start,3),logSha256=sha(log)))
        print(name,'PASS'if r.returncode==0 else 'FAIL',flush=True)
        if r.returncode:print(r.stdout[-12000:]);raise RuntimeError(name+' failed')
        return r.stdout
    extractor=a.extractor.resolve() if a.extractor else out/'extract-interface'
    if not a.extractor:
        cmd=['g++','-std=c++17','-O0','-I'+str(ROOT/'native-engine'),ROOT/'tests/extract_interface46.cpp','-o',extractor]
        if a.compile_lock:cmd=['flock',a.compile_lock,*cmd]
        run('build-extractor',cmd,1200)
    chk=out/'original-korean.chk';run('extract-original',[extractor,a.original_map,'staredit/scenario.chk',chk])
    targets={'font/font.gid','game/tfontgam.pcx','tileset/badlands.wpe','game/tminimap.pcx','rez/glucustm.bin','rez/gluchat.bin'}
    targets|={prefix+'font'+size+'.fnt'for prefix in ('files/font/','font/')for size in ('8','10','12','14','16','16x','32','50')}
    targets|={'glue/palnl/'+n+'.pcx'for n in ('backgnd','tfont','teffect')}
    targets|={'tileset/'+era+'.'+ext for era in ('badlands','platform','install','ashworld','jungle','desert','ice','twilight') for ext in ('cv5','vf4','vx4','vr4','wpe')}
    extra=set();asset_hashes={}
    def extract(name):
        for slot,archive in enumerate(archives):
            dest=assets/str(slot)/name;dest.parent.mkdir(parents=True,exist_ok=True)
            r=subprocess.run([str(extractor),str(archive),name,str(dest)],capture_output=True)
            if r.returncode:dest.unlink(missing_ok=True)
            else:
                asset_hashes[str(dest.relative_to(out))]=sha(dest)
                if name.endswith('.bin'):extra.update(s.decode('cp1252').replace('\\','/').lower()for s in re.findall(rb'(?:glue|GLUE)[^\x00]*?\.[pP][cC][xX]',dest.read_bytes()))
    for name in sorted(targets):extract(name)
    for name in sorted(extra-targets):extract(name)
    tree=ast.parse((ROOT/'tests/run_results46.py').read_text())
    sources=next(ast.literal_eval(n.value)for n in tree.body if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='sources'for t in n.targets))
    menu=ast.parse((ROOT/'tests/run_menu_recovery.py').read_text());active=False;env={'sources':sources}
    for node in menu.body:
        code=ast.get_source_segment((ROOT/'tests/run_menu_recovery.py').read_text(),node)or''
        if code.startswith("sources.pop('org/openbw/androidtest/Results46Harness.java')"):active=True
        if active:
            if code.startswith("sources['org/openbw/androidtest/NativeBridge.java']"):break
            exec(compile(ast.Module(body=[node],type_ignores=[]),'<retained AWT adapter>','exec'),env)
    sources['android/util/Base64.java']='package android.util; public final class Base64 {public static final int DEFAULT=0; public static byte[] decode(String value,int flags){return java.util.Base64.getMimeDecoder().decode(value);}}'
    canvas=sources['android/graphics/Canvas.java']
    canvas=canvas.replace('public int save(){','public void clipRect(RectF r){clipRect(r.left,r.top,r.right,r.bottom);}public void drawRoundRect(RectF r,float rx,float ry,Paint p){g.setColor(new java.awt.Color(p.color,true));g.fill(new java.awt.geom.RoundRectangle2D.Float(r.left,r.top,r.width(),r.height(),rx*2,ry*2));}public int save(){')
    sources['android/graphics/Canvas.java']=canvas
    sources['android/graphics/RectF.java']=sources['android/graphics/RectF.java'].replace('public float width(){','public float centerX(){return(left+right)/2;}public float centerY(){return(top+bottom)/2;}public float width(){')
    sources['org/openbw/androidtest/NativeBridge.java']='''package org.openbw.androidtest;
import android.graphics.*;import java.nio.file.*;
final class NativeBridge {
 static Path root;static byte[] scenario;static int chkReads;
 static byte[] chk(){++chkReads;return scenario;}static byte[] archiveText(String path){return null;}
 static byte[] asset(int slot,String path){if(slot<0){for(int n:new int[]{2,1,0}){byte[]b=asset(n,path);if(b!=null)return b;}return null;}try{return Files.readAllBytes(root.resolve(slot+"/"+path));}catch(Exception e){return null;}}
 static int value(int q,int a){return q==8?0:-1;}static String text(int q){return "";}static boolean playing(int n){return false;}static int campaignSound(int n){return 0;}static void campaignEffect(int n){}static void sound(byte[]b,int c,boolean l){}static void seekSound(int c,int at){}
 static int[] movieOpen(byte[]b,boolean a){throw new UnsupportedOperationException();}static int[] movieOpenAsset(int s,String p,boolean a){throw new UnsupportedOperationException();}static void movieFrame(int i,double t,boolean l,Bitmap b){}static void movieClose(int i){}
}'''
    sources['org/openbw/androidtest/NativeHud.java']='package org.openbw.androidtest; final class NativeHud {static int number(String[]f,int i,int fallback){try{return Integer.parseInt(f[i]);}catch(Exception e){return fallback;}}}'
    spec=importlib.util.spec_from_file_location('lobby94_methods',ROOT/'tests/run_lobby_ui94.py');helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
    surface=(SRC/'NativeSurface.java').read_text();activity=(SRC/'MainActivity.java').read_text()
    methods=['uiLine', 'menuHot', 'menuColor', 'redBorder', 'redButton', 'redNavigationButton', 'font', 'text', 'body', 'add', 'queueMenuButton', 'queueMenuButtonVisual', 'flushMenuButtons', 'eudOptionsSetup107', 'showEudOptionsButton107', 'mapTextLanguageAvailable107', 'eudOptionsAvailable107', 'eudProfileEditable107', 'openEudOptions107', 'openMapTextLanguage107', 'closeEudOptions107', 'setEudProfile107', 'refreshMapText107', 'setMapTextLanguage107', 'drawEudOption107', 'drawEudOptions107', 'rememberEudTiming', 'preferredEudTiming', 'setEudOptions109', 'preferredEudOptions109', 'newCustomSetup113', 'currentMatchOptionsSetup113', 'matchOptionsAvailable113', 'matchOptionsEditable113', 'drawMatchOptionsButton113', 'openMatchOptions113', 'closeMatchOptions113', 'toggleMatchOption113', 'drawMatchOptions113', 'setExpandedLarvaSelection114', 'drawMapPopupBackground114', 'matchOptionsForMap114']
    prefix=(ROOT/'tests/LobbyUi94Harness.java.in').read_text().split(' /* PRODUCTION_METHODS */')[0].replace('LobbyUi94Harness','OptionsUi114Harness')
    prefix=prefix.replace('void settingsChanged(){}','int matchChanges;void changeMatchOptions113(int value,boolean heroes){setup.matchOptions113=value;setup.heroMode=heroes;matchChanges++;}int optionChanges;void changeEudOptions109(int value){setup.eudOptions109=value;optionChanges++;}int changes;void changeEudTiming(int value){setup.eudTiming99=value;changes++;}void settingsChanged(){}')
    template=(ROOT/'tests/OptionsUi114Harness.java').read_text()
    sources['org/openbw/androidtest/OptionsUi114Harness.java']=prefix+template.replace('/* PRODUCTION_METHODS */','\n\n'.join(helper.method(surface,n)for n in methods))
    routing={
      'customEntry':'drawMatchOptionsButton113(c,setup,false,true)' in helper.method(surface,'drawCustom'),
      'lobbyEntry':'drawMatchOptionsButton113(c,setup,true,editable)' in helper.method(surface,'drawNearby'),
      'optionsEntryCallbacks':'openEudOptions107(room)' in helper.method(surface,'drawMatchOptionsButton113') and 'openMatchOptions113(room)' in helper.method(surface,'drawMatchOptionsButton113'),
      'newMapOptionsBoundary':'selected.matchOptions113=matchOptionsForMap114(prior,ums)' in helper.method(surface,'selectCustomMap') and all(x in helper.method(surface,'cycleCustomMode') for x in ['matchOptionsForMap114(setup,false)','matchOptionsForMap114(setup,true)']),
      'umsMatchEntryHidden':'!setup.useMapSettings' in helper.method(surface,'drawMatchOptionsButton113') and 'current.useMapSettings' in helper.method(surface,'matchOptionsAvailable113'),
      'removedEudLanguageMessage':'EUD maps use Korean and English text automatically.' not in helper.method(surface,'drawEudOptions107'),
      'sharedThumbnailBackdrop':all('drawMapPopupBackground114(c,' in helper.method(surface,name) for name in ['drawMatchOptions113','drawEudOptions107','drawMapOptions113','drawMapDetails']),
      'removedUmsHeroMessage':'Hero Mode is unavailable in Use Map Settings.' not in helper.method(surface,'drawMatchOptions113'),
      'backClosesMatch':'closeMatchOptions113();return;' in helper.method(surface,'modalBack'),
      'enterClosesMatch':'resetDesktop(false);closeMatchOptions113();' in helper.method(surface,'desktopKey'),
      'modalDrawDispatch':'drawMatchOptions113(c)' in helper.method(surface,'drawModal') and 'drawEudOptions107(c)' in helper.method(surface,'drawModal'),
      'globalLarvaeRemoved':'Original larvae selection' not in helper.method(surface,'drawControls') and 'One larva morph per press' not in helper.method(surface,'drawControls'),
      'globalNativeLarvaeRemoved':'command(27,' not in helper.method(surface,'syncControls') and 'command(28,' not in helper.method(surface,'syncControls'),
      'eudLanguageHidden':'!customMapInfo.usesEud' in helper.method(surface,'mapTextLanguageAvailable107'),
      'modalShieldsBackground':bool(re.search(r'flushMenuButtons\(\);\s*buttons.clear\(\);\s*menuBehindModal=false;\s*drawModal\(c\)',surface)),
    }
    if not all(routing.values()):raise RuntimeError('Routing contracts failed: '+repr(routing))
    for name,code in sources.items():dest=out/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(code)
    generated=[out/n for n in sources];classpath=os.pathsep.join(map(str,[out/'classes',a.json_jar]))
    run('javac',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-classpath',a.json_jar,'-d',out/'classes',*generated,*[SRC/(n+'.java')for n in names]])
    output=run('java',[a.java_home/'bin/java','-Djava.awt.headless=true','-Xmx512m','-classpath',classpath,'org.openbw.androidtest.OptionsUi114Harness',assets,out,chk,ROOT/'app/src/main/assets/native/ui-languages.tsv'])
    stable=before=={n:sha(ROOT/n)for n in before};inputs_stable=all(sha(n)==v for n,v in inputs.items())
    result=json.loads(next(line[7:]for line in output.splitlines()if line.startswith('RESULT ')))
    report={'testedBuild':114,'retainedAdapterBuild':111,'popupOptionsBuild':114,'passed':stable and inputs_stable and result['passed'],'physicalAndroid':False,'assetExtractor':str(extractor),'assetExtractorSha256':sha(extractor),'prebuiltAssetExtractor':bool(a.extractor),'nativeEngineExecuted':False,'sourcesUnchangedDuringRun':stable,'inputsUnchangedDuringRun':inputs_stable,'sourceSha256':before,'inputSha256':inputs,'assetSha256':asset_hashes,'sourceRoutingChecks':routing,'steps':steps,'result':result,'images':[x.name for x in sorted(out.glob('*.png'))],'limits':['Actual production popup, menu controls, metadata decoder and campaign presenters run on retained AWT Canvas with caller fonts.','Room/native transport and preference persistence use bounded host doubles; keyboard Android dispatch is source-checked, popup callbacks and mnemonic assignment are executed.','No physical Android, multi-phone radio or complete gameplay claim.']}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    if not report['passed']:raise RuntimeError('Sources or inputs changed during UI check; rerun after freeze.')
if __name__=='__main__':main()
