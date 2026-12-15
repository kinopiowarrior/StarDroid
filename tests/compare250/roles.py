"""Inspect primary-image assignments on every actor where roles differ."""
import sys,struct
from pathlib import Path
import runpy
module=runpy.run_path(str(Path(__file__).with_name('pc.py')))
pc,Observer,before_first_frame=(module[k] for k in ('pc','Observer','before_first_frame'))

class Roles(Observer):
    def __init__(self,engine):
        super().__init__(engine)
        self.other=[]
        self.retired={}
    def images(self,tick,j,parts,sprites,left,right):
        super().images(tick,j,parts,sprites,left,right)
        if [p[-1]for p in parts]==[p[-1]for p in sprites]:return
        def main(images):
            return next((i for i,r in enumerate(images) if r[-1]),-1)
        sp=struct.unpack_from('<I',right,12)[0]
        ptr=pc.read(sp+24) if sp else 0
        if ptr and main(sprites)<0:
            self.retired[j]=(tick,ptr)
            return
        last=self.retired.get(j)
        self.other.append(dict(tick=tick,actor=j,host=main(parts),pc=main(sprites),
            live=[v[0] for v in sprites],previousOutsideTick=last[0] if last else None,
            sameReference=bool(last and ptr==last[1]),empty=not bool(ptr)))
    def result(self):
        return dict(**super().result(),otherRoles=self.other)
if __name__=='__main__':
    for row in sys.stdin:
        if row.startswith('! '):pc.play(row,sys.stdin,before_first_frame,Roles(pc))
