#!/usr/bin/env python3
"""Exercise real App Options callbacks on bounded Android widget/event adapters."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,subprocess
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
STUBS={
'android/R.java':'''package android;public final class R{public static final class layout{public static final int simple_list_item_2=2;}public static final class id{public static final int text1=1,text2=2;}}''',
'android/view/View.java':'''package android.view;import java.util.*;public class View{public Map<Integer,View> children=new HashMap<>();public int[]padding;@SuppressWarnings("unchecked")public <T extends View>T findViewById(int id){return (T)children.get(id);}public void setPadding(int l,int t,int r,int b){padding=new int[]{l,t,r,b};}}''',
'android/view/ViewGroup.java':'''package android.view;public class ViewGroup extends View{}''',
'android/widget/TextView.java':'''package android.widget;public class TextView extends android.view.View{public String text="";public boolean singleLine=true;public int color;public float size;public void setText(String v){text=v;}public void setTextSize(float s){size=s;}public void setTextColor(int c){color=c;}public void setSingleLine(boolean b){singleLine=b;}}''',
'android/widget/Button.java':'''package android.widget;public class Button extends TextView{public boolean enabled=true;public Runnable action;public void setEnabled(boolean b){enabled=b;}}''',
'android/widget/LinearLayout.java':'''package android.widget;import java.util.*;public class LinearLayout extends android.view.ViewGroup{public List<Object>items=new ArrayList<>();}''',
'android/widget/ListAdapter.java':'''package android.widget;public interface ListAdapter{int getCount();android.view.View getView(int position,android.view.View reusable,android.view.ViewGroup parent);}''',
'android/widget/ArrayAdapter.java':'''package android.widget;public class ArrayAdapter<T> implements ListAdapter{T[]values;public ArrayAdapter(Object owner,int layout,int title,T[]values){this.values=values;}public int getCount(){return values.length;}public android.view.View getView(int position,android.view.View reusable,android.view.ViewGroup parent){android.view.View row=new android.view.View();row.children.put(android.R.id.text1,new TextView());row.children.put(android.R.id.text2,new TextView());return row;}}''',
'android/content/DialogInterface.java':'''package android.content;public interface DialogInterface{void dismiss();interface OnClickListener{void onClick(DialogInterface dialog,int which);}}''',
'android/app/AlertDialog.java':'''package android.app;import android.content.*;public class AlertDialog implements DialogInterface{public static AlertDialog last;public String title;public String[]labels;public int selected;public android.widget.ListAdapter adapter;public DialogInterface.OnClickListener listener;public boolean dismissed;public void dismiss(){dismissed=true;}public static class Builder{AlertDialog value=new AlertDialog();public Builder(Object owner){}public Builder setTitle(String title){value.title=title;return this;}public Builder setAdapter(android.widget.ListAdapter adapter,DialogInterface.OnClickListener listener){value.adapter=adapter;value.listener=listener;return this;}public Builder setSingleChoiceItems(String[]labels,int selected,DialogInterface.OnClickListener listener){value.labels=labels;value.selected=selected;value.listener=listener;return this;}public Builder setNegativeButton(String label,DialogInterface.OnClickListener listener){return this;}public AlertDialog show(){last=value;return value;}}}''',
'android/content/ActivityNotFoundException.java':'''package android.content;public class ActivityNotFoundException extends RuntimeException{}''',
'android/content/Intent.java':'''package android.content;import java.util.*;public class Intent{public static final String ACTION_OPEN_DOCUMENT_TREE="TREE",ACTION_OPEN_DOCUMENT="OPEN",CATEGORY_OPENABLE="OPENABLE",EXTRA_ALLOW_MULTIPLE="MULTIPLE";public static final int FLAG_GRANT_READ_URI_PERMISSION=1,FLAG_GRANT_PERSISTABLE_URI_PERMISSION=2;public String action,type;public int flags;public Map<String,Object>extras=new HashMap<>();public Set<String>categories=new HashSet<>();public Intent(String a){action=a;}public Intent setType(String t){type=t;return this;}public Intent addCategory(String c){categories.add(c);return this;}public Intent addFlags(int f){flags|=f;return this;}public Intent putExtra(String k,boolean v){extras.put(k,v);return this;}}''',
'android/content/SharedPreferences.java':'''package android.content;import java.util.*;public class SharedPreferences{public Map<String,Object>values=new HashMap<>();public boolean failWrites;public int commits;public String getString(String k,String fallback){Object v=values.get(k);return v instanceof String?(String)v:fallback;}public boolean getBoolean(String k,boolean fallback){Object v=values.get(k);return v instanceof Boolean?(Boolean)v:fallback;}public Editor edit(){return new Editor();}public class Editor{Map<String,Object>pending=new HashMap<>();public Editor putString(String k,String v){pending.put(k,v);return this;}public Editor putBoolean(String k,boolean v){pending.put(k,v);return this;}public boolean commit(){commits++;if(failWrites)return false;values.putAll(pending);return true;}public void apply(){commit();}}}'''
}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/import-ui149.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert not out.is_relative_to(ROOT)
 spec=importlib.util.spec_from_file_location('methods',ROOT/'tests/run_lobby_ui94.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
 activity=(SRC/'MainActivity.java').read_text();names=['refreshLanguage','languagePreference149','languageValue149','chooseLanguage149','applyLanguage149','importChoices149','pickData','pickInstallationFolder149','pickFileData149']
 methods={n:m.method(activity,n) for n in names}
 start=activity.index('    LinearLayout language = section(panel, "Languages");');end=activity.index('    noticeView = ',start);language=activity[start:end]
 # Structural adjacency protects helper placement; behavior tests execute exact callbacks below.
 home=m.method(activity,'showHome');graphics=m.method(activity,'showBattlefieldSprites')
 assert home.count('"Import game files",')==1 and 'button(panel, "Import StarCraft installation"' not in graphics
 assert home.index('button(setup,')<home.index('"Import a complete StarCraft: Remastered')
 assert home.index('button(storage,')<home.index('"Saves, replays and player settings')
 assert graphics.index('panel.addView(modes);')<graphics.index('"EUD maps use classic graphics."')
 tracked=[SRC/'MainActivity.java',SRC/'PortText.java',SRC/'GameDataOperation.java',ROOT/'app/src/main/assets/native/ui-languages.tsv',Path(__file__),ROOT/'tests/ImportUi149Harness.java.in',ROOT/'tests/run_lobby_ui94.py']
 before={str(f.relative_to(ROOT)):sha(f) for f in tracked}
 generated=dict(STUBS);generated['org/openbw/androidtest/ImportUi149Harness.java']=(ROOT/'tests/ImportUi149Harness.java.in').read_text().replace('/* METHODS */','\n'.join(methods.values())).replace('/* LANGUAGE_SECTION */',language)
 files=[]
 for name,body in generated.items():
  f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body);files.append(f)
 commands=[[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',out/'classes',*files,SRC/'PortText.java',SRC/'GameDataOperation.java'],[a.java_home/'bin/java','-ea','-cp',out/'classes','org.openbw.androidtest.ImportUi149Harness',ROOT/'app/src/main/assets/native/ui-languages.tsv',out/'fixtures']]
 log=''
 for cmd in commands:
  r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=120);log+=r.stdout+r.stderr;(out/'run.log').write_text(log)
  if r.returncode:raise RuntimeError(log[-16000:])
 assert before=={str(f.relative_to(ROOT)):sha(f) for f in tracked},'Source changed during gate'
 result=json.loads(next(l[7:] for l in log.splitlines()if l.startswith('RESULT ')))
 report={'passed':result['passed'],'testedBuild':149,'result':result,'sourceSha256':before,'testedRegionSha256':{k:hashlib.sha256(v.encode()).hexdigest()for k,v in methods.items()},'helperPlacementChecks':4,'scope':'Exact current MainActivity import chooser and independent language preference callbacks execute on deterministic Android widget, preferences and UI/worker queue adapters; real PortText dictionary and process-wide GameDataOperation execute. Locale capabilities, native shutdown and SAF pickers are counted boundaries, with actual language detection and archive imports covered separately. This does not claim Android layout rasterization or physical device input.','physicalAndroidTested':False}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(log)
if __name__=='__main__':main()
