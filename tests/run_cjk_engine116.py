#!/usr/bin/env python3
"""Source-bound CJK codecs, production font renderer, and localized MPQ import.

Fixtures are synthetic; no original CJK game archives or physical Android device
are represented by this test. Renderer uses the retained AWT Canvas adapter.
"""
from pathlib import Path
import argparse,ast,hashlib,json,os,struct,subprocess,time

ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def fixtures(out, extra=()):
    crypt=[0]*1280;seed=0x100001;mask=0xffffffff
    for i in range(256):
        for j in range(5):
            seed=(seed*125+3)%0x2aaaab;hi=(seed&65535)<<16
            seed=(seed*125+3)%0x2aaaab;crypt[i+256*j]=hi|(seed&65535)
    def hash_name(name,kind):
        a,b=0x7fed7fed,0xeeeeeeee
        for c in name:
            if c==47:c=92
            elif 97<=c<=122:c-=32
            a=(crypt[kind*256+c]^(a+b))&mask;b=(c+a+b+(b<<5)+3)&mask
        return a
    def encrypt(data,key):
        seed=0xeeeeeeee;coded=bytearray(data)
        for p in range(0,len(data)-3,4):
            word=struct.unpack_from('<I',data,p)[0];seed=(seed+crypt[1024+(key&255)])&mask
            struct.pack_into('<I',coded,p,word^((key+seed)&mask));key=(((~key<<21)+0x11111111)|(key>>11))&mask
            seed=(word+seed+(seed<<5)+3)&mask
        return coded
    rows=[];expected=[]
    def add(name,payload,locale=0,platform=0,encrypted=False,select=True):
        rows.append((name,payload,locale,platform,encrypted))
        if select:expected.append((name,payload,locale))
    for codec,text,locale in [('cp932','音声マリーン',0x411),('cp949','음성마린',0x412),('gbk','声音陆战队',0x804),('big5','聲音陸戰隊',0x404)]:
        name=b'sound\\'+text.encode(codec)+b'.wav';add(name,(codec+' localized payload').encode(),locale,encrypted=True)
    # Both encodings have valid two-byte characters whose trail is backslash.
    # Storm's encrypted basename scan is bytewise, including that trail byte.
    for codec in ('cp932','big5'):
        ch=next(chr(c)for c in range(0x3000,0xa000)if len(chr(c).encode(codec,'ignore'))==2 and chr(c).encode(codec,'ignore')[1]==92)
        add(b'sound\\'+('前'+ch+'音').encode(codec)+b'.wav',(codec+' trail-backslash').encode(),0x411 if codec=='cp932' else 0x404,encrypted=True)
    add(b'sound\\ASCII.WAV',b'ASCII case and slash regression',0)
    expected[-1]=(b'sound/ascii.wav',expected[-1][1],0)
    add(b'rez\\priority.tbl',b'Japanese duplicate',0x411,select=False)
    add(b'rez\\priority.tbl',b'Neutral duplicate',0,select=False)
    add(b'rez\\priority.tbl',b'English priority',0x409)
    add(b'rez\\neutral.tbl',b'Wrong platform',0x409,1,select=False)
    add(b'rez\\neutral.tbl',b'Japanese fallback',0x411,select=False)
    add(b'rez\\neutral.tbl',b'Neutral priority',0)
    add(b'rez\\fallback.tbl',b'Japanese first localized fallback',0x411)
    add(b'rez\\fallback.tbl',b'Korean second localized fallback',0x412,select=False)
    for entry in extra:
        add(*entry)
    hashes=bytearray(b'\xff'*(64*16));blocks=bytearray();payloads=bytearray(b'P'*96)
    for bi,(name,payload,locale,platform,encrypted)in enumerate(rows):
        offset=32+len(payloads);flags=0x80000000;packed=payload
        if encrypted:
            flags|=0x30000;basename=name.replace(b'/',b'\\').split(b'\\')[-1]
            key=((hash_name(basename,3)+offset)^len(payload))&mask
            packed=encrypt(payload+b'\0'*((-len(payload))%4),key)
        slot=hash_name(name,0)&63
        while struct.unpack_from('<I',hashes,slot*16+12)[0]!=mask:slot=(slot+1)&63
        struct.pack_into('<IIHBBI',hashes,slot*16,hash_name(name,1),hash_name(name,2),locale,platform,0,bi)
        blocks.extend(struct.pack('<IIII',offset,len(packed),len(payload),flags));payloads.extend(packed)
    ht=32+len(payloads);bt=ht+len(hashes);size=bt+len(blocks)
    header=struct.pack('<4sIIHHIIII',b'MPQ\x1a',32,size,0,3,ht,bt,64,len(rows))
    archive=out/'localized.mpq';archive.write_bytes(header+payloads+encrypt(hashes,hash_name(b'(hash table)',3))+encrypt(blocks,hash_name(b'(block table)',3)))
    entries=out/'localized.entries';entries.write_text(''.join(f'{n.hex()} {p.hex()} {loc:x}\n'for n,p,loc in expected),encoding='ascii')
    (out/'localized-one.entries').write_text(entries.read_text().splitlines()[0]+'\n',encoding='ascii')
    return archive,entries

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True)
    p.add_argument('--compile-lock',type=Path);p.add_argument('--output',type=Path,default=ROOT/'build-native/cjk-engine116');p.add_argument('--report',type=Path,default=ROOT/'validation/cjk-engine116.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);a.report.unlink(missing_ok=True)
    for stale in ('localized-compact.mpq','localized-compact.stamp','localized-one.mpq','localized-one.stamp'):(out/stale).unlink(missing_ok=True)
    src=ROOT/'app/src/main/java/org/openbw/androidtest'
    names=('NativeArt','ClassicFontCipher','GameLanguage','PortText','NativeMapInfo','NativeScenarioText','EudPlayerNames105','NativeCampaign','BriefingText','NativeData','MissionBundle','CampaignCatalog','MapExpansion116','NativeMapArchive','NearbyProtocol')
    files=[src/(n+'.java')for n in names]+[src/'NativeHud.java',src/'NativeSurface.java',ROOT/'app/src/main/assets/native/ui-languages.tsv',Path(__file__),ROOT/'tests/CjkEngine116Test.java',ROOT/'tests/CjkArchive116Test.java',ROOT/'tests/cjk_mpq116.cpp',ROOT/'tests/run_results46.py',ROOT/'tests/run_menu_recovery.py',ROOT/'patches/native-cjk116.patch']
    # Native dependency closure is taken from the compiler's own depfile below.
    before={str(x.relative_to(ROOT)):sha(x)for x in sorted(set(files))};steps=[]
    inputs={str(a.json_jar.resolve()):sha(a.json_jar)}
    for font in sorted(Path('/usr/share/fonts/opentype/noto').glob('*CJK*')):inputs[str(font.resolve())]=sha(font)
    def run(name,command,timeout=180,expect_success=True):
        start=time.monotonic();r=subprocess.run(list(map(str,command)),cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout)
        log=out/(name+'.log');log.write_text(r.stdout);ok=(r.returncode==0)==expect_success;steps.append(dict(name=name,passed=ok,exitCode=r.returncode,seconds=round(time.monotonic()-start,3),log=str(log),logSha256=sha(log)))
        print(name,'PASS'if ok else'FAIL',flush=True)
        if not ok:print(r.stdout[-7000:]);raise RuntimeError(name+' failed')
        return r.stdout
    tree=ast.parse((ROOT/'tests/run_results46.py').read_text());sources=next(ast.literal_eval(n.value)for n in tree.body if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='sources'for t in n.targets))
    menu=(ROOT/'tests/run_menu_recovery.py').read_text();active=False;env={'sources':sources}
    for node in ast.parse(menu).body:
        code=ast.get_source_segment(menu,node)or''
        if code.startswith("sources.pop('org/openbw/androidtest/Results46Harness.java')"):active=True
        if active:
            if code.startswith("sources['org/openbw/androidtest/NativeBridge.java']"):break
            exec(compile(ast.Module(body=[node],type_ignores=[]),'<retained AWT adapter>','exec'),env)
    sources={n:v for n,v in sources.items()if n.startswith('android/')}
    sources['org/openbw/androidtest/NativeBridge.java']='''package org.openbw.androidtest;import android.graphics.*;
final class NativeBridge{static byte[] archiveTable;static byte[] archiveText(String path){return archiveTable;}static byte[] asset(int slot,String name){return null;}
static int value(int a,int b){return 0;}static String text(int a){return "";}static void sound(byte[] b,int channel,boolean loop){}static boolean playing(int c){return false;}static int campaignSound(int id){return 0;}static void campaignEffect(int id){}static void seekSound(int c,int p){}
static int[] movieOpen(byte[] b,boolean a){return null;}static int[] movieOpenAsset(int s,String p,boolean a){return null;}static void movieFrame(int i,double t,boolean l,Bitmap b){}static void movieClose(int i){}
}'''
    for name,code in sources.items():target=out/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_text(code)
    generated=[out/n for n in sources];classpath=os.pathsep.join(map(str,[out/'classes',a.json_jar]))
    run('javac',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-classpath',a.json_jar,'-d',out/'classes',*generated,*[src/(n+'.java')for n in names],ROOT/'tests/CjkEngine116Test.java',ROOT/'tests/CjkArchive116Test.java'])
    java=[a.java_home/'bin/java','-Xmx96m','-Djava.awt.headless=true','-classpath',classpath]
    result=run('java-cjk',[*java,'org.openbw.androidtest.CjkEngine116Test',out])
    archive,entries=fixtures(out);inputs.update({str(x):sha(x)for x in (archive,entries,out/'localized-one.entries')})
    run('java-archive',[*java,'org.openbw.androidtest.CjkArchive116Test',archive,entries,out])
    binary=out/'cjk-mpq';depfile=out/'cjk-mpq.d';command=['g++','-std=c++17','-O0','-MMD','-MF',depfile,'-I'+str(ROOT/'native-engine'),ROOT/'tests/cjk_mpq116.cpp','-o',binary]
    if a.compile_lock:command=['flock',a.compile_lock,*command]
    # Freeze relevant native files immediately before compiling (other agents
    # may have completed unrelated work during the Java phase).
    native_before={str(f.relative_to(ROOT)):sha(f)for f in (ROOT/'native-engine').rglob('*')if f.is_file()}
    run('native-build',command,1200)
    dependencies=depfile.read_text().replace('\\\n',' ').split(':',1)[1].split()
    for dep in dependencies:
        path=Path(dep).resolve();rel=str(path.relative_to(ROOT))
        if rel.startswith('native-engine/'):before[rel]=native_before[rel]
    run('native-original',[binary,archive,entries]);run('native-compact',[binary,out/'localized-compact.mpq',entries]);run('native-entry',[binary,out/'localized-one.mpq',out/'localized-one.entries'])
    old=out/'negative-control';old.mkdir(exist_ok=True);header=ROOT/'native-engine/data_loading.h';oldheader=old/'data_loading.h';oldheader.write_text(header.read_text().replace('uint8_t c = uint8_t(*str);','char c = *str;'))
    oldbin=old/'cjk-mpq';command=['g++','-std=c++17','-O0','-I'+str(old),'-I'+str(ROOT/'native-engine'),ROOT/'tests/cjk_mpq116.cpp','-o',oldbin]
    if a.compile_lock:command=['flock',a.compile_lock,*command]
    run('negative-control-build',command,1200);run('negative-control-hash',[oldbin,archive,entries],expect_success=False)
    stable=before=={n:sha(ROOT/n)for n in before};unchanged=all(sha(n)==v for n,v in inputs.items())
    binaries={str(x):sha(x)for x in [binary,oldbin,*sorted((out/'classes').rglob('*.class'))]}
    report=dict(testedBuild=116,passed=stable and unchanged,physicalAndroid=False,originalLocalizedGameArchivesTested=False,sourcesUnchangedDuringRun=stable,inputsUnchangedDuringRun=unchanged,sourceSha256=before,inputSha256=inputs,executableSha256=binaries,generatedAdapterSha256={str(x):sha(x)for x in generated},steps=steps,output=result,images=[str(out/'cjk-production-render.png')],limits=['Production Java text/font code runs with the retained AWT graphics adapter and host Noto CJK fallback; Android font fallback requires a real device check.','TBL, CHK, BIN and localized/encrypted MPQ inputs are synthetic; actual Japanese Classic, Korean, and Chinese game installations were not supplied.','Legacy encodings are intrinsically ambiguous: strict UTF-8 wins; confident sampled language evidence selects CJK, otherwise installed language or EUD CP949 remains the fallback.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
