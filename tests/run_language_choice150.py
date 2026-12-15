#!/usr/bin/env python3
"""Execute current language-choice callbacks, capabilities and translations on host adapters."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,re,subprocess
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def module(name,path):
 spec=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
def block(source,start):
 a=source.index(start);b=source.index('{',a);depth=1;i=b+1
 while depth:
  depth+=(source[i]=='{')-(source[i]=='}');i+=1
 return source[a:i]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/language-choice150.json');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 old=module('adapters149',ROOT/'tests/run_import_ui149.py');m=module('extract94',ROOT/'tests/run_lobby_ui94.py')
 activity=(SRC/'MainActivity.java').read_text();runtime=(SRC/'GameLocales149.java').read_text()
 names=['refreshLanguage','languagePreference149','languageValue149','languageChoiceLabel150','chooseLanguage149','checkLanguageData150','showLanguageChoices150','languageChoiceReady150','applyLanguage149','applyLanguage150','applyCheckedLanguage150']
 methods={n:m.method(activity,n) for n in names}
 start=activity.index('    LinearLayout language = section(panel, "Languages");');end=activity.index('    noticeView = ',start);language=activity[start:end]
 assert language.index('button(language, languageValue149')<language.index('"Menus, buttons and unit names."')
 assert language.index('() -> chooseLanguage149(false)')<language.index('"Briefings, campaign text, voices and movies.')<language.index('"Download the language in StarCraft')
 assert 'private int languageCheck150;' in activity
 # These capability semantics are extracted verbatim, not reimplemented in the adapter.
 cap=block(runtime,'  static final class Capability {')
 runtime_methods={n:m.extract_method(runtime,re.search(r'^  static [^{}\n;]+\b'+n+r'\(',runtime,re.M)) for n in ['code','languageName','allCodes150','builtin150']}
 fields='\n'.join(re.search(r'^  private static final String\[\] '+n+r' = .*;',runtime,re.M).group(0) for n in ['CODES','TAGS','BUILTIN'])
 tracked=[SRC/'MainActivity.java',SRC/'GameLocales149.java',SRC/'PortText.java',SRC/'GameDataOperation.java',ROOT/'app/src/main/assets/native/ui-languages.tsv',Path(__file__),ROOT/'tests/LanguageChoice150Harness.java.in',ROOT/'tests/run_import_ui149.py',ROOT/'tests/run_lobby_ui94.py']
 before={str(f.relative_to(ROOT)):sha(f) for f in tracked}
 historical=[ROOT/'tests/run_import_ui149.py',ROOT/'tests/ImportUi149Harness.java.in',ROOT/'tests/run_game_archive149.py',ROOT/'tests/GameArchive149Harness.java.in',ROOT/'validation/import-ui149.json',ROOT/'validation/game-archive149.json']
 baseline=ROOT.parent.parent/'work187/StarDroid-1.8.7'
 retained={str(f.relative_to(ROOT)):sha(f) for f in historical};assert all(sha(f)==sha(baseline/f.relative_to(ROOT)) for f in historical),'Historical 149 gate changed'
 generated=dict(old.STUBS)
 generated['android/app/AlertDialog.java']='''package android.app;import android.content.*;public class AlertDialog implements DialogInterface{public static AlertDialog last;public String title,message,positiveLabel,negativeLabel;public String[]labels;public int selected;public DialogInterface.OnClickListener listener,positive,negative;public boolean dismissed;public void dismiss(){dismissed=true;}public static class Builder{AlertDialog value=new AlertDialog();public Builder(Object owner){}public Builder setTitle(String s){value.title=s;return this;}public Builder setMessage(String s){value.message=s;return this;}public Builder setSingleChoiceItems(String[]labels,int selected,DialogInterface.OnClickListener l){value.labels=labels;value.selected=selected;value.listener=l;return this;}public Builder setNegativeButton(String s,DialogInterface.OnClickListener l){value.negativeLabel=s;value.negative=l;return this;}public Builder setPositiveButton(String s,DialogInterface.OnClickListener l){value.positiveLabel=s;value.positive=l;return this;}public AlertDialog show(){last=value;return value;}}}'''
 generated['org/openbw/androidtest/LanguageChoice150Harness.java']=(ROOT/'tests/LanguageChoice150Harness.java.in').read_text().replace('/* METHODS */','\n'.join(methods.values())).replace('/* LANGUAGE_SECTION */',language).replace('/* CAPABILITY */',cap).replace('/* RUNTIME_METHODS */',fields+'\n'+'\n'.join(runtime_methods.values()))
 files=[]
 for name,body in generated.items():
  f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body);files.append(f)
 commands=[[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',out/'classes',*files,SRC/'PortText.java',SRC/'GameDataOperation.java'],[a.java_home/'bin/java','-ea','-cp',out/'classes','org.openbw.androidtest.LanguageChoice150Harness',ROOT/'app/src/main/assets/native/ui-languages.tsv',out/'fixtures']]
 log=''
 for cmd in commands:
  r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=120);log+=r.stdout+r.stderr;(out/'run.log').write_text(log)
  if r.returncode:raise RuntimeError(log[-16000:])
 assert before=={str(f.relative_to(ROOT)):sha(f) for f in tracked},'Source changed during gate'
 assert retained=={str(f.relative_to(ROOT)):sha(f) for f in historical}
 result=json.loads(next(l[7:] for l in log.splitlines()if l.startswith('RESULT ')))
 report={'passed':result['passed'],'testedBuild':150,'result':result,'sourceSha256':before,'testedRegionSha256':{k:hashlib.sha256(v.encode()).hexdigest()for k,v in methods.items()},'capabilityRegionSha256':hashlib.sha256(cap.encode()).hexdigest(),'retained149Sha256':retained,'helperPlacementChecks':2,'scope':'Exact current MainActivity language widgets, async choice/apply callbacks and actual Capability policy execute on deterministic Android dialogs, preferences, UI/worker queues and engine-state adapters. Real PortText dictionary and process-wide GameDataOperation execute. File inspection is a controlled availability boundary; real archive capability discovery is covered by the separate runtime/importer 150 gates. No Android rasterization or physical device claim.','physicalAndroidTested':False}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(log)
if __name__=='__main__':main()
