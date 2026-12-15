"""Replay the available stable samples from 66 PC Remastered recordings."""
import hashlib,json,os,sys,subprocess,tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'compare247'))
from capture import compare
core,probe,replays,schedules,out=map(Path,sys.argv[1:6])
previous=json.loads((here.parents[1]/'validation/parity247.json').read_bytes())
rows=[q for q in previous['replays']if 'captureName'in q]
def run(q):
    inp=replays/(q['id']+'.rep')
    assert hashlib.sha256(inp.read_bytes()).hexdigest()==q['sha256']
    schedule=schedules/(q['captureName']+'.tsv')
    raw=schedule.read_bytes()
    assert hashlib.sha256(raw).hexdigest()==q['sampleSchedule'],q['id']
    with tempfile.TemporaryDirectory()as td:
        work=Path(td)
        (work/'times').write_bytes(b''.join(x.split()[0]+b'\n'for x in raw.splitlines()))
        env={k:v for k,v in os.environ.items() if not k.startswith('SD_')}
        env['SD_SAMPLE_TIMES']=str(work/'times')
        subprocess.run([probe.resolve(),core.resolve(),inp.resolve(),work/'app',str(q['frames'])],
                    stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,check=True,env=env)
        result=compare(work/'app.raw',schedule)
        for field in ('groups','setup'):
            result[field]={str(k):v for k,v in result[field].items()}
        print(q['id'],result['matched'],result['samples'],result['first'],flush=True)
        return dict(id=q['id'],schedule=q['sampleSchedule'],result=result)
with ThreadPoolExecutor(max_workers=int(os.getenv('JOBS','3')))as pool:
    observations=list(pool.map(run,rows))
(out/'recordings.json').write_text(json.dumps(observations,separators=(',',':'))+'\n')
