#!/usr/bin/env python3
"""Execute Activity pressure callbacks and Surface memory orchestration on a host worker."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,subprocess
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/memory-orchestration133.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 spec=importlib.util.spec_from_file_location('extract',ROOT/'tests/run_lobby_ui94.py');extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
 surface=(SRC/'NativeSurface.java').read_text();activity=(SRC/'MainActivity.java').read_text();template=ROOT/'tests/MemoryOrchestration133Harness.java.in'
 methods=['applyGraphicsMemory133','refreshGraphicsMemory133','releaseGraphicsCaches133','trimGraphicsMemory133','remasteredGraphics','closePresenter132','rendererFailure132']
 text=template.read_text().replace('/* SURFACE_METHODS */','\n'.join(extract.method(surface,n)for n in methods)).replace('/* ACTIVITY_METHODS */','\n'.join(extract.method(activity,n)for n in ['onTrimMemory','onLowMemory']))
 sources={'android/content/SharedPreferences.java':'package android.content;public interface SharedPreferences{int getInt(String key,int fallback);Editor edit();interface Editor{Editor putInt(String key,int value);void apply();}}','android/content/ComponentCallbacks2.java':'package android.content;public interface ComponentCallbacks2{int TRIM_MEMORY_RUNNING_LOW=10,TRIM_MEMORY_COMPLETE=80;}','org/openbw/androidtest/MemoryOrchestration133Harness.java':text}
 tracked=[SRC/'NativeSurface.java',SRC/'MainActivity.java',SRC/'RendererSettings.java',Path(__file__),template,ROOT/'tests/run_lobby_ui94.py'];before={str(f.relative_to(ROOT)):sha(f)for f in tracked};files=[]
 for name,body in sources.items():f=out/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body);files.append(f)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-d',str(out/'classes'),*map(str,files),str(SRC/'RendererSettings.java')],check=True)
 result=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(out/'classes'),'org.openbw.androidtest.MemoryOrchestration133Harness'],capture_output=True,text=True);(out/'run.log').write_text(result.stdout+result.stderr);print(result.stdout+result.stderr);result.check_returncode()
 report=json.loads(next(line[7:]for line in result.stdout.splitlines()if line.startswith('RESULT ')));assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Sources changed during test'
 report.update(sourceSha256=before,physicalAndroidTested=False,scope='Extracted production Activity memory callbacks and NativeSurface memory orchestration execute on separate host UI/worker threads with deterministic profile/native/GL adapters. Checks queued cleanup, current Surface epoch and lock, multiplayer cleanup without style changes, Classic purge, profile deduplication, lifecycle delegation, and single CPU fallback on GL exceptions/OOM. Actual memory budgets, allocations, decoder cleanup, native cache release and Android pressure delivery have separate gates.')
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
