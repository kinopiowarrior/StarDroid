"""Test both sides of the lifetime guard. Invalid synthetic PC calls are
isolated from the parity totals. The app must match its no-call control."""
import json,os,sys,tempfile,hashlib,subprocess
from pathlib import Path
here=Path(__file__).resolve().parent
core,exe,binpath,probe,dest=[Path(a).resolve() for a in sys.argv[1:]]
expected=json.loads((here.parents[1]/'validation/layers249.json').read_bytes())['exe']
assert hashlib.sha256(exe.read_bytes()).hexdigest()==expected
cases=json.loads((dest/'removed.json').read_bytes())['cases']
saved=[]
with tempfile.TemporaryDirectory() as d:
    env={k:v for k,v in os.environ.items() if not k.startswith('SD_')}
    env.update(SD_TERRAIN=d+'/geo',SD_GEOMETRY=str(binpath/'geometry.tsv'),SD_EXTRA249='1',
        SD_LINKS249='1',SD_LAYERS='1',SD_POSES='1',STARDROID_CHECK236=str(binpath))
    commands=[]
    for item in cases:
        fields=item['case'].split()[1:]
        commands.append(' '.join(fields))
        fields[4]='0'
        commands.append(' '.join(fields))
    result=subprocess.run([probe,core,'weave',env['SD_TERRAIN']],input=('\n'.join(commands)+'\n').encode(),
                          stdout=subprocess.PIPE,check=True,env=env).stdout
    rows=result.rstrip(b'\n').split(b'\n! ')[1:]
    assert len(rows)==len(commands)
    for i,item in enumerate(cases):
        test,control=rows[i*2:i*2+2]
        assert test.split(b'\n',1)[1]==control.split(b'\n',1)[1],item
        driver='flight.py' if b'\nB' in test else 'pc.py'
        pc=subprocess.run([sys.executable,here/driver,exe],input=b'! '+test+b'\n',
            stdout=subprocess.PIPE,stderr=subprocess.PIPE,env=env)
        diagnostic=pc.stderr.decode()
        if pc.returncode==0 or 'UC_ERR_READ_UNMAPPED' not in diagnostic or '0x4797c7' not in diagnostic:
            raise RuntimeError((item,diagnostic[-380:]))
        saved.append(dict(case=item['case'],hostEqualsNoCall=True,pc='removed-sprite read',
            digest=hashlib.sha256(test.split(b'\n',1)[1]).hexdigest()))
(dest/'guards.json').write_text(json.dumps(saved,separators=(',',':'))+'\n')
print(len(saved),'invalid calls guarded. PC comparisons excluded.')
