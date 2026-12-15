"""Execute the PC unit, bullet and independent effect routines on each tick."""
import hashlib,runpy,struct,sys
from pathlib import Path
previous=Path(__file__).resolve().parents[1]/'compare250'
sys.path.insert(0,str(previous))
module=runpy.run_path(str(previous/'pc.py'))
pc,Observer,before_first_frame=(module[k]for k in ('pc','Observer','before_first_frame'))

def opening():
    before_first_frame()
    # The original effect-pool initializer also makes a hidden UI cursor.
    # Keep that object in the PC simulation, separate from game effects.
    pc.advance(0x488550)
    if not pc.read(0x654878) or pc.read(0x654874)!=pc.read(0x652918):
        raise ValueError("Unexpected PC effect list")

def effects():
    result=[]
    node=pc.read(0x654874)
    cursor=pc.read(0x652918)
    seen=set()
    while node:
        if node in seen or len(seen)>=500:raise ValueError('Invalid effect list')
        seen.add(node)
        sp=pc.read(node+12)
        if node!=cursor:
            s=pc.uc.mem_read(sp,36)
            vals=[struct.unpack_from('<H',s,8)[0],s[13],*struct.unpack_from('<HH',s,20)]
            primary,im=struct.unpack_from('<II',s,24)
            while im:
                if im in seen:raise ValueError('Invalid effect image list')
                seen.add(im)
                b=pc.uc.mem_read(im,28)
                word=lambda offset:struct.unpack_from('<H',b,offset)[0]
                vals.extend([word(8),word(12)&66,b[10],b[11],b[14],b[15],b[22],b[23],
                    word(24),word(26),int(im==primary),word(16),word(18)])
                im=struct.unpack_from('<I',b,4)[0]
            result.append(','.join(map(str,vals)))
        node=pc.read(node+4)
    return result

class Effects(Observer):
    independent_poses=True
    def __init__(self,engine):
        super().__init__(engine)
        self.fx=[hashlib.sha256(),hashlib.sha256()]
        self.firstFX=None
        self.fxDiff=self.numFX=self.numLayers=self.ticks=0
    def effects(self,tick,rows):
        pc.advance(0x488510)
        parts=next(rows).split()
        if not parts or parts[0]!='E':raise ValueError('Missing effect data')
        a,b=parts[1:],effects()
        self.numFX+=len(b)
        self.numLayers+=sum((image.count(',')-3)//13 for image in b)
        self.ticks+=1
        for h,v in zip(self.fx,(a,b)):h.update((' '.join(v)+'\n').encode())
        if a!=b:
            self.fxDiff+=1
            if self.firstFX is None:self.firstFX=[tick,a,b]
    def result(self):
        return dict(**super().result(),effects=dict(hashes=[d.hexdigest()for d in self.fx],
            first=self.firstFX,different=self.fxDiff,sprites=self.numFX,images=self.numLayers,frames=self.ticks))
if __name__=='__main__':
    for row in sys.stdin:
        if row.startswith('! '):pc.play(row,sys.stdin,opening,Effects(pc))
