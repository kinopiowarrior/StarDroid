"""Collect side by side data on the actual after-effect of each cast."""
from pathlib import Path
import sys,json,os,subprocess,tempfile
here=Path(__file__).resolve().parent
cases=[
    ('plague','7 1301 72 10 46 7 1040 1540 1240 1540 3503258 3','affected',0,13),
    ('web','2 1211 64 1 60 39 965 504 1117 504 655524 3','center',0,10),
    ('swarm','7 1312 72 10 46 39 1040 1540 1240 1540 3503620 3','center',0,10)]
def capture(args):
    core,pc,dat,web,web250,area,area250,out=map(lambda v:Path(v).resolve(),args)
    rows=[]
    for key,case,metric,actor,event in cases:
        traces=[]
        for probe in ((web250,web) if key=='web'else(area250,area)):
            with tempfile.TemporaryDirectory()as td:
                env={k:v for k,v in os.environ.items()if not k.startswith('SD_')}
                env.update(SD_TERRAIN=td+'/geo',SD_GEOMETRY=str(dat/'geometry.tsv'),SD_EXTRA249='1',
                   SD_LINKS249='1',SD_LAYERS='1',SD_POSES='1',STARDROID_CHECK236=str(dat))
                raw=subprocess.check_output([probe,core,'weave',env['SD_TERRAIN']],
                      input=case.split(' ',1)[1]+'\n',text=True,env=env)
                assert ('! '+case) in raw.splitlines()
                observed=subprocess.check_output([sys.executable,__file__,pc],env=env,input=raw,text=True)
                traces.append(json.loads(observed))
        earlier,current=traces
        assert earlier['pc']==current['pc'] and not current['audit']['web']['first']
        values=[]
        for old,new in zip(earlier['audit']['focus'],current['audit']['focus'],strict=True):
            t,x,y=old
            assert t==new[0] and y==new[1]==new[2]
            if abs(t-event)<=12:values.append([t,x,new[1],y])
        assert any(t==event and a!=r for t,a,b,r in values)
        rows.append(dict(case=case,key=key,actor=actor,metric=metric,frame=event,rows=values))
    (out/'spell_examples.json').write_text(json.dumps(rows,separators=(',',':'))+'\n')
if __name__=='__main__':
    if len(sys.argv)>2:
        capture(sys.argv[1:]);sys.exit()
    from web import Web,pc,f
    class Positions(Web):
        def __init__(self,key):
            super().__init__(pc)
            self.key=key
            self.area=key!='web'
            self.trace=[]
        def effects(self,tick,rows):
            super().effects(tick,rows)
            def metric(locs):
                if self.key=='plague':return sum(v.startswith('P')for v in locs)
                if not locs:return None
                assert len(locs)==1
                return list(map(int,locs[0].lstrip('D').split(',')))
            self.trace.append([tick,*map(metric,self.locations)])
        def result(self):
            return dict(**super().result(),focus=self.trace)
    for line in sys.stdin:
        if line.startswith('! '):
            key=next(k for k,c,*_ in cases if c==line[2:].strip())
            pc.play(line,sys.stdin,f['m']['opening'],Positions(key))
