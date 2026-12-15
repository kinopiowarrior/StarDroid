#!/usr/bin/env python3
"""Source-bound compatibility receipts, transactional failure paths, and launch gates.

Uses production Java importers with synthetic sprite/CASC payloads, and extracts
the actual Activity/surface guard methods into a small Android-free UI adapter.
"""
import argparse, hashlib, json, subprocess, time
from pathlib import Path
from run_lobby_ui94 import method

R = Path(__file__).resolve().parents[1]
SRC = R / 'app/src/main/java/org/openbw/androidtest'
NAMES = '''ArchiveImports NativeArchive ZipImportBounds ProjectFiles CampaignCatalog CampaignData
CinematicCatalog InterfaceData MissionBundle GameContent ContentImportTransaction GameContentImport
StoryData MusicData NativeData NativeMapArchive NearbyProtocol Hd2SpritePack RemasteredPack CarbotPack141
InstallationArchive140 ClassicImages140 ClassicStrings140 ClassicLayouts140 RemasteredClassic140
RemasteredLocales149 ImportGeneration160'''.split()

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def gate_source(activity, surface):
    return '''package org.openbw.androidtest;
import java.io.*; import java.nio.file.*;
final class ImportGate160Test {
  static int checks;
  static void need(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
  static final class PortText {static String text(String s){return s;}}
  interface Listener {void click(Object dialog,int which);}
  static final class AlertDialog {
    boolean showing,cancelable=true; String title,message; Listener folder,archive,options;
    boolean isShowing(){return showing;} void show(){showing=true;}
    static final class Builder {
      final AlertDialog d=new AlertDialog(); Builder(Activity ignored){}
      Builder setTitle(String s){d.title=s;return this;} Builder setMessage(String s){d.message=s;return this;}
      Builder setCancelable(boolean b){d.cancelable=b;return this;}
      Builder setPositiveButton(String s,Listener l){need(s.equals("Import folder"),"Folder label");d.folder=l;return this;}
      Builder setNegativeButton(String s,Listener l){need(s.equals("Import archive"),"Archive label");d.archive=l;return this;}
      Builder setNeutralButton(String s,Listener l){need(s.equals("App Options"),"Options escape");d.options=l;return this;}
      AlertDialog create(){return d;}
    }
  }
  static final class GameDataStorage {static boolean available(Activity a){return a.storage;}}
  static final class Activity {
    File root; String dataRecoveryIssue=""; static final String[] MPQS={"STARDAT.MPQ","BROODAT.MPQ","patch_rt.mpq"};
    boolean storage=true,destroyed,busy,importPromptShown160; AlertDialog importPrompt160;
    int home,folders,archives; Activity(File r){root=r;}
    File hd2SpriteRoot(){return new File(root,"graphics");} File dataDir(){return new File(root,"mpq");}
    boolean isDestroyed(){return destroyed;} boolean busy(){return busy;} void runOnUiThread(Runnable r){r.run();}
    void showHome(){home++;} void pickInstallationFolder149(){folders++;} void pickFileData149(){archives++;}
''' + '\n'.join(method(activity, n) for n in ['ready', 'importsCurrent160', 'requestRequiredImport160', 'showRequiredImportDialog160']) + '''
  }
  static final class Surface { final Activity activity; Surface(Activity a){activity=a;}
''' + method(surface, 'requireCurrentImports160') + '''
  }
  public static void main(String[] args)throws Exception {
    Activity a=new Activity(new File(args[0])); a.dataDir().mkdirs();
    for(String name:Activity.MPQS)Files.write(new File(a.dataDir(),name).toPath(),new byte[32]);
    Surface s=new Surface(a); need(a.ready()&&s.requireCurrentImports160(),"Classic-only blocked");
    File p=new File(a.hd2SpriteRoot(),"pack-old"); p.mkdirs(); Hd2SpritePack.select(a.hd2SpriteRoot(),p,false);
    need(!a.ready()&&!s.requireCurrentImports160(),"Stale SD-selected generation entered engine");
    need(a.home==1&&a.importPrompt160.isShowing()&&!a.importPrompt160.cancelable,"Required prompt absent");
    AlertDialog first=a.importPrompt160; a.requestRequiredImport160();
    need(a.importPrompt160==first,"Duplicate modal");
    first.folder.click(null,0); first.archive.click(null,0);
    need(a.folders==1&&a.archives==1,"Wrong import picker routing");
    need(!a.ready(),"Opening importer acknowledged migration");
    need(first.options==null,"Options unexpectedly starts gameplay");
    first.showing=false; need(!a.ready(),"Dismissing to options acknowledged migration");
    a.busy=true; int homes=a.home; a.requestRequiredImport160(); need(a.home==homes,"Busy import interrupted");
    a.busy=false; a.destroyed=true; a.requestRequiredImport160(); need(a.home==homes,"Destroyed UI opened");
    a.destroyed=false; a.storage=false; a.showRequiredImportDialog160(); need(!first.showing,"Unavailable storage picker prompted");
    a.storage=true; ImportGeneration160.committed(p,false);
    need(a.ready()&&s.requireCurrentImports160(),"Successful import still gated");
    a.requestRequiredImport160(); need(a.home==homes,"Current data prompted again");
    a.dataRecoveryIssue="recover"; need(!a.ready(),"Recovery guard bypassed");
    a.dataRecoveryIssue=""; a.storage=false; need(!a.ready(),"Storage guard bypassed");
    System.out.println("RESULT {\\"passed\\":true,\\"checks\\":"+checks+"}");
  }
}
'''

