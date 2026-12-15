#!/usr/bin/env python3
"""Execute production diagnostics entry callbacks and Video Options hit geometry."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, subprocess
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/diagnostics-navigation136.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert not out.is_relative_to(ROOT)
 spec=importlib.util.spec_from_file_location('extract',ROOT/'tests/run_lobby_ui94.py');extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
 surface=(SRC/'NativeSurface.java').read_text();activity=(SRC/'MainActivity.java').read_text()
 menu=extract.method(surface,'drawClassicMenu')
 assert 'if (!page.equals("game") || hud == null) return false;'in menu
 assert 'modal.equals("video") ? 448' in menu and 'y = modal.equals("video") ? 16 : 32'in menu
 options=menu.split('    } else if (modal.equals("options")) {',1)[1].split('    } else if (modal.equals("end")) {',1)[0]
 video=menu.split('    } else if (modal.equals("video")) {',1)[1].split('    } else if (modal.equals("network")) {',1)[0]
 footer=next(line for line in menu.splitlines()if 'if (!modal.equals("menu")) menuButton'in line)
 methods='\n'.join(extract.method(surface,n)for n in ['option','navigationOption','toggle','radio'])
 template=(ROOT/'tests/DiagnosticsNavigation136Harness.java.in').read_text()
 template=template.replace('/* OPTIONS */',options).replace('/* VIDEO */',video).replace('/* FOOTER */',footer).replace('/* METHODS */',methods)
 template=template.replace('/* ACTIVITY */','\n'.join(extract.method(activity,n)for n in ['showBattlefieldSprites','requestDiagnostics']))
 sources={k:v for k,v in json.loads((ROOT/'tests/graphics_controls131_adapters.json').read_text()).items()if k.startswith('android/widget/')or k in ['android/content/res/ColorStateList.java','android/graphics/RectF.java']}
 sources['org/openbw/androidtest/DiagnosticsNavigation136Harness.java']=template
 tracked=[SRC/'NativeSurface.java',SRC/'MainActivity.java',Path(__file__),ROOT/'tests/DiagnosticsNavigation136Harness.java.in',ROOT/'tests/run_lobby_ui94.py',ROOT/'tests/graphics_controls131_adapters.json'];binding={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 files=[]
 for name,text in sources.items():f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(text);files.append(f)
 for i,cmd in enumerate([[str(a.java_home/'bin/javac'),'--release','8','-d',str(out/'classes'),*map(str,files)],[str(a.java_home/'bin/java'),'-cp',str(out/'classes'),'org.openbw.androidtest.DiagnosticsNavigation136Harness']]):
  result=subprocess.run(cmd,capture_output=True,text=True);(out/f'step-{i}.log').write_text(result.stdout+result.stderr);assert result.returncode==0,result.stdout+result.stderr
 data=json.loads(next(line[7:]for line in result.stdout.splitlines()if line.startswith('RESULT ')))
 assert binding=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Source changed during verification'
 data.update(sourceSha256=binding,physicalAndroidTested=False,scope='Executes exact production Game Options and Video Options branches, actual radio/checkbox/option hit rectangles, footer and MainActivity Graphics construction and request callback. Host widgets/Canvas are recording adapters; Activity diagnostics dialog is an observed boundary. Active singleplayer, multiplayer, Classic/HD, busy App Options, and three viewport widths are exercised. Real Android lifecycle, hardware input and visual raster appearance are separate scopes.')
 a.report.write_text(json.dumps(data,indent=2)+'\n');print(result.stdout)
if __name__=='__main__':main()
