#!/usr/bin/env python3
"""Check full-color 1x resolve and display-density/HUD bounds without a device."""
import argparse, hashlib, json, os, shlex, subprocess, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--report',type=Path,default=ROOT/'validation/hd2-zoom131.json');p.add_argument('--jdk',type=Path,help='JDK root (or set JAVA_HOME)');args=p.parse_args();compiler=os.environ.get('CXX','g++');unit=ROOT/'tests/native_hd2_zoom131.cpp'
 deps=subprocess.check_output([compiler,'-std=c++17','-MM','-MT','deps',unit],text=True)
 files={Path(f).resolve() for f in shlex.split(deps.replace('\\\n',' ').partition(':')[2])};files.update([Path(__file__).resolve(),ROOT/'tests/Hd2FrameSizeTest.java',ROOT/'app/src/main/java/org/openbw/androidtest/Hd2FrameSize.java'])
 def binding():return {str(f.relative_to(ROOT)):sha(f) for f in sorted(files)}
 before=binding();runs=[]
 with tempfile.TemporaryDirectory(prefix='hd2-zoom131-') as tmp:
  tmp=Path(tmp)
  for mode,flags in [('optimized',['-O2']),('asan-ubsan',['-O1','-g','-fno-omit-frame-pointer','-fsanitize=address,undefined'])]:
   exe=tmp/mode;subprocess.run([compiler,'-std=c++17',*flags,unit,'-o',exe],check=True);env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1');out=subprocess.check_output([exe],text=True,env=env,timeout=180);result=json.loads(next(l[7:] for l in out.splitlines() if l.startswith('RESULT ')));assert result['passed'];runs.append({'mode':mode,**result});print(out,end='',flush=True)
  jdk=args.jdk or (Path(os.environ['JAVA_HOME']) if os.environ.get('JAVA_HOME') else None);javac=str(jdk/'bin/javac') if jdk else 'javac';java_bin=str(jdk/'bin/java') if jdk else 'java'
  subprocess.run([javac,'-d',tmp,ROOT/'tests/Hd2FrameSizeTest.java',ROOT/'app/src/main/java/org/openbw/androidtest/Hd2FrameSize.java'],check=True);java=subprocess.check_output([java_bin,'-cp',tmp,'org.openbw.androidtest.Hd2FrameSizeTest'],text=True);assert java.startswith('PASS ');print(java,end='')
 assert before==binding(),'Source changed during validation';args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps({'passed':True,'sourceSha256':before,'runs':runs,'java':java.strip(),'scope':'Synthetic truecolor final-sample box-average oracle, exact visible pixels with HUD clipping, lights below cutoff influencing visible pixels, all composed effect types, fog/classic ownership, padded strides, zero/full visible height, display density bounds, disable/re-enable. Invisible indexed HUD band remains complete but does not retain expensive HD lighting. Full-frame CPU measurements are reported independently.'},indent=2)+'\n');print(args.report)
if __name__=='__main__':main()
