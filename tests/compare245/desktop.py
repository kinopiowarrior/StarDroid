"""Compile the optional headless comparison peer using two pinned external source archives."""
from pathlib import Path, PurePosixPath
from zipfile import ZipFile
import argparse, hashlib, json, shutil, subprocess

here = Path(__file__).resolve().parent
p = argparse.ArgumentParser(description=__doc__)
for key in ('sc4j', 'scr', 'annotations', 'jdk', 'out'):
    p.add_argument(key, type=Path)
a = p.parse_args()
inputs = json.loads((here/'desktop-inputs.json').read_text())
if hashlib.sha256(a.annotations.read_bytes()).hexdigest() != inputs['annotations']:
    p.error('Unexpected annotation JAR')
modules = (
    (a.sc4j, 'sc4j-6d9e0e9e64f4d339cfc6b3f1f4b966e577ff561a',
     ['sc4j-base', 'sc4j-engine-core', 'sc4j-engine-net', 'sc4j-engine-sim', 'sc4j-mod-manifest']),
    (a.scr, 'sc4j-scr-e7bbdc79f995dbec0dd1da5e634983cca6f2b830',
     ['scr-game', 'scr-net', 'scr-data'])
)
a.out.mkdir(parents=True, exist_ok=False)
classes = a.out/'classes'
classes.mkdir()
sources = []
h = hashlib.sha256()
resource = 'org/fogofwarlabs/sc4j/scr/net/lan/lan-lobby.properties'
for archive, root, projects in modules:
    with ZipFile(archive) as z:
        for key in sorted(z.namelist()):
            name = PurePosixPath(key)
            if not key.endswith('.java') or '..' in name.parts or len(name.parts)<6:
                continue
            if name.parts[0]!=root or name.parts[1] not in projects or name.parts[2:5]!=('src','main','java'):
                continue
            body = z.read(key)
            h.update(key.encode()+b'\0'+body)
            patch = inputs['edits'].get(key)
            if patch:
                # Adapt the data source and presentation only. Keep gameplay and transport intact.
                lines = body.decode().splitlines(keepends=True)
                for i,j,insert in reversed(patch['changes']):
                    lines[i:j] = [insert]
                body = ''.join(lines).encode()
                if hashlib.sha256(body).hexdigest()!=patch['sha']:
                    p.error('Source mismatch in '+key)
            dest = a.out/'src'/name
            dest.parent.mkdir(parents=True,exist_ok=True)
            dest.write_bytes(body)
            sources.append(dest)
        if archive == a.scr:
            dest = classes/resource
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(z.read(root+'/scr-net/src/main/resources/'+resource))
if h.hexdigest() != inputs['inputSha'] or len(sources)!=1303:
    p.error('Unexpected desktop reference sources')
sources.append(here/'ReplayCross.java')
# Use an argument file for long paths and source lists.
argfile = a.out/'sources.args'
argfile.write_text(''.join(json.dumps(str(path.resolve()))+'\n' for path in sources))
subprocess.run([a.jdk/'bin/javac', '-J-Xmx750m', '-J-XX:ActiveProcessorCount=2', '-encoding', 'UTF-8',
                '-cp', a.annotations, '-d', classes, '@'+str(argfile)], check=True)
print('Desktop test classes ready in', classes.resolve())
