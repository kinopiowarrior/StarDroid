#!/usr/bin/env python3
"""Exercise and render the actual map collection/options/deletion methods with original fonts.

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
    p.add_argument('--output',type=Path,default=ROOT/'build-native/map-options113')
    p.add_argument('--report',type=Path,default=ROOT/'validation/map-options113.json')
    a=p.parse_args();assert re.search(r'versionCode\s+113\b',(ROOT/'app/build.gradle').read_text()), 'Expected current app113';out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assets=out/'assets'
    a.report.unlink(missing_ok=True)
    for image in out.glob('*.png'):image.unlink()
    names=['NativeTerrain110','NativeArt','NativeGlue','NativeResults','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','MatchSetup','NativeMaps','NativeMapCatalog113','NativeMapInfo','NativeMapCheck','NativeMapPreview','MapDetailsLayout','MapImportState','MapImportTask','GameDataOperation','NativeScenarioText','NativeCampaign']
    tracked=[SRC/(n+'.java')for n in names]+[SRC/'NativeSurface.java',SRC/'MainActivity.java',ROOT/'app/src/main/assets/native/ui-languages.tsv',Path(__file__),ROOT/'tests/MapOptions113Harness.java',ROOT/'tests/MapCatalog113Test.java',ROOT/'tests/MapFiles92Test.java',ROOT/'tests/MapImport92Test.java',ROOT/'tests/LobbyUi94Harness.java.in',ROOT/'tests/lobby_ui94_methods.json',ROOT/'tests/run_lobby_ui94.py',ROOT/'tests/run_results46.py',ROOT/'tests/run_menu_recovery.py',ROOT/'tests/extract_interface46.cpp']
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
 static byte[] mapScenario(String path)throws java.io.IOException{return Files.readAllBytes(Paths.get(path));}static byte[] chk(){++chkReads;return scenario;}static byte[] archiveText(String path){return null;}
 static byte[] asset(int slot,String path){if(slot<0){for(int n:new int[]{2,1,0}){byte[]b=asset(n,path);if(b!=null)return b;}return null;}try{return Files.readAllBytes(root.resolve(slot+"/"+path));}catch(Exception e){return null;}}
 static int value(int q,int a){return q==8?0:-1;}static String text(int q){return "";}static boolean playing(int n){return false;}static int campaignSound(int n){return 0;}static void campaignEffect(int n){}static void sound(byte[]b,int c,boolean l){}static void seekSound(int c,int at){}
 static int[] movieOpen(byte[]b,boolean a){throw new UnsupportedOperationException();}static int[] movieOpenAsset(int s,String p,boolean a){throw new UnsupportedOperationException();}static void movieFrame(int i,double t,boolean l,Bitmap b){}static void movieClose(int i){}
}'''
    sources['org/openbw/androidtest/NativeHud.java']='package org.openbw.androidtest; final class NativeHud {static int number(String[]f,int i,int fallback){try{return Integer.parseInt(f[i]);}catch(Exception e){return fallback;}}}'
    spec=importlib.util.spec_from_file_location('lobby94_methods',ROOT/'tests/run_lobby_ui94.py');helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
    surface=(SRC/'NativeSurface.java').read_text();activity=(SRC/'MainActivity.java').read_text()
    methods=['uiLine', 'menuHot', 'menuColor', 'redBorder', 'redButton', 'redNavigationButton', 'font', 'text', 'body', 'add', 'queueMenuButton', 'queueMenuButtonVisual', 'flushMenuButtons', 'customLabel', 'mapMaxOffset', 'drawMapBrowser', 'clearMapPreview113', 'refreshMapBrowser113', 'indexMapCatalog113', 'openMapOptions113', 'closeMapOptions113', 'changeMapFilter113', 'changeMapSort113', 'requestMapDelete113', 'confirmMapDelete113', 'drawMapOptions113', 'validateCustomSetup', 'drawMapThumbnail', 'openMapDetails', 'closeMapDetails', 'prepareMapDetailsText', 'mapDetailsMaxOffset', 'scrollMapDetails', 'drawMapDetails', 'drawMapDetailsScrollbar', 'mapTeamSummary', 'mapTeamName', 'showEudOptionsButton107']
    prefix=(ROOT/'tests/LobbyUi94Harness.java.in').read_text().split(' /* PRODUCTION_METHODS */')[0].replace('LobbyUi94Harness','MapOptions113Harness')
    prefix=prefix.replace('void validateCustomSetup(MatchSetup setup,boolean multiplayer){}','')
    prefix=prefix.replace('final ArrayDeque<Runnable> pending=new ArrayDeque<>()','final java.util.concurrent.ConcurrentLinkedQueue<Runnable> pending=new java.util.concurrent.ConcurrentLinkedQueue<>()').replace('pending.removeFirst().run()','pending.remove().run()')
    prefix=prefix.replace('customMap=map;if(failPreview)', 'customMap=map;try{customMapInfo=NativeMapInfo.parse(map==null?MapCatalog113Test.scenario(0,4,false,false):Files.readAllBytes(map.toPath()));}catch(Exception bad){throw new RuntimeException(bad);}if(failPreview)')
    template=(ROOT/'tests/MapOptions113Harness.java').read_text()
    sources['org/openbw/androidtest/MapOptions113Harness.java']=prefix+template.replace('/* PRODUCTION_METHODS */','\n\n'.join(helper.method(surface,n)for n in methods))
    routing={
      'browserEntry':'this::openMapOptions113' in helper.method(surface,'drawMapBrowser'),
      'backClosesOptions':'closeMapOptions113();return;' in helper.method(surface,'modalBack'),
      'backCancelsDelete':'mapDelete113=null;modal="map-options113"' in helper.method(surface,'modalBack'),
      'enterCannotConfirmDeletion':'modal.equals("map-delete113")){return;}' in helper.method(surface,'desktopKey'),
      'modalDrawDispatch':'drawMapOptions113(c)' in helper.method(surface,'drawModal'),
      'importPopulatesCatalog':'NativeMapCatalog113.validator(' in activity,
      'explicitImportRevealsNewMap':'mapFilter113=0;' in helper.method(surface,'mapImportChanged'),
      'mapDescriptionIndependentOfIngameScale':'descriptionPercent' not in helper.method(surface,'drawMapDetails') and 'descriptionPercent' not in helper.method(surface,'prepareMapDetailsText'),
      'emptyFilteredListCannotLaunch':'!customMaps.contains(customMap)' in helper.method(surface,'validateCustomSetup'),
      'modalShieldsBackground':bool(re.search(r'flushMenuButtons\(\);\s*buttons.clear\(\);\s*menuBehindModal=false;\s*drawModal\(c\)',surface)),
    }
    if not all(routing.values()):raise RuntimeError('Routing contracts failed: '+repr(routing))
    for name,code in sources.items():dest=out/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(code)
    generated=[out/n for n in sources];classpath=os.pathsep.join(map(str,[out/'classes',a.json_jar]))
    run('javac',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-classpath',a.json_jar,'-d',out/'classes',*generated,*[SRC/(n+'.java')for n in names],ROOT/'tests/MapCatalog113Test.java',ROOT/'tests/MapFiles92Test.java',ROOT/'tests/MapImport92Test.java'])
    output=run('java',[a.java_home/'bin/java','-Djava.awt.headless=true','-Xmx512m','-classpath',classpath,'org.openbw.androidtest.MapOptions113Harness',assets,out,chk,ROOT/'app/src/main/assets/native/ui-languages.tsv'])
    catalog_output=run('catalog',[a.java_home/'bin/java','-Xmx256m','-classpath',classpath,'org.openbw.androidtest.MapCatalog113Test',chk],300)
    import_output=run('retained-import92',[a.java_home/'bin/java','-Xmx256m','-classpath',classpath,'org.openbw.androidtest.MapImport92Test'])
    stable=before=={n:sha(ROOT/n)for n in before};inputs_stable=all(sha(n)==v for n,v in inputs.items())
    result=json.loads(next(line[7:]for line in output.splitlines()if line.startswith('RESULT ')))
    report={'testedBuild':113,'retainedAdapterBuild':111,'popupOptionsBuild':113,'passed':stable and inputs_stable and result['passed'],'physicalAndroid':False,'assetExtractor':str(extractor),'assetExtractorSha256':sha(extractor),'prebuiltAssetExtractor':bool(a.extractor),'nativeEngineExecuted':False,'sourcesUnchangedDuringRun':stable,'inputsUnchangedDuringRun':inputs_stable,'sourceSha256':before,'inputSha256':inputs,'assetSha256':asset_hashes,'sourceRoutingChecks':routing,'steps':steps,'result':result,'retainedImportChecks':import_output.strip(),'catalog':json.loads(next(line[len('CATALOG_RESULT '):]for line in catalog_output.splitlines()if line.startswith('CATALOG_RESULT '))),'images':[x.name for x in sorted(out.glob('*.png'))],'limits':['Actual production map popup, menu controls, catalog decoder, filters, sorting and deletion run on retained AWT Canvas with caller fonts.','Map archive delivery and preference persistence use host doubles; actual background indexing/deletion and popup callbacks execute against temporary app directories. Keyboard Android dispatch is source-checked.','No physical Android, multi-phone radio or complete gameplay claim.']}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    if not report['passed']:raise RuntimeError('Sources or inputs changed during UI check; rerun after freeze.')
if __name__=='__main__':main()
