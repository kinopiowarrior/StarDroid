"""Isolate a PC link removal at replay coordinates. Excluded from frame totals.

Start with linked projectiles created by PC routines. Stage the recorded
aim, final position, and nearby unit positions. Call the original unlink
routine, then advance only the projectile and effect lists. The control
keeps the target stationary at the old aim. This tests a local mechanism,
without claiming to import a complete Windows replay state.
"""
import json,sys,struct
spell,control,subset=map(int,sys.argv[2:5])
del sys.argv[2:]
from web import Web,pc,f

class Complete(BaseException):pass
def pos(x,y):return x|(y<<16)
def xy(q):return [q&65535,q>>16]
class Impact(Web):
    area=spell==60
    def effects(self,tick,rows):
        super().effects(tick,rows)
        p=pc.read(0x64dec4)
        shots=[]
        while p:
            if pc.r(p+96,1)==spell:shots.append(p)
            p=pc.read(p+4)
        if len(shots)!=(2 if spell==101 else 1):return
        target=pc.read(shots[0]+92)
        assert target and all(pc.read(p+92)==target for p in shots)
        assert pc.r(target+100,2)==(39 if spell==101 else 0)
        aim,final=((1117,504),(1140,504)) if spell==101 else ((1229,1504),(1224,1507))
        if control:final=aim
        for p in shots:pc.write(p+88,pos(*aim))
        pc.write(target+40,pos(*final))
        pc.write(pc.read(target+12)+20,pos(*final))
        pc.rw(pc.UC_X86_REG_ECX,target)
        pc.run(0x48aac0,0)
        observed=[xy(pc.read(p+88))for p in shots]
        assert not any(pc.read(p+92)for p in shots)
        # The removed actor is outside the query. The probe has room for
        # three Marines plus two Zerglings. Repeat with the fourth Marine.
        actors={}
        if spell==60:
            slots={0:[(3045,1274,1557),(2919,1278,1520),(2888,1295,1500)],
                   37:[(2931,1155,1573),(2863,1153,1544)]}
            if subset:slots[0][-1]=(2884,1298,1538)
            boxes=[]
            for index in range(1,8):
                actor=pc.unit(index)
                kind=pc.r(actor+100,2)
                if actor==target or kind==46:
                    x,y=100+index*40,100
                else:
                    slot,x,y=slots[kind].pop()
                    actors[actor]=slot
                pc.write(actor+40,pos(x,y))
                pc.write(pc.read(actor+12)+20,pos(x,y))
                a,b,c,d=struct.unpack('<hhhh',pc.uc.mem_read(0x6617c8+kind*8,8))
                boxes.append((x-a,y-b,x+c,y+d))
            assert all(not q for q in slots.values())
            pc.load_index(boxes)
        for _ in range(16):
            pc.advance(0x48c3d0)
            pc.advance(0x488510)
        hits=[]
        fields=[]
        u=pc.read(0x628430)
        while u:
            if pc.r(u+100,2)==105:fields.append(xy(pc.read(u+40)))
            if u in actors:
                im=pc.read(pc.read(u+12)+28)
                while im:
                    if 388<=pc.r(im+8,2)<=390:hits.append(actors[u])
                    im=pc.read(im+4)
            u=pc.read(u+4)
        print(json.dumps(dict(spell=spell,control=control,subset=subset,aim=aim,last=final,
            linked=len(shots),unlinked=observed,fields=fields,affected=sorted(hits),tested=sorted(actors.values()))))
        raise Complete()
try:
    for row in sys.stdin:
        if row.startswith('! '):pc.play(row,sys.stdin,f['m']['opening'],Impact(pc))
except Complete:pass
else:raise ValueError('The original spell never linked')
