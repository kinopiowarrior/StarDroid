#!/usr/bin/env python3
"""Cold-install and -r upgrade smoke for a dedicated, clean, rootable AOSP emulator.
Usage: run_install_smoke198.py --apk CURRENT --previous PREVIOUS --save REAL_SAVE --adb ADB --serial SERIAL
Only state installed by this run is removed. Requires a running English-language
AOSP emulator with DocumentsUI; an existing StarDroid installation is never reset.
"""
from pathlib import Path
import argparse,hashlib,json,os,re,shutil,subprocess,sys,time,zipfile,xml.etree.ElementTree as ET

APP='org.openbw.androidtest'
DOCUMENT_PACKAGES={'com.android.documentsui','com.google.android.documentsui'}
OWNER='40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
ROOT=Path(__file__).resolve().parents[1]
class Missing(Exception):pass

def package_info(apk,tag,code,toolset):
    build=toolset/'android-15'
    badging=run(build/'aapt','dump','badging',apk).decode()
    package=next(line for line in badging.splitlines() if line.startswith('package:'))
    fields=dict(re.findall(r"(\w+)='([^']*)'",package))
    if (fields.get('name'),fields.get('versionName'),fields.get('versionCode'))!=(APP,tag,str(code)):
        raise AssertionError('Unexpected package or version in '+apk.name)
    abis=next(line for line in badging.splitlines() if line.startswith('native-code:'))
    if set(re.findall(r"'([^']+)'",abis))!={'arm64-v8a','x86_64'}:
        raise AssertionError('Unexpected supported ABIs in '+apk.name)
    jvm=toolset/'jdk-17.0.21+9/bin/java'
    signature=run(jvm if jvm.is_file() else 'java','-jar',build/'lib/apksigner.jar','verify','--verbose','--print-certs',apk).decode()
    if 'Signer #1 certificate SHA-256 digest: '+OWNER not in signature or not all(
            re.search(r'Verified using '+v+r' scheme .*: true',signature) for v in ('v2','v3')):
        raise AssertionError('Invalid owner signing certificate or signature in '+apk.name)
    return {'version':tag,'versionCode':code,'package':APP,'signerSha256':OWNER,
            'apkSha256':hashlib.sha256(apk.read_bytes()).hexdigest(),'v2':True,'v3':True,
            'abis':['arm64-v8a','x86_64']}

def run(*arguments,input_bytes=None,timeout=90,allowed_failure=False):
    proc=subprocess.run([str(x) for x in arguments],input=input_bytes,capture_output=True,timeout=timeout)
    if proc.returncode!=0 and not allowed_failure:
        raise RuntimeError((proc.stderr or proc.stdout).decode(errors='replace')[:1400])
    return proc.stdout

