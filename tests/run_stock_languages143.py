#!/usr/bin/env python3
"""Run stock UI language regressions; optional --stat-table is caller-owned.

Uses production PortText/StockText143 and the exact HUD lookup methods. JNI
values and scenario-table access are small boundary adapters, not a phone test.
"""
import argparse,hashlib,importlib.util,json,subprocess,tempfile,re
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path);p.add_argument('--stat-table',type=Path);p.add_argument('--report',type=Path,default=ROOT/'validation/stock-languages143.json');a=p.parse_args()
 src=ROOT/'app/src/main/java/org/openbw/androidtest';assets=ROOT/'app/src/main/assets/native'
 spec=importlib.util.spec_from_file_location('method_reader',ROOT/'tests/run_lobby_ui94.py');helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
 hud=src/'NativeHud.java';names=['number','string','unitName','requirement','commandUnitLabel']
 code=hud.read_text()
 methods=[]
 for name in names:
  hit=re.search(r'^  (?:static )?(?:int|String) '+name+r'\(',code,re.M)
  if not hit:raise RuntimeError('Missing HUD method '+name)
  methods.append(helper.extract_method(code,hit))
 body=(ROOT/'tests/StockLanguage143Harness.java.in').read_text().replace('@@HUD_METHODS@@','\n'.join(methods))
 files=[hud,src/'PortText.java',src/'StockText143.java',src/'MainActivity.java',ROOT/'tests/StockLanguage143Harness.java.in',Path(__file__),ROOT/'tests/run_lobby_ui94.py']+[assets/n for n in ['ui-languages.tsv','game-ui-languages143.tsv','stock-labels143.tsv']]
 hashes={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest()for f in files}
 exe=lambda s:str(a.java_home/'bin'/s)if a.java_home else s
 with tempfile.TemporaryDirectory(prefix='stardroid-stock143-')as temp:
  temp=Path(temp);test=temp/'StockLanguage143Harness.java';test.write_text(body)
  subprocess.run([exe('javac'),'-encoding','UTF-8','-d',str(temp),str(src/'PortText.java'),str(src/'StockText143.java'),str(test)],check=True)
  command=[exe('java'),'-cp',str(temp),'org.openbw.androidtest.StockLanguage143Harness',str(assets)]
  if a.stat_table:command.append(str(a.stat_table.resolve()))
  run=subprocess.run(command,capture_output=True,text=True);print(run.stdout,end='');print(run.stderr,end='');run.check_returncode()
 result=json.loads(next(s[7:]for s in run.stdout.splitlines()if s.startswith('RESULT ')))
 assert hashes=={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest()for f in files},'Source changed during validation'
 result.update(sourceSha256=hashes,originalEnglishTableCompared=bool(a.stat_table),limits=['Host Java test, not physical Android. JNI unit-name indices and scenario-string access are controlled adapters. No caller game assets are distributed.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
