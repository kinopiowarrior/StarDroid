"""Stage a four-seat Weave fixture for the existing direct LAN tests."""
from pathlib import Path
import shutil,os,hashlib
import subprocess, sys
if len(sys.argv)<6:
    raise SystemExit("Usage: lan.py OUT JDK DESKTOP_CLASSES ANNOTATIONS_JAR CORE [--native-guest guest] [--cases play ...]")
work,jdk,classes,annotations,core = (Path(t).resolve() for t in sys.argv[1:6])
work.mkdir(parents=True,exist_ok=False)
os.chdir(Path(__file__).resolve().parents[2])
stage=work/'stage'
(stage/'tests').mkdir(exist_ok=True,parents=True)
for component in ('app', 'native', 'native-engine', 'vendor'):
    (stage/component).symlink_to(Path.cwd()/component, target_is_directory=True)
for d in ['pc-lan201','pc-lan202']:
 shutil.copytree('tests/'+d,stage/'tests'/d,dirs_exist_ok=True)
 for java in (stage/'tests'/d).glob('*.java'):
  text=java.read_text().replace("Opposing City States '98","Weave v1").replace("1992","1500").replace("3720","1720")
  java.write_text(text)
for file in ['run_scr_gameplay202.py','run_scr_upstream201.py']:
 s=(Path('tests')/file).read_text().replace('de392bcb13f7f88893b9b67931bae4464cdf6b488509e85f2ff084012e443f0c',hashlib.sha256(Path('app/src/main/assets/native/weave.scx').read_bytes()).hexdigest()).replace('Opposing City States','Weave')
 (stage/'tests'/file).write_text(s)
for java in (stage/'tests'/'pc-lan201').glob('*.java'):
 java.write_text(java.read_text().replace('77080','41672').replace('0x2676f27dL','0x7deb9845L').replace('4aa2c23bf68d5d857082deb1a777a878','f5935f75376b802cac0cd70f15bc5c03').replace('Opposing City States','Weave'))
subprocess.run([sys.executable,stage/'tests/run_scr_gameplay202.py','--work',work/'run',
                '--java-home',jdk,'--map',Path.cwd()/'app/src/main/assets/native/weave.scx',
                '--core',core,'--upstream-data',core,'--upstream-classpath',
                str(classes)+os.pathsep+str(annotations),'--frames','1300',*sys.argv[6:]],check=True)
