#!/usr/bin/env python3
"""Run actual CJK catalog, locale selection and popup callbacks with host UI adapters."""
from pathlib import Path
import argparse,datetime,hashlib,json,re,subprocess
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def method(s,name):
 m=re.search(r'  private (?:static )?[^\n]+\b'+re.escape(name)+r'\([^\n]*\)\s*\{',s)
 if not m:raise ValueError('Missing production method '+name)
 at=s.index('{',m.start());depth=1;i=at+1;string=None;escape=False;line=False;block=False
 while depth:
  c=s[i];n=s[i+1]if i+1<len(s)else''
  if line:
   if c=='\n':line=False
  elif block:
   if c=='*'and n=='/':block=False;i+=1
  elif string:
   if escape:escape=False
   elif c=='\\':escape=True
   elif c==string:string=None
  elif c=='/'and n=='/':line=True;i+=1
  elif c=='/'and n=='*':block=True;i+=1
  elif c in ['"',"'"]:string=c
  elif c=='{':depth+=1
  elif c=='}':depth-=1
  i+=1
 return s[m.start():i]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/cjk-ui116.json');a=p.parse_args();out=ROOT/'build-native/cjk-ui116';out.mkdir(parents=True,exist_ok=True)
 files=[SRC/'PortText.java',SRC/'MainActivity.java',SRC/'NativeSurface.java',ROOT/'app/src/main/assets/native/ui-languages.tsv',ROOT/'tests/LanguageUi116Test.java.in',Path(__file__)]
 before={str(f.relative_to(ROOT)):sha(f)for f in files};tools=[a.java_home/'bin/java',a.java_home/'bin/javac'];inputs={str(f.resolve()):sha(f)for f in tools}
 rows=[x.split('\t')for x in files[3].read_text().splitlines()if x and not x.startswith('#')];assert all(len(r)==9 and all(r)for r in rows)
 assert hashlib.sha256(('\n'.join('\t'.join(r[:5]) for r in rows[:876])+'\n').encode()).hexdigest()=='8983ae1c2d71737adf2ce0e85105690a8f147e45f79748704b33aae4212dc89d','Existing115 catalog entries changed'
 keys={};dupes=[]
 for row in rows:
  if row[0]in keys:assert keys[row[0]]==row,'Conflicting duplicate';dupes.append(row[0])
  keys[row[0]]=row
 assert len(keys)>=899,'Incomplete UI catalog'
 for row in rows:
  for cell in row[5:]:assert re.search('[\u3040-\u30ff\u3400-\u9fff\uac00-\ud7af]',cell)or row[0]=='OK',(row[0],cell)
 activity=files[1].read_text();surface=files[2].read_text();template=files[4].read_text();generated=template.replace('@@ACTIVITY@@','\n'.join(method(activity,n)for n in ['refreshLanguage','languageName','chooseLanguage'])).replace('@@SURFACE@@','\n'.join(method(surface,n)for n in ['setMapTextLanguage107','drawEudOptions107']))
 sources={
 'org/openbw/androidtest/LanguageUi116Test.java':generated,
 'android/content/SharedPreferences.java':'''package android.content; public interface SharedPreferences {String getString(String k,String d);boolean getBoolean(String k,boolean d);Editor edit();interface Editor {Editor putString(String k,String v);Editor putBoolean(String k,boolean v);void apply();}}''',
 'android/content/DialogInterface.java':'''package android.content; public interface DialogInterface {void dismiss();interface OnClickListener {void onClick(DialogInterface d,int which);}}''',
 'android/app/AlertDialog.java':'''package android.app;import android.content.DialogInterface;public class AlertDialog {public static class Builder implements DialogInterface {public static Builder last;public String[] labels;public int selected;public boolean dismissed;DialogInterface.OnClickListener listener;public Builder(Object context){last=this;}public Builder setTitle(String s){return this;}public Builder setSingleChoiceItems(String[] s,int n,DialogInterface.OnClickListener l){labels=s;selected=n;listener=l;return this;}public Builder setNegativeButton(String s,Object l){return this;}public void show(){}public void choose(int n){listener.onClick(this,n);}public void dismiss(){dismissed=true;}}}'''}
 for name,content in sources.items():f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(content)
 commands=[[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',out/'classes',files[0],*sorted((out/'src').rglob('*.java'))],[a.java_home/'bin/java','-cp',out/'classes','org.openbw.androidtest.LanguageUi116Test',files[3]]];steps=[];summary={}
 for i,cmd in enumerate(commands):
  cmd=list(map(str,cmd));r=subprocess.run(cmd,cwd=ROOT,capture_output=True,text=True);log=out/('step'+str(i)+'.log');log.write_text(r.stdout+r.stderr);print(r.stdout+r.stderr,end='');steps.append(dict(command=cmd,exitCode=r.returncode,logSha256=sha(log)))
  m=re.search(r'RESULT (\{.*\})',r.stdout)
  if m:summary=json.loads(m[1])
  if r.returncode:break
 after={str(f.relative_to(ROOT)):sha(f)for f in files};stable=before==after;inputstable=all(sha(Path(k))==v for k,v in inputs.items());passed=stable and inputstable and len(steps)==2 and all(x['exitCode']==0 for x in steps)and summary.get('passed')is True
 report=dict(build=116,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=passed,sourceUnchangedDuringRun=stable,callerInputsUnchangedDuringRun=inputstable,sourceSha256=before,sourcesAfter=after,inputSha256=inputs,generatedInputSha256={str(f.resolve()):sha(f)for f in sorted((out/'src').rglob('*.java'))},catalog=dict(rows=len(rows),uniqueKeys=len(keys),languages=9,duplicateKeys=dupes,original115RowsPreserved=876),summary=summary,steps=steps,scope='Production catalog and locale normalization, actual MainActivity preference callbacks and NativeSurface non-EUD map-language popup geometry/actions, all9 languages including full4 CJK columns. UI callbacks use host Android adapters and a deterministic GameLanguage stub; byte decoding and font rendering are separate CJK engine gates. No physical-device or authentic localized-archive claim.')
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n');raise SystemExit(0 if passed else 1)
if __name__=='__main__':main()
