"""Compile only the offline format reader and export external PC sample hashes."""
import argparse,hashlib,json,subprocess,zipfile
from pathlib import Path
here=Path(__file__).resolve().parent
p=argparse.ArgumentParser(description=__doc__)
for name in ('source','jdk','annotations','out'):
    p.add_argument(name,type=Path)
a=p.parse_args()
meta=json.loads((here.parent/'compare245/desktop-inputs.json').read_bytes())
if hashlib.sha256(a.annotations.read_bytes()).hexdigest()!=meta['annotations']:raise ValueError('Annotation library version')
out=a.out.resolve()
classes=out/'classes'
classes.mkdir(exist_ok=True,parents=True)
files=[]
with zipfile.ZipFile(a.source) as z:
    root=z.namelist()[0].split('/',1)[0]
    for line in (here/'reader-files.txt').read_text().splitlines():
        expected,path=line.split()
        f=out/Path(path).name
        data=z.read(root+'/'+path)
        if hashlib.sha256(data).hexdigest()!=expected:raise ValueError(path)
        f.write_bytes(data)
        files.append(f)
subprocess.run([a.jdk/'bin/javac','-J-XX:ActiveProcessorCount=1','-J-Xmx230m','-cp',a.annotations,'-d',classes,*files,here/'Recorded.java'],check=True)
subprocess.run([a.jdk/'bin/java','-XX:ActiveProcessorCount=1','-Xmx310m','-cp',str(classes)+':'+str(a.annotations),'Recorded',a.source,out],check=True)
