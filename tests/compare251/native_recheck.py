"""Replay controlled inputs natively and compare full output rows with the PC run.
This step reads no emulator code and does not replace the original measurements.
It detects changes in any actor output field, including non-projected columns.
"""
from concurrent.futures import ThreadPoolExecutor,as_completed
from collections import defaultdict
from pathlib import Path
from hashlib import sha256
import sys,os,tempfile,subprocess,json,gzip

def main():
    assert __debug__
    core,bin,rep,archive=map(lambda p:Path(p).resolve(),sys.argv[1:5])
    data=json.loads(gzip.decompress(archive.read_bytes()))
    groups=defaultdict(list)
    for block,cases in data['blocks'].items():
        if len(sys.argv)>5 and block not in sys.argv[5:]:continue
        probe='web' if block=='web' else 'area' if block in ('area','cross','fast') else 'flight'
        for q in cases:groups[probe,block=='lanes',q['extended'],q['linked']].append(q)
    todo=[]
    for group,rows in groups.items():
        for j in range(0,len(rows),64):todo.append((group,rows[j:j+64]))
    def batch(request):
        (name,terrain,extended,linked),cases=request
        with tempfile.TemporaryDirectory()as td:
            env={k:v for k,v in os.environ.items()if not k.startswith('SD_')}
            env.update(SD_ORDER_TICK250='1',SD_LAYERS='1',SD_POSES='1',SD_TERRAIN=td+'/geo')
            if extended:env['SD_EXTRA249']='1'
            if linked:env['SD_LINKS249']='1'
            args=[bin/name,core,rep if terrain else 'weave',env['SD_TERRAIN']]
            with subprocess.Popen(args,stdin=subprocess.PIPE,stdout=subprocess.PIPE,env=env,bufsize=1048576)as p:
                p.stdin.write(''.join(q['case'].split(' ',1)[1]+'\n'for q in cases).encode())
                p.stdin.close()
                current=None
                def check():
                    if current is None:return
                    a=current['audit']
                    wanted=[a['hostRows'],a['paths'][0],a['effects']['hashes'][0],a['flights']['hashes'][0]]
                    if 'web'in a:wanted.append(a['web']['hashes'][0])
                    assert count==a['actors'] and len(h)==len(wanted)
                    for k,(d,ref) in enumerate(zip(h,wanted)):
                        assert d.hexdigest()==ref,(current['case'],k,d.hexdigest(),ref)
                index=0
                for line in p.stdout:
                    prefix=line[:1]
                    if prefix==b'!':
                        check()
                        current=cases[index];index+=1
                        assert line[2:].strip().decode()==current['case']
                        count=0
                        h=[sha256() for _ in range(4+int('web'in current['audit']))]
                    elif prefix==b'@':
                        if not line.startswith(b'@ 0 '):
                            h[0].update(line);count+=1
                    elif prefix==b'P':
                        raw=b'' if line[2:3]==b'-' else bytes.fromhex(line[2:].decode())
                        h[1].update(bytes([len(raw)])+raw)
                    elif prefix in (b'E',b'B',b'W'):
                        h[{b'E':2,b'B':3,b'W':4}[prefix]].update(line[2:] if len(line)>2 else b'\n')
                check()
                assert p.wait()==0 and index==len(cases)
        return len(cases),sum(q['frames']for q in cases)
    assert todo
    n=ticks=0
    with ThreadPoolExecutor(max_workers=int(os.getenv('JOBS','3')))as pool:
        pending=[pool.submit(batch,b)for b in todo]
        try:
            for j,t in enumerate(as_completed(pending),1):
                c,t=t.result();n+=c;ticks+=t
                if j%10==0:print(j,len(todo),n,ticks,flush=True)
        except BaseException:
            for t in pending:t.cancel()
            raise
    print('PASS',n,'native trajectories and',ticks,'frames reproduced')
if __name__=='__main__':main()
