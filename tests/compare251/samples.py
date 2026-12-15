"""Reproduce short, paired frame histories with the unmodified comparison."""
from pathlib import Path
import sys,runpy,struct,json,gzip
here=Path(__file__).resolve().parent
examples=[
    ('reaver','2 91 175 2 83 0 950 944 1090 944 500895488 1','head',1,107),
    ('carrier','2 91 855 2 72 0 944 944 1084 944 915340 2','head',1,302),
    ('expiry','2 78 90 12 7 9 950 944 1014 944 278122179 1','hp',1,1),
    ('worker','6 11 566 4 7 0 520 940 776 964 413234192 8','word',2,125),
    ('scourge','10 23 155 5 12 47 1008 1712 1304 1728 1770891560','role',1,31),
    ('effect','2 20 275 1 50 38 1040 1712 1232 1712 283415','effect',0,28),
    ('velocity','2 21 254 1 66 25 800 1696 897 1628 251157425 10','speed',0,60),
    ('impact','2 1105 128 11 46 12 1008 1712 1133 1712 177707730 10','target',0,6),
    ('lost','2 1105 128 11 46 12 1008 1712 1133 1712 177707730 10','target',0,68),
    ('miss','4 23 260 2 66 72 950 944 1160 944 511493744 1','target',0,42)]
def prepare(dest):
    saved=json.loads(gzip.decompress((here.parents[1]/'validation/observations250.json.gz').read_bytes()))
    raw={r['case']:r for block in [*saved['blocks'].values(),saved['stress']] for r in block}
    rows=[]
    for tag,case,k,i,t in examples:
        if case not in raw:assert tag=='carrier'
        ref=raw.get(case,{})
        if any(q['case']==case for q in rows):continue
        rows.append(dict(case=case,suite='examples',linked=ref.get('linked',True),extended=ref.get('extended',True)))
    (dest/'examples.json').write_text(json.dumps(dict(cases=rows))+'\n')
if __name__=='__main__' and sys.argv[1]=='--prepare':
    prepare(Path(sys.argv[2]))
    sys.exit()
if __name__=='__main__':
    f=runpy.run_path(str(here/'flight.py'))
    pc=f['pc']
    class Trace(f['Flights']):
        def __init__(self,engine,case):
            super().__init__(engine)
            self.plots=[(tag,k,i,t)for tag,ident,k,i,t in examples if ident==case]
            self.snap={tag:[]for tag,*_ in self.plots}
            if not self.plots:raise ValueError('Unknown example')
        def effects(self,tick,rows):
            e=next(rows)
            b=next(rows)
            super().effects(tick,iter([e,b]))
            for tag,key,j,t in self.plots:
                if abs(t-tick)>12:continue
                def pick(records):
                    if j>=len(records):return None
                    values=list(map(int,records[j].split(',')))
                    if key=='speed':return values[14]
                    if key=='target':return [values[24]&65535,values[24]>>16]
                if key in ('speed','target'):
                    self.snap[tag].append([tick,pick(b.split()[1:]),pick(f['shots']())])
                if key=='effect':
                    count=lambda records:sum(1 for s in records if s.startswith('0,'))
                    self.snap[tag].append([tick,count(e.split()[1:]),count(f['m']['effects']())])
        def images(self,tick,j,a,b,x,y):
            super().images(tick,j,a,b,x,y)
            for tag,key,slot,t in self.plots:
                if j!=slot or abs(t-tick)>12:continue
                if key=='role':
                    def role(p):return next((i for i,v in enumerate(p)if v[-1]),None)
                    self.snap[tag].append([tick,role(a),role(b)])
                if key in ('hp','head'):
                    def value(arr):
                        if not any(arr[12:16]):return None
                        return struct.unpack_from('<I',arr,8)[0]/256 if key=='hp' else arr[164]
                    self.snap[tag].append([tick,value(x),value(y)])
        def path(self,tick,j,text,right):
            super().path(tick,j,text,right)
            for tag,key,slot,t in self.plots:
                if j!=slot or key!='word' or abs(t-tick)>12:continue
                ptr=struct.unpack_from('<I',right,256)[0] if any(right[12:16]) else 0
                p=bytes.fromhex(text) if text!='-' else b''
                a=struct.unpack_from('<H',p,23+p[21]*4)[0] if p and p[19] else None
                v=pc.r(ptr+32+4*pc.r(ptr+30,1),2) if ptr and pc.r(ptr+28,1) else None
                self.snap[tag].append([tick,a,v])
        def result(self):return dict(**super().result(),samples=self.snap)
    for row in sys.stdin:
        if row.startswith('! '):
            pc.play(row,sys.stdin,f['m']['opening'],Trace(pc,row[2:].strip()))
