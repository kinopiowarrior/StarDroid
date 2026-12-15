"""Extra independent recordings with per-source random-call counters."""
from pathlib import Path
import csv,gzip,os,subprocess,sys
from measure import table,initial,read,draws
here=Path(__file__).resolve().parent

def validate(folder):
    result={}
    for code in ['50','9','8']:
        ref=table(here/'pc'/('full-'+code+'.csv.gz'))
        port=table(folder/('full-'+code+'.csv.gz'))
        assert set(port)==set(ref)
        assert sum(ref[0][46:])==draws[code]
        assert port[0][2]==ref[0][2]
        differences=[t for t in sorted(ref) if port[t]!=ref[t]]
        result[code]=dict(pairs=len(ref),fullMatches=len(ref)-len(differences),
                          firstDifference=min(differences,default=None),
                          randomCountersMatched=sum(ref[t][46:]==port[t][46:] for t in ref))
    return result
def run(exe,data,folder):
    folder.mkdir(exist_ok=True)
    for code in ['50','9','8']:
        ref=table(here/'pc'/('full-'+code+'.csv.gz'))
        path=folder/(code+'.sd')
        count=folder/(code+'.counts')
        seed=initial(ref[0][2],draws[code])
        env=dict(os.environ,SD_INIT_SEED=str(seed),SD_COUNTS=str(count))
        env.pop('SD_TRACE_SEED',None)
        with path.open('w') as f:
            subprocess.run([exe,data,data/'StarCraft.mpq',code,'-1','0','0',str(max(ref))],env=env,stdout=f,check=True)
        sd=read(path)
        logs={int(line.split()[0]):list(map(int,line.split())) for line in count.read_text().splitlines()}
        with gzip.open(here/'pc'/('full-'+code+'.csv.gz'),'rt')as r:
            header=next(csv.reader(r))
        with gzip.open(folder/('full-'+code+'.csv.gz'),'wt')as f:
            w=csv.writer(f)
            w.writerow(header)
            for t in sorted(ref):
                assert logs[t][1]==sd[t][2] and len(logs[t])==66
                w.writerow(sd[t]+logs[t][2:])
    print(validate(folder))
if __name__=='__main__':run(*map(lambda s: Path(s).resolve(),sys.argv[1:]))
