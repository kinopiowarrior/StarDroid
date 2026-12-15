#!/usr/bin/env python3
"""Check production UMS metadata/import and bundled maps; optional external CHK corpus."""
from pathlib import Path
import argparse, hashlib, json, os, shutil, subprocess

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--corpus', type=Path, help='Directory of externally obtained scenario.chk files (not bundled)')
parser.add_argument('--json-jar', type=Path, default=root/'build-native/json-20240303.jar')
args = parser.parse_args()
out = root/'build-native/ums-map89'
out.mkdir(parents=True, exist_ok=True)
(out/'tmp').mkdir(exist_ok=True)
source = root/'app/src/main/java/org/openbw/androidtest'
java_home = os.environ.get('JAVA_HOME')
suffix = '.exe' if os.name == 'nt' else ''
def tool(name):
    candidate = Path(java_home)/'bin'/(name+suffix) if java_home else None
    return str(candidate) if candidate and candidate.is_file() else name
if not args.json_jar.is_file():
    raise SystemExit('Supply --json-jar with org.json 20240303 used by the existing desktop test suite.')
stub = out/'android/content/res/AssetManager.java'
stub.parent.mkdir(parents=True, exist_ok=True)
stub.write_text('''package android.content.res;
import java.io.*;
public final class AssetManager {
 private final File root;
 public AssetManager(File root){this.root=root;}
 public InputStream open(String path)throws IOException{return new FileInputStream(new File(root,path));}
}
''', encoding='utf-8', newline='\n')
production = [source/(name+'.java') for name in ['NativeMapInfo','NativeMapCheck','NativeMaps','BundledUmsMaps']]
tests = [root/'tests'/(name+'.java') for name in ['UmsMapInfo89Test','BundledUmsMaps89Test','Maps78Test']]
subprocess.run([tool('javac'),'-encoding','UTF-8','-classpath',str(args.json_jar),'-d',str(out/'classes'),
                *map(str,production),*map(str,tests),str(stub)], check=True)
classpath = os.pathsep.join(map(str,[out/'classes',args.json_jar]))
results = {}
for name, arguments in [('UmsMapInfo89Test', [str(args.corpus.resolve())] if args.corpus else []),
                        ('BundledUmsMaps89Test',[str(root/'app/src/main/assets')]),('Maps78Test',[])]:
    command = [tool('java'),'-Dfile.encoding=UTF-8','-Djava.io.tmpdir='+str(out/'tmp'),'-Xmx128m','-cp',classpath,
               'org.openbw.androidtest.'+name,*arguments]
    result = subprocess.run(command,capture_output=True,text=True,encoding='utf-8')
    print(result.stdout+result.stderr,end='')
    (out/(name+'.log')).write_text(result.stdout+result.stderr,encoding='utf-8',newline='\n')
    result.check_returncode()
    results[name] = result.stdout.strip()
paths = production + tests + [Path(__file__),root/'app/src/main/assets/ums/manifest.json']
corpus = []
if args.corpus:
    corpus = [{'filename':p.name,'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()}
              for p in sorted(args.corpus.glob('*.chk'))]
report = {'passed':True,'scope':'Production CHK metadata/import and bundle copying, Java desktop harness; no Android device',
          'heapLimitMiB':128,'results':results,'externalMapCorpus':corpus,
          'sourceSha256':{p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}}
(root/'validation/ums-map89.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n',encoding='utf-8',newline='\n')
