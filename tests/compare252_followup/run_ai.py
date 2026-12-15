"""Rebuild campaign evidence. Keep all generated snapshots local to the run."""
from pathlib import Path
import argparse,os,sys,subprocess
here=Path(__file__).resolve().parent
root=here.parents[1]
parser=argparse.ArgumentParser(description=__doc__)
for key in ('data','bin','output'):
    parser.add_argument(key,type=lambda x:Path(x).resolve())
args=parser.parse_args()
data,exe,out=args.data,args.bin,args.output
pc=data/'StarCraft.exe'
out.mkdir(parents=True,exist_ok=False)
evidence=out/'evidence'
evidence.mkdir()
def binary(name):
    return exe/(name+('.exe' if os.name=='nt' else ''))
def run(*cmd,trial=False):
    env={k:v for k,v in os.environ.items() if not k.startswith('SD_')}
    if trial:env['SD_TRIAL_EMPTY']='1'
    subprocess.run(cmd,check=True,cwd=root,env=env)
def script(file,*args,**kw):
    run(sys.executable,here/file,*args,**kw)
run(binary('ai_probe'),data,out/'native.tsv')
script('pc_ai.py',pc,out/'native.tsv',evidence/'paired.csv')
run(binary('omega'),data,out/'omega')
script('omega_pc.py',pc,exe,out/'omega',evidence/'omega.json')
for label in ('opening','long','trial'):
    opts=['18000'] if label=='opening' else ['60000','110','208','306','401','508','509','510']
    script('missions.py',data,binary('campaign_trace'),out/label,*opts,trial=label=='trial')
script('summarize.py',out/'opening',out/'long',out/'trial',evidence)
