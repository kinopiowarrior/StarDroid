"""Install the caller's GRP headers and sprite offset tables for pose tests."""
from pathlib import Path
import struct

class Geometry:
    def __init__(self,uc,source):
        memory=bytearray()
        address=0x2800000
        self.grp={}
        self.pointers={}
        for line in Path(source).read_text().splitlines():
            kind,image,count,size,*values=map(int,line.split())
            target=address+len(memory)
            if kind==0:
                self.grp[image]=target
                self.pointers[0x51ced0+4*image]=target
                assert len(values)==1
                memory.extend(struct.pack('<HHH',count,size,values[0]))
                memory.extend(bytes(count*8))
            else:
                base=0x52e5c8 if kind==1 else 0x51f2a8+4*999*(kind-2)
                assert len(values)==count*size*2
                self.pointers[base+4*image]=target
                memory.extend(struct.pack('<II',count,size))
                memory.extend(struct.pack('<'+'I'*count,*[8+count*4+i*size*2 for i in range(count)]))
                memory.extend(bytes(x&255 for x in values))
            memory.extend(bytes(-len(memory)%4))
        uc.mem_map(address,(len(memory)+4095)&~4095)
        uc.mem_write(address,bytes(memory))

    def install(self,unit,n,read,write,r):
        for a,p in self.pointers.items():write(a,p)
        for i in range(1,n+1):
            im=read(read(unit(i)+12)+28)
            while im:
                write(im+44,self.grp[r(im+8,2)])
                im=read(im+4)
