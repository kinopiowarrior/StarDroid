"""Re-read fade parameters in the early traces whose base layout omits them.
Keep the original unit projection unmodified and check the return offset too."""
import sys,runpy,struct,hashlib
from pathlib import Path
pool=runpy.run_path(str(Path(__file__).with_name('pools.py')))
f=pool['f']
pc=f['pc']
class Detail(f['Flights']):
    def __init__(self,engine):
        super().__init__(engine)
        self.firstAux={}
        self.primaryAux=[hashlib.sha256(),hashlib.sha256()]
        self.auxCount=0
    def images(self,t,j,a,b,left,right):
        super().images(t,j,a,b,left,right)
        if not any(left[12:16]) or not any(right[12:16]):return
        sp=struct.unpack_from('<I',right,12)[0]
        im=pc.read(sp+24)
        if not im:return
        x=left[104:114]+left[124:130]
        y=right[104:114]+right[124:130]
        if left[129] in (2,4,5,7,12) or right[129] in (2,4,5,7,12):
            x+=left[130:132]
            y+=pc.uc.mem_read(im+48,2)
        self.auxCount+=1
        for h,v in zip(self.primaryAux,(x,y)):h.update(bytes([len(v)])+v)
        for i,(n,m) in enumerate(zip(x,y)):
            if n!=m:self.firstAux.setdefault(str(i+104 if i<10 else i+114),[t,j,n,m])
    def result(self):
        return dict(**super().result(),parameters=dict(hashes=[h.hexdigest()for h in self.primaryAux],first=self.firstAux,records=self.auxCount))
if __name__=='__main__':
    for row in sys.stdin:
        if row.startswith('! '):
            init=pool['opening'] if '58' in row.split()[5:7] else f['m']['opening']
            pc.play(row,sys.stdin,init,Detail(pc))
