"""Compare independent shots, including movement, target and image state."""
import hashlib,runpy,sys,struct
from pathlib import Path
m=runpy.run_path(str(Path(__file__).with_name("pc.py")))
pc=m['pc']
names=('hp goal waypoint next flags facing turn nextDir type motion pos x y topSpeed speed '
       'nextSpeed vx vy accel direction desired owner state signal target weapon lifetime '
       'hit bounces sourceLink targetLink previousLink sprite elevation visualPos').split()
layer=('id flags mode direction x y animation wait base frame primary script nextPC').split()
def key(k):
    if k<len(names):return names[k]
    return 'image.'+layer[(k-len(names))%len(layer)]
def shots():
    rows=[]
    p=pc.read(0x64dec4)
    while p:
        if len(rows)>=128:raise ValueError('Too many projectiles')
        b=pc.uc.mem_read(p,112)
        f=lambda i:struct.unpack_from('<I',b,i)[0]
        w=lambda i:struct.unpack_from('<H',b,i)[0]
        row=[f(8),f(16),f(24),f(28),*b[32:36],w(36),b[39],*struct.unpack_from('<8I',b,40),
            w(72),b[74],b[75],b[76],b[77],b[79],f(88),*b[96:100],int(bool(f(100))),int(bool(f(92))),int(bool(f(104)))]
        if f(12):
            s=pc.uc.mem_read(f(12),36)
            row.extend([struct.unpack_from('<H',s,8)[0],s[13],struct.unpack_from('<I',s,20)[0]])
            main,image=struct.unpack_from('<II',s,24)
            seen=set()
            while image:
                if image in seen:raise ValueError('Bad projectile images')
                seen.add(image)
                data=pc.uc.mem_read(image,28)
                word=lambda i:struct.unpack_from('<H',data,i)[0]
                row.extend([word(8),word(12)&66,data[10],data[11],data[14],data[15],
                            data[22],data[23],word(24),word(26),int(image==main),word(16),word(18)])
                image=struct.unpack_from('<I',data,4)[0]
        rows.append(','.join(map(str,row)))
        p=f(4)
    if len(rows)!=pc.read(0x64debc):raise ValueError('PC list count mismatch')
    return rows

class Flights(m['Effects']):
    def __init__(self,engine):
        super().__init__(engine)
        self.digest=[hashlib.sha256(),hashlib.sha256()]
        self.fields={}
        self.tot=self.diffFlight=0
        self.types=set()
    def effects(self,tick,rows):
        super().effects(tick,rows)
        parts=next(rows).split()
        if parts[0]!='B':raise ValueError('Missing shots')
        a,b=parts[1:],shots()
        self.tot+=len(b)
        for h,v in zip(self.digest,(a,b)):h.update((' '.join(v)+'\n').encode())
        for right in b:self.types.add(int(right.split(',')[25]))
        if a!=b:
            self.diffFlight+=1
            if len(a)!=len(b):self.fields.setdefault('count',[tick,len(a),len(b)])
            for slot,(left,right) in enumerate(zip(a,b)):
                if left==right:continue
                x,y=[list(map(int,s.split(',')))for s in (left,right)]
                if len(x)!=len(y):self.fields.setdefault('layers',[tick,slot,x[25],len(x),len(y)])
                for index,(a0,b0) in enumerate(zip(x,y)):
                    if a0!=b0:self.fields.setdefault(key(index),[tick,slot,x[25],a0,b0])
    def result(self):
        return dict(**super().result(),flights=dict(hashes=[d.hexdigest()for d in self.digest],
            first=self.fields,different=self.diffFlight,records=self.tot,types=sorted(self.types)))
if __name__=='__main__':
    for row in sys.stdin:
        if row.startswith('! '):pc.play(row,sys.stdin,m['opening'],Flights(pc))
