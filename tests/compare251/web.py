"""Track spawned Disruption Web coordinates in addition to caster records."""
import runpy,sys,hashlib
from pathlib import Path
f=runpy.run_path(str(Path(__file__).with_name('flight.py')))
pc=f['pc']
class Web(f['Flights']):
    area=False
    def __init__(self,engine):
        super().__init__(engine)
        self.firstWeb=None
        self.webDigests=[hashlib.sha256(),hashlib.sha256()]
        self.firstPlacement=[None,None]
        self.webTicks=[0,0]
    def effects(self,tick,rows):
        super().effects(tick,rows)
        fields=next(rows).split()
        if fields[0]!='W':raise ValueError('No fields')
        a=fields[1:]
        b=[]
        actor=pc.read(0x628430)
        seen=set()
        while actor:
            if actor in seen:raise ValueError('Invalid unit list')
            seen.add(actor)
            if self.area:
                pos=f'{pc.r(actor+40,2)},{pc.r(actor+42,2)}'
                if pc.r(actor+100,2)==202:b.append('D'+pos)
                im=pc.read(pc.read(actor+12)+28)
                while im:
                    if 388<=pc.r(im+8,2)<=390:b.append('P'+pos)
                    im=pc.read(im+4)
            elif pc.r(actor+100,2)==105:
                b.append(f'{pc.r(actor+40,2)},{pc.r(actor+42,2)}')
            actor=pc.read(actor+4)
        self.locations=(a,b)
        for j,(h,v)in enumerate(zip(self.webDigests,(a,b))):
            h.update((' '.join(v)+'\n').encode())
            if v and not self.firstPlacement[j]:self.firstPlacement[j]=[tick,v]
            self.webTicks[j]+=len(v)
        if a!=b and self.firstWeb is None:self.firstWeb=[tick,a,b]
    def result(self):
        return dict(**super().result(),web=dict(hashes=[h.hexdigest()for h in self.webDigests],
            first=self.firstWeb,placements=self.firstPlacement,ticks=self.webTicks))
if __name__=='__main__':
    for row in sys.stdin:
        if row.startswith('! '):pc.play(row,sys.stdin,f['m']['opening'],Web(pc))