def saved_slot(path):
    with zipfile.ZipFile(path) as slot:
        details=json.loads(slot.read('manifest.json'))
        state=slot.read('state.bin')
        if not state.startswith(b'OBWSAV1') or hashlib.sha256(state).hexdigest()!=details['stateSha256']:
            raise AssertionError('The supplied slot does not contain an intact StarDroid snapshot.')
        map_name='map.sparse' if details['format']==2 else 'map.mpq'
        with slot.open(map_name) as game_map:
            if hashlib.file_digest(game_map,'sha256').hexdigest()!=details['mapSha256']:
                raise AssertionError('The saved map hash is invalid.')
        return {'stateSchema':int.from_bytes(state[8:12],'little'),'frame':details['frame'],
                'mapSha256':details['mapSha256'],'saveSha256':hashlib.sha256(path.read_bytes()).hexdigest()}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--apk',type=Path,required=True);p.add_argument('--previous',type=Path,required=True)
    p.add_argument('--save',type=Path,required=True);p.add_argument('--adb',default='adb')
    p.add_argument('--tools',type=Path,default=ROOT/'.tools',help='Offline Android SDK tool bundle')
    p.add_argument('--serial');p.add_argument('--receipt',type=Path);opts=p.parse_args()
    report={'version':'1.9.17','build':198,'item':82,'status':'not-run','steps':[]}
    owned=False;adb=None
    try:
        if opts.apk.is_file() and opts.previous.is_file():
            report['hostPackageInspection']=[package_info(opts.previous,'1.9.16',197,opts.tools),
                                             package_info(opts.apk,'1.9.17',198,opts.tools)]
        if opts.save.is_file():report['preparedSave']=saved_slot(opts.save)
        try:devices=run(opts.adb,'devices').decode()
        except FileNotFoundError:raise Missing('Android platform-tools adb is not installed.')
        ids=[line.split()[0] for line in devices.splitlines() if line.strip().endswith('\tdevice')]
        serial=opts.serial or (ids[0] if len(ids)==1 else None)
        if serial not in ids:
            sdk_roots=[Path(value) for key in ('ANDROID_HOME','ANDROID_SDK_ROOT') if (value:=os.environ.get(key))]
            avd_path=Path(os.environ.get('ANDROID_AVD_HOME',Path.home()/'.android/avd'))
            report['hostEnvironment']={'connectedAdbDevices':len(ids),'kvmAvailable':Path('/dev/kvm').exists(),
                    'emulatorBinaryFound':bool(shutil.which('emulator')) or any((r/'emulator/emulator').is_file() for r in sdk_roots),
                    'configuredAvds':len(list(avd_path.glob('*.ini')))}
            raise Missing('No dedicated Android emulator is connected to adb.')
        adb=lambda *a,**kw:run(opts.adb,'-s',serial,*a,**kw)
        qemu=adb('shell','getprop','ro.kernel.qemu').strip()==b'1' or adb('shell','getprop','ro.boot.qemu').strip()==b'1'
        if not qemu:raise Missing('The selected adb target is not an emulator.')
        if adb('shell','pm','path',APP,allowed_failure=True).strip().startswith(b'package:'):raise Missing('Use an emulator without a preexisting StarDroid installation.')
        if not all(f.is_file() for f in (opts.apk,opts.previous,opts.save)):raise Missing('Supply both release APKs and an actual prepared save file.')
        adb('root');adb('wait-for-device')
        if adb('shell','id','-u').strip()!=b'0':raise Missing('A rootable AOSP test image is needed to verify the private save after upgrade.')
        report['serial']=serial
        report['device']={k:adb('shell','getprop',k).decode().strip() for k in ('ro.build.version.sdk','ro.product.cpu.abi','ro.product.model')}
        def hierarchy():
            adb('shell','uiautomator','dump','/sdcard/window198.xml')
            return ET.fromstring(adb('shell','cat','/sdcard/window198.xml'))
        def wait_node(predicate):
            until=time.monotonic()+35
            while time.monotonic()<until:
                try:
                    node=next((n for n in hierarchy().iter('node') if predicate(n)),None)
                    if node is not None:return node
                except (ET.ParseError,RuntimeError):pass
                time.sleep(0.5)
            raise AssertionError('Expected Android screen or control did not appear.')
        def find_text(*labels):
            return wait_node(lambda e:e.get('text','').casefold() in {t.casefold() for t in labels})
        def tap(node):
            x,y,r,b=map(int,re.findall(r'\d+',node.attrib['bounds']))
            adb('shell','input','tap',str((x+r)//2),str((y+b)//2))
        def launch():
            adb('shell','am','force-stop',APP)
            text=adb('shell','am','start','-W','-n',APP+'/.MainActivity').decode()
            if 'Status: ok' not in text:raise AssertionError(text[:1000])
        def install(apk,upgrade=False):
            nonlocal owned
            result=adb('install',*(['-r'] if upgrade else []),apk.resolve()).decode()
            if 'Success' not in result:raise AssertionError(result[:1000])
            owned=True
        install(opts.apk);launch()
        find_text('Game data update required');report['steps'].append('Fresh sealed APK cold-launched into no-data guidance.')
        tap(find_text('Import files'))
        wait_node(lambda e:e.get('package') in DOCUMENT_PACKAGES)
        report['steps'].append('Tapping Import files opened the Android document picker.')
        adb('shell','input','keyevent','BACK')
        adb('uninstall',APP);owned=False
        install(opts.previous);launch();find_text('Game data update required')
        adb('shell','am','force-stop',APP)
        private='/data/user/0/'+APP
        uid=adb('shell','stat','-c','%u',private).decode().strip()
        if not uid.isdigit():raise RuntimeError('Cannot identify test app data owner.')
        save=private+'/files/saves/slot-1.obwsave'
        prefs=private+'/shared_prefs/native-settings.xml'
        adb('shell','mkdir','-p',private+'/files/saves',private+'/shared_prefs')
        adb('push',opts.save.resolve(),save)
        previous_settings=adb('exec-out','cat',prefs,allowed_failure=True)
        settings=ET.fromstring(previous_settings) if previous_settings.lstrip().startswith(b'<') else ET.Element('map')
        values={'profiles':'["Smoke198"]','profile':'Smoke198'}
        for key,value in values.items():
            for node in list(settings):
                if node.get('name')==key:settings.remove(node)
            ET.SubElement(settings,'string',name=key).text=value
        fixture=ET.tostring(settings,encoding='utf-8',xml_declaration=True)
        adb('shell','cat > '+prefs,input_bytes=fixture)
        adb('shell','chown',uid+':'+uid,private+'/files/saves',save,prefs)
        adb('shell','restorecon','-R',private+'/files/saves',prefs)
        install(opts.apk,True);launch();find_text('Game data update required')
        if adb('exec-out','cat',save)!=opts.save.read_bytes():raise AssertionError('Saved game changed across upgrade.')
        upgraded=ET.fromstring(adb('exec-out','cat',prefs))
        restored={node.get('name'):node.text for node in upgraded.findall('string')}
        if any(restored.get(k)!=v for k,v in values.items()):raise AssertionError('Player profile changed across upgrade.')
        report['steps']+=['1.9.16 launched and a real saved game and player profile were prepared.',
                          'Android installed 1.9.17 in place, cold-launched it and preserved the stored player profile and the saved game bytes.']
        report['status']='pass'
    except Missing as exc:report['reason']=str(exc)
    except Exception as exc:report.update(status='fail',reason=str(exc))
    finally:
        if adb is not None and owned:adb('uninstall',APP,allowed_failure=True)
    text=json.dumps(report,indent=2)+'\n';sys.stdout.write(text)
    if opts.receipt:opts.receipt.write_text(text)
    return {'pass':0,'not-run':2,'fail':1}[report['status']]
if __name__=='__main__':sys.exit(main())
