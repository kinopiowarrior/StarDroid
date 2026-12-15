"""Prepare PC memory for a classic map already loaded by the host."""
import struct
from pathlib import Path

PATHS=0xb00000
TILES=0xc00000
EDGES=0xd00000
class Terrain:
    def __init__(self,path):
        with Path(path).open() as f:
            row=lambda: list(map(int,next(f).split()))
            self.w,self.h,n,ns=row()
            assert n<5000 and ns<25000
            self.paths=bytearray(0x97a20)
            def put(off,fmt,*vals):
                struct.pack_into('<'+fmt,self.paths,off,*vals)
            put(0,"III",n,PATHS+0x92bfc,PATHS+0x2000c+ns*6)
            ids=row()
            assert len(ids)==65536
            put(12,'65536H',*ids)
            self.flags=row()
            assert len(self.flags)==self.w*self.h
            self.tiles=struct.pack('<%dI'%len(self.flags),*[x<<16 for x in self.flags])
            for i in range(ns):
                put(0x2000c+6*i,'HHH',*row())
            pos=0x92bfc
            for i in range(n):
                index,flags,group,count,cx,cy,x1,y1,x2,y2,num,blocked,*neighbors=row()
                assert i==index and num+blocked==len(neighbors)
                offset=0x449fc+i*64
                addr=offset+44
                if len(neighbors)>10:
                    addr=pos
                    pos+=len(neighbors)*2
                assert pos<=0x97a1c
                put(offset,"HHHBBIIii4HBB",flags&65535,group&65535,count&65535,num,len(neighbors),0,
                    PATHS+addr,cx,cy,x1&65535,y1&65535,x2&65535,y2&65535,0,int(0 in neighbors[num:]))
                put(addr,str(len(neighbors))+'H',*neighbors)
            put(0x97a1c,'I',EDGES)
            edges=bytearray(64)
            for j in range(4):
                total,=row()
                struct.pack_into("<I",edges,j*4,EDGES+len(edges))
                struct.pack_into("<H",edges,16+j*2,total)
                struct.pack_into("<H",edges,24+j*2,total)
                for i in range(total):
                    edges.extend(struct.pack("<hhhBB",*row()))
            assert len(edges)<0x100000
            self.edges=bytes(edges)
            megas,walk=row(),row()
            assert len(megas)==self.w*self.h and len(walk)<=524288
            self.megas=struct.pack('<%dH'%len(megas),*megas)
            # Use a dense CV5 table. Every entry resolves to the same underlying
            # terrain megatile as the walk mask. Index zero is the fallback.
            ids={v:i+1 for i,v in enumerate(sorted(set(m&0x7fff for m in megas)))}
            assert len(ids)<32768
            self.gfx=struct.pack('<%dH'%len(megas),*(ids[m&0x7fff] for m in megas))
            cv=bytearray(52*(1+len(ids)//16))
            for v,i in ids.items():
                struct.pack_into('<H',cv,52*(i//16)+20+2*(i%16),v)
            self.cv=bytes(cv)
            self.walk=struct.pack('<%dH'%len(walk),*walk)
        self.paths=bytes(self.paths)
    def install(self,uc,write,w):
        for ptr,value in [(0x628494,0xe00000),(0x5993d0,0xf00000),(0x6d5bfc,PATHS),(0x6d1260,TILES),(0x6284a4,self.w*32+(self.h*32<<16))]:
            write(ptr,value)
        for ptr,value in [(0x57f1d4,self.w),(0x57f1d6,self.h),(0x628450,self.w*32),(0x6284b4,self.h*32)]:
            w(ptr,value,2)
        write(0x5993a8,0x1000000)
        write(0x5993c4,0x1000000)
        write(0x6d5ec8,0x1040000)
        uc.mem_write(0x1000000,self.gfx)
        uc.mem_write(0x1040000,self.cv)
        # Inactive region lists for players with no computer controller.
        for i in range(12):write(0x69a604+i*4,0x1100000)
        uc.mem_write(0xe00000,self.megas)
        uc.mem_write(0xf00000,self.walk)
        uc.mem_write(PATHS,self.paths)
        uc.mem_write(TILES,self.tiles)
        uc.mem_write(EDGES,self.edges)
