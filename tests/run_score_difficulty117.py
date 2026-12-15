#!/usr/bin/env python3
"""Source-bound actual score parser/font/layout tests; host AWT, not Android.

Core archives stay private. Native stats come from the separate retained UMS117
harness; --ui-only is a development run and cannot emit a passing release report.
"""
from pathlib import Path
import argparse,ast,hashlib,json,os,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--java-home',type=Path,required=True);p.add_argument('--core',type=Path,required=True);p.add_argument('--compile-lock',type=Path)
    p.add_argument('--native-fixtures',type=Path,default=ROOT/'build-native/ums-regression117/score-difficulty117-fixtures')
    p.add_argument('--native-proof',type=Path,default=ROOT/'validation/ums-regression117.json');p.add_argument('--legacy-fixtures',type=Path)
    p.add_argument('--ui-only',action='store_true');p.add_argument('--output',type=Path,default=ROOT/'build-native/score-difficulty117');p.add_argument('--report',type=Path,default=ROOT/'validation/score-difficulty117.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);a.report.unlink(missing_ok=True)
    src=ROOT/'app/src/main/java/org/openbw/androidtest';names=('NativeArt','NativeGlue','NativeResults','CommandHint','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','NativeMapInfo','NativeScenarioText','MapExpansion116')
    files=[src/(n+'.java')for n in names]+[ROOT/'tests/ScoreDifficulty117Test.java',Path(__file__),ROOT/'tests/run_results46.py',ROOT/'tests/run_menu_recovery.py',ROOT/'tests/extract_interface46.cpp',ROOT/'app/src/main/assets/native/ui-languages.tsv']
    before={str(x.relative_to(ROOT)):sha(x)for x in sorted(set(files))};steps=[]
    archives=[(0,a.core/'StarDat.mpq'),(1,a.core/'BrooDat.mpq'),(2,a.core/'patch_rt.mpq')]
    inputs={str(x.resolve()):sha(x)for _,x in archives}
    for font in sorted(Path('/usr/share/fonts/opentype/noto').glob('*CJK*')):inputs[str(font.resolve())]=sha(font)
    producer=None;consumed={}
    if not a.ui_only:
        for level in range(4):
            f=a.native_fixtures/('score-difficulty-'+str(level)+'.stats');consumed[str(f.resolve())]=sha(f)
        inputs.update(consumed);proof=json.loads(a.native_proof.read_text())
        if not(proof.get('passed') and proof.get('build')==117 and proof.get('scoreChecks',{}).get('passed') and proof.get('scoreChecks',{}).get('testedBuild')==117):raise RuntimeError('Native score producer has no passing117 receipt')
        if proof.get('scoreFixtureSha256')!=consumed:raise RuntimeError('Native producer does not exactly match consumed score fixtures')
        producer=dict(path=str(a.native_proof.resolve().relative_to(ROOT)),sha256=sha(a.native_proof));inputs[str(a.native_proof.resolve())]=producer['sha256']
    if a.legacy_fixtures:
        if a.ui_only:raise RuntimeError('Legacy native stats require the full native-fixture gate')
        legacy=list(a.legacy_fixtures.glob('*.stats'))
        if not legacy:raise RuntimeError('No exported legacy stats')
        inputs.update({str(f.resolve()):sha(f)for f in legacy})
    def run(name,command,timeout=180):
        start=time.monotonic();r=subprocess.run(list(map(str,command)),cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout)
        log=out/(name+'.log');log.write_text(r.stdout);steps.append(dict(name=name,passed=r.returncode==0,exitCode=r.returncode,seconds=round(time.monotonic()-start,3),log=str(log),logSha256=sha(log)))
        print(name,'PASS'if r.returncode==0 else'FAIL',flush=True)
        if r.returncode:print(r.stdout[-7000:]);raise RuntimeError(name+' failed')
        return r.stdout
    extract=out/'extract-interface';dep=out/'extract-interface.d';command=['g++','-std=c++17','-O0','-MMD','-MF',dep,'-I'+str(ROOT/'native-engine'),ROOT/'tests/extract_interface46.cpp','-o',extract]
    if a.compile_lock:command=['flock',a.compile_lock,*command]
    native_before={str(x.relative_to(ROOT)):sha(x)for x in (ROOT/'native-engine').rglob('*')if x.is_file()}
    run('build-extractor',command,1200)
    for f in dep.read_text().replace('\\\n',' ').split(':',1)[1].split():
        rel=str(Path(f).resolve().relative_to(ROOT));before[rel]=native_before.get(rel,before.get(rel,sha(ROOT/rel)))
    assets=out/'assets';asset_names=['rez/gluscore.bin']+[prefix+'font'+size+'.fnt'for prefix in ['font/','files/font/']for size in ['8','10','14','16','16x']]
    for key in ('tv','td','zv','zd','pv','pd'):
        asset_names+=['glue/score'+key+'/'+n for n in ('pmain.pcx','pinset.pcx','scorebox.pcx','untab.pcx','iscore.grp')]
        asset_names+=['glue/pal'+key+'/'+n for n in ('backgnd.pcx','tfont.pcx','teffect.pcx')]
    extracted={}
    for name in asset_names:
        for slot,archive in archives:
            dest=assets/str(slot)/name;dest.parent.mkdir(parents=True,exist_ok=True)
            r=subprocess.run([str(extract),str(archive),name,str(dest)],stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
            if r.returncode:dest.unlink(missing_ok=True)
            else:extracted[str(dest)]=sha(dest)
    tree=ast.parse((ROOT/'tests/run_results46.py').read_text());sources=next(ast.literal_eval(n.value)for n in tree.body if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='sources'for t in n.targets))
    menu=(ROOT/'tests/run_menu_recovery.py').read_text();active=False;env={'sources':sources}
    for node in ast.parse(menu).body:
        code=ast.get_source_segment(menu,node)or''
        if code.startswith("sources.pop('org/openbw/androidtest/Results46Harness.java')"):active=True
        if active:
            if code.startswith("sources['org/openbw/androidtest/NativeBridge.java']"):break
            exec(compile(ast.Module(body=[node],type_ignores=[]),'<retained AWT adapter>','exec'),env)
    sources={n:v for n,v in sources.items()if n.startswith('android/')}
    sources['org/openbw/androidtest/NativeBridge.java']='''package org.openbw.androidtest;import android.graphics.*;import java.nio.file.*;
final class NativeBridge{static Path root;static byte[] archiveText(String path){return null;}static byte[] asset(int slot,String name){try{return Files.readAllBytes(root.resolve(Integer.toString(slot)).resolve(name));}catch(Exception e){return null;}}
static int[] movieOpen(byte[] b,boolean a){return null;}static int[] movieOpenAsset(int s,String p,boolean a){return null;}static void movieFrame(int i,double t,boolean l,Bitmap b){}static void movieClose(int i){}
}'''
    sources['org/openbw/androidtest/NativeHud.java']='''package org.openbw.androidtest;final class NativeHud{static int number(String[] f,int i,int d){try{return Integer.parseInt(f[i]);}catch(Exception e){return d;}}}'''
    for name,code in sources.items():target=out/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_text(code)
    generated=[out/n for n in sources];classes=out/'classes'
    run('javac',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*generated,*[src/(n+'.java')for n in names],ROOT/'tests/ScoreDifficulty117Test.java'])
    command=[a.java_home/'bin/java','-Xmx384m','-Djava.awt.headless=true','-cp',classes,'org.openbw.androidtest.ScoreDifficulty117Test',assets,out,ROOT/'app/src/main/assets/native/ui-languages.tsv']
    if not a.ui_only:command.append(a.native_fixtures)
    if a.legacy_fixtures:command.append(a.legacy_fixtures)
    result=run('java-score',command,300);summary=json.loads(next(x[7:]for x in result.splitlines()if x.startswith('RESULT ')))
    stable=before=={n:sha(ROOT/n)for n in before};unchanged=all(sha(n)==v for n,v in inputs.items())
    report=dict(testedBuild=117,passed=not a.ui_only and stable and unchanged and summary['nativeRows']==16,developmentUiOnly=a.ui_only,physicalAndroid=False,nativeProducerReport=producer,sourceSha256=before,inputSha256=inputs,sourceUnchangedDuringRun=stable,inputsUnchangedDuringRun=unchanged,steps=steps,result=summary,extractedAssetSha256=extracted,executableSha256={str(x):sha(x)for x in [extract,*sorted(classes.rglob('*.class'))]},generatedAdapterSha256={str(x):sha(x)for x in generated},images=[str(x)for x in sorted(out.glob('score-*.png'))],limits=['Production Java score parser/font/layout on the retained AWT Canvas adapter; no physical Android device tested.','Screens use caller-owned original English artwork/bitmap fonts and host Noto CJK fallback; actual localized game installations were not tested.','Native save/replay/roster guard checks are reported separately by validation/ums-regression117.json; this test consumes their exact stats output.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(result.strip());return 0 if (a.ui_only or report['passed'])else 1
if __name__=='__main__':raise SystemExit(main())
