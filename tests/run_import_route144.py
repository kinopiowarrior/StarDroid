#!/usr/bin/env python3
"""Exercise actual installation import picker methods with authored Android adapters."""
import hashlib,json,os,shutil,subprocess
from pathlib import Path
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
OUT=ROOT/'build-native/import-route144';PKG=OUT/'org/openbw/androidtest';PKG.mkdir(parents=True,exist_ok=True)
source=(SRC/'MainActivity.java').read_text()
methods='\n'.join(method(source,n) for n in ['pickData','pickClassicData144','pickInstallation144','pickRemasteredGraphics'])
(PKG/'ImportRoute144.java').write_text('''package org.openbw.androidtest;
import java.io.*;
public final class ImportRoute144 {
  static int checks;
  static void check(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
  static final int PICK_DATA=10,PICK_HD2_SPRITES=14,PICK_REMASTERED_FOLDER=15;
  boolean occupied,allowed=true,throwPicker;int request=-1,hits,home;String notice="";Intent intent;
  boolean busy(){return occupied;} boolean graphicsChangesAllowed133(){return allowed;}
  void showHome(){home++;}
  void startActivityForResult(Intent pick,int code){if(throwPicker)throw new android.content.ActivityNotFoundException();intent=pick;request=code;hits++;}
  static final class GameDataStorage {static boolean live=true;static boolean available(Object ignored){return live;}}
  static final class Intent {
    static final String ACTION_OPEN_DOCUMENT_TREE="tree",ACTION_OPEN_DOCUMENT="document",CATEGORY_OPENABLE="openable",EXTRA_ALLOW_MULTIPLE="multiple";
    static final int FLAG_GRANT_READ_URI_PERMISSION=1,FLAG_GRANT_PERSISTABLE_URI_PERMISSION=64;
    String action,type,category;boolean multiple;int flags;
    Intent(String value){action=value;}Intent setType(String value){type=value;return this;}Intent addCategory(String value){category=value;return this;}
    Intent putExtra(String name,boolean value){multiple=value;return this;}Intent addFlags(int value){flags|=value;return this;}
  }
  static final class AlertDialog {
    interface Choice {void select(Object dialog,int which);}
    static Builder last;
    static final class Builder {
      String title,cancel;String[] labels;Choice choice;
      Builder(Object unused){}Builder setTitle(String value){title=value;return this;}
      Builder setItems(String[] values,Choice callback){labels=values;choice=callback;return this;}
      Builder setNegativeButton(String label,Object unused){cancel=label;return this;}
      void show(){last=this;}
    }
  }
''' + methods + '''
  public static void main(String[] args)throws Exception{
    PortText.load(new FileInputStream(args[0]));
    for(String language:new String[]{"en","ru","de","es","fr","zh","zh-TW","ko","ja"}){
      PortText.select(language);ImportRoute144 a=new ImportRoute144();a.pickData();
      check(AlertDialog.last.labels.length==3,"Three supported import routes");
      check(AlertDialog.last.title.equals(PortText.known("Import game files")),"Picker title language");
      check(AlertDialog.last.cancel.equals(PortText.known("Cancel")),"Picker cancel language");
      for(String label:AlertDialog.last.labels)check(!label.isEmpty(),"Translated import route present");
      if(!language.equals("en"))check(!AlertDialog.last.labels[0].equals("StarCraft installation folder (Data + .build.info)"),"Installation choice translated");
      for(int which=0;which<3;which++){
        a.pickData();AlertDialog.last.choice.select(null,which);
        check(a.request==new int[]{15,14,10}[which],"Correct legacy/CASC result handler");
        check(a.intent.flags==65,"Read and persistent grant only");
        check(a.intent.action.equals(which==0?"tree":"document"),"Folder/archive picker kind");
        if(which>0){check(a.intent.multiple,"Split RAR/multiple MPQs allowed");check(a.intent.type.equals("*/*")&&a.intent.category.equals("openable"),"All original supported file types retained");}
      }
      a.pickRemasteredGraphics();check(AlertDialog.last.title.equals(PortText.known("Import StarCraft installation")),"Installation title language");
      for(int which=0;which<2;which++){a.pickRemasteredGraphics();AlertDialog.last.choice.select(null,which);check(a.request==(which==0?15:14),"Both entry points route identically");}
    }
    ImportRoute144 a=new ImportRoute144();AlertDialog.last=null;a.occupied=true;a.pickData();a.pickRemasteredGraphics();a.pickClassicData144();a.pickInstallation144(true);check(AlertDialog.last==null&&a.hits==0,"Busy import prevented");
    a.occupied=false;GameDataStorage.live=false;a.pickData();a.pickClassicData144();a.pickInstallation144(false);check(AlertDialog.last==null&&a.hits==0,"Unavailable storage prevents import");
    GameDataStorage.live=true;a.allowed=false;a.pickRemasteredGraphics();a.pickInstallation144(true);check(AlertDialog.last==null&&a.hits==0,"Existing gameplay guard retained");
    a.allowed=true;a.throwPicker=true;a.pickInstallation144(true);check(a.home==1&&!a.notice.isEmpty(),"Missing picker fails visibly");
    a.pickClassicData144();check(a.home==2&&!a.notice.isEmpty(),"Original missing picker fails visibly");
    System.out.println("RESULT {\\"passed\\":true,\\"checks\\":"+checks+"}");
  }
}
''')
android=OUT/'android/content';android.mkdir(parents=True,exist_ok=True)
(android/'ActivityNotFoundException.java').write_text('package android.content;public class ActivityNotFoundException extends RuntimeException {}\n')
classes=OUT/'classes';classes.mkdir(exist_ok=True)
jdk=os.environ.get('JAVA_HOME')
def java(name):return str(Path(jdk)/'bin'/name)if jdk else shutil.which(name)
files=[SRC/'MainActivity.java',SRC/'PortText.java',ROOT/'app/src/main/assets/native/ui-languages.tsv',Path(__file__)]
before={str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in files}
subprocess.run([java('javac'),'-encoding','UTF-8','-d',str(classes),str(PKG/'ImportRoute144.java'),str(android/'ActivityNotFoundException.java'),str(SRC/'PortText.java')],check=True)
r=subprocess.run([java('java'),'-ea','-cp',str(classes),'org.openbw.androidtest.ImportRoute144',str(files[2])],check=True,text=True,capture_output=True)
assert before=={str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in files},'Source changed during test'
report={'passed':True,'build':144,'physicalAndroid':False,'scope':'Actual MainActivity import picker methods and PortText; Android adapter tests for folder/archive/original routing, grants, split archives, busy/storage/gameplay guards, missing picker, nine interface languages.','result':json.loads(r.stdout.split('RESULT ')[1]),'sourceSha256':before}
(ROOT/'validation/import-route144.json').write_text(json.dumps(report,indent=2)+'\n')
print(r.stdout,end='')