def main():
    p=argparse.ArgumentParser(); p.add_argument('--jdk',type=Path,default=R/'.tools/jdk-17.0.21+9')
    p.add_argument('--json-jar',type=Path,default=R/'build-native/audio151/json-20240303.jar')
    p.add_argument('--output',type=Path,default=R/'build-native/import-generation160'); a=p.parse_args()
    out=a.output.resolve(); out.mkdir(parents=True,exist_ok=True)
    if any(out.iterdir()):raise SystemExit('Output must be empty')
    files=[SRC/(n+'.java') for n in NAMES]+[SRC/'MainActivity.java',SRC/'NativeSurface.java',
        R/'tests/ImportGeneration160Test.java', R/'tests/RemasteredImport126Test.java',
        R/'tests/run_lobby_ui94.py',Path(__file__).resolve(),R/'native/remastered/casc_import.cpp',R/'docs/IMPORT_GENERATION160.md']
    before={str(x.relative_to(R)):sha(x) for x in files}; steps=[]
    def run(label,cmd):
        t=time.monotonic(); r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=180)
        (out/(str(len(steps))+'.log')).write_text(r.stdout+r.stderr)
        if r.returncode:raise RuntimeError(label+': '+(r.stdout+r.stderr)[-10000:])
        steps.append({'name':label,'seconds':round(time.monotonic()-t,3),'output':r.stdout.strip()});print(label,'PASS',flush=True)
        return r.stdout
    activity=(SRC/'MainActivity.java').read_text(); surface=(SRC/'NativeSurface.java').read_text()
    # Entry-point guards are checked before their first state-changing/JNI path;
    # these source assertions supplement the executed actual guard methods.
    guarded=['resume','title','loadArchives','startReplay','openNearby','loadMission152','loadSlot','startSkirmish','startMission']
    for name in guarded:
        body=method(surface,name); assert 'requireCurrentImports160()' in body,name
    assert 'if(!requireCurrentImports160())throw new IOException' in method(surface,'loadArchives')
    assert 'public long[] prepare(' in surface and 'if(!requireCurrentImports160())throw new IOException' in surface[surface.index('public long[] prepare('):], 'Room preparation gate'
    assert 'else if (!importsCurrent160())showHome();' in method(activity,'onResume')
    assert '!importsCurrent160()' in method(activity,'showMapImportMenu')
    assert '!importsCurrent160()' in method(activity,'showHome') and 'root.post(this::showRequiredImportDialog160)' in method(activity,'showHome')
    generated=out/'src/org/openbw/androidtest'; generated.mkdir(parents=True)
    bridge=generated/'NativeBridge.java'; bridge.write_text('package org.openbw.androidtest; final class NativeBridge {static byte[] mapScenario(String path)throws java.io.IOException{throw new java.io.IOException("No native map fixture");}}\n')
    gate=generated/'ImportGate160Test.java'; gate.write_text(gate_source(activity,surface))
    classes=out/'classes'; classes.mkdir(); production=[SRC/(n+'.java') for n in NAMES]
    run('Compile production importers and extracted UI guards',[a.jdk/'bin/javac','--release','8','-cp',a.json_jar,'-d',classes,*production,R/'tests/RemasteredImport126Test.java',R/'tests/ImportGeneration160Test.java',bridge,gate])
    results=[]
    for name,area in [('ImportGeneration160Test','transactions'),('ImportGate160Test','gates')]:
        output=run(name,[a.jdk/'bin/java','-ea','-Xmx384m','-cp',str(classes)+':'+str(a.json_jar),'org.openbw.androidtest.'+name,out/area])
        results.append(json.loads([line[7:] for line in output.splitlines() if line.startswith('RESULT ')][-1]))
    assert before=={str(x.relative_to(R)):sha(x) for x in files}, 'Source changed during test'
    report={'passed':True,'build':160,'requiredExtractionRevision':1,'sourceSha256':before,'sourceUnchangedDuringRun':True,
        'results':results,'guardedEntries':guarded+['RoomMatch.Engine.prepare','MainActivity.ready','MainActivity.onResume','MainActivity.showMapImportMenu'],
        'steps':steps,'physicalDeviceTested':False,
        'scope':'Actual Java transaction/selection/receipt code with synthetic graphics and an injected CASC extractor; actual ContentImportTransaction failure after companion commit; actual extracted Activity and Surface guards on a minimal UI adapter. Raw MPQ Classic-only, SD/HD/Carbot shared receipt, cancel/failure preservation, downgrade prevention, parser and picker checks. No real CASC decode or Android UI rendering is claimed.'}
    (R/'validation/import-generation160.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(results))

if __name__=='__main__':main()
