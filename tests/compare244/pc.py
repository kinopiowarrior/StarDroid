"""Run the fixed x86 1.16.1 simulation from frame-zero seeds only.

Use compare236's executable hash check and DAT loader. Rendering and visibility
redraws are omitted. Damage and spawn offsets still affect simulation. Each case has its own
unit list and spatial index, retained across all ticks of that case.
"""
import os
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "compare236"))
from spell import *
from unicorn import UC_HOOK_MEM_INVALID, UC_HOOK_BLOCK
from collections import deque
fill("flingy",0x515a38)
run(0x4531a0,0)
run(0x49e010,0);run(0x46d4c0,0)
w(0x57f1d4,64,2);w(0x57f1d6,64,2);write(0x6d1260,0x790000)
uc.mem_write(0x790000,struct.pack("<I",0x10000)*4096)
write(0x6d5bfc,0x760000)
write(0x760000+0x97a1c,0x7fd000)
write(0x6d5cd8,0x750000);w(0x628450,2048,2);w(0x6284b4,2048,2)
byte(0x57eee8,2);write(0x6d11c8,1);byte(0x57f0b0,1)
sp=sprite+64
im=0x775000
script=(root/'dat/iscript.dat').read_bytes()
uc.mem_map(0x800000,0x200000)
uc.mem_write(0x800000,script);write(0x6d1200,0x800000)
uc.mem_write(0x830000,bytes.fromhex('c3'))
w(0x840000,2048,2);write(0x840002,0x400040)

def skip(uc,pc,sz,k):
    esp=rr(UC_X86_REG_ESP)
    rw(UC_X86_REG_ESP,esp+4+k)
    rw(UC_X86_REG_EIP,read(esp))
for site,k in [(0x4e5f30,4)]:
    uc.hook_add(UC_HOOK_CODE,skip,begin=site,end=site,user_data=k)
trace=deque(maxlen=8)
if os.getenv('TRACE'):
    uc.hook_add(UC_HOOK_BLOCK,lambda uc,pc,sz,k:trace.append(hex(pc)))
def need(uc,kind,addr,sz,value,data):
    print('ERR',hex(rr(UC_X86_REG_EIP)),hex(addr),sz,kind,list(trace),[hex(z) for z in struct.unpack('<8I',uc.mem_read(rr(UC_X86_REG_ESP),32))],file=sys.stderr)
    return False
uc.hook_add(UC_HOOK_MEM_INVALID,need)
def links(head,tail,base,size,count):
    write(head,base)
    if tail:write(tail,base+(count-1)*size)
    data=bytearray(count*size)
    for i in range(count):struct.pack_into('<II',data,i*size,base+(i-1)*size if i else 0,base+(i+1)*size if i<count-1 else 0)
    return base,bytes(data)
image_pool=links(0x57eb68,0x57eb70,0x900000,64,512)
uc.mem_write(0x51ced0,struct.pack('<I',0x840000)*999)
uc.mem_write(0x51f2a8,struct.pack('<I',0x870000)*(5*999))
write(0x6d1238,0x8b0000)
write(0x5993a8,0x8b1000);write(0x5993c4,0x8b1000);write(0x6d5ec8,0x8b4000)
bullet_pool=links(0x64eed8,0x64eedc,0x928000,112,128)
sprite_pool=links(0x63fe30,0x63fe34,0x930000,36,256)
write(0x5993d0,0x8b8000)
uc.mem_write(0x52e5c8,struct.pack("<I",0x870000)*999)
write(0x6d1220,0x8b0000)
# 0x498260 uses sprite landing offsets to separate twin births.
# Encode offsets from the game data in the original LO table format.
offset_ptrs = {}
dest = 0x950000
# Damage overlays consume the shared RNG even without rendering.
for base, name in [(0x52217c,"birth.tsv"),(0x520244,"damage.tsv")]:
    for line in (root/'dat'/name).read_text().splitlines():
        image, count, size, *values = map(int, line.split())
        if len(values) != count*size*2:
            raise ValueError("Incomplete sprite offset data")
        table = [8+count*4+size*2*i for i in range(count)]
        data = struct.pack('<'+'I'*(count+2),count,size,*table) + bytes(v&255 for v in values)
        if dest + len(data) > 0xa00000:
            raise ValueError("Sprite offsets exceed mapped space")
        if base == 0x520244:
            n = sum(values[k:k+2] != [127,127] for k in range(0,2*size,2))
            byte(0x5240d0+image,2*n)
        offset_ptrs[base+image*4] = dest
        uc.mem_write(dest,data)
        dest += len(data)
# Full-game spatial searches use the largest footprint from units.dat.
# Do this before the restore point so every independent case has PC bounds.
run(0x42fee0,0)
assert (r(0x6bee68,2),r(0x6bb930,2)) == (256,160)
snapshot=bytes(uc.mem_read(0x510000,0x220000))
def restore(seeds,rand,ctr,ctr2,mode,layers,*,large=False):
    uc.mem_write(0x510000,snapshot)
    uc.mem_write(*image_pool)
    uc.mem_write(*bullet_pool);uc.mem_write(*sprite_pool)
    write(0x6bee84,0x850000);write(0x6bee8c,0x850000)
    capacity=192 if large else 32
    uc.mem_write(0x850000,bytes(128*capacity))
    for i in range(capacity-1):write(0x850000+i*128,i+2)
    uc.mem_write(0x760000,bytes(0x97a20));write(0x760000+0x97a1c,0x7fd000)
    uc.mem_write(0x790000,struct.pack("<I",0x10000)*4096)
    players={};boxes=[]
    mapping={v[1]:unit(i) for i,v in enumerate(seeds,1)}
    k={11:2,12:5}.get(mode,0)
    uc.mem_write(0x750000,bytes([k])*(171*171))
    for i,vals in enumerate(seeds,1):
        owner=vals[19]&255
        a=unit(i);sp=sprite+64*i;im=0x775000+64*i
        unit_type=vals[0x64//4]&65535
        x=vals[10]&65535;y=vals[10]>>16
        uc.mem_write(a,struct.pack('<84I',*vals))
        write(a,unit(i-1) if i>1 else 0);write(a+4,unit(i+1) if i<len(seeds) else 0);write(a+12,sp)
        uc.mem_write(sp,bytes(36))
        byte(sp+10,owner)
        w(sp+8,vals[0],2);byte(sp+12,255)
        byte(sp+13,vals[0]>>16)
        write(0x6284a4,2048*65537)
        write(a+0x74,0);write(a+0x78,0)
        if vals[29]:
            o=0x771000+i*64
            uc.mem_write(o,bytes(20))
            byte(o+8,vals[29]-1);w(o+10,228,2);write(o+12,vals[30]);write(o+16,mapping.get(vals[81],0))
            write(a+0x74,o);write(a+0x78,o)
            if vals[79]:
                q=o+20
                uc.mem_write(q,bytes(20))
                byte(q+8,vals[79]-1);w(q+10,228,2);write(q+12,vals[80]);write(q+16,mapping.get(vals[82],0))
                write(a+0x78,q);write(o+4,q);write(q,o)
        write(sp+20,vals[3]);write(sp+24,im);write(sp+28,im);write(sp+32,im)
        uc.mem_write(im,bytes(64));write(im+60,sp)
        w(im+8,vals[28],2);w(im+10,vals[32]>>8,1);w(im+11,vals[32],1);w(im+12,vals[28]>>16,2)
        for slot in range(5):write(0x51f2a8+4*(slot*999+(vals[28]&65535)),0x870000)
        write(im+0x10,vals[26]);write(im+0x14,vals[27]);write(im+0x18,vals[31])
        write(im+0x2c,0x840000);write(im+0x30,vals[32]>>16)
        write(im+0x38,{2:0x4d5d70,5:0x4d5d70,4:0x4d5d10,7:0x4d5d10}.get(r(im+10,1),0x830000))
        if layers[i-1]:
            pieces=layers[i-1]
            for j,(main,kind,flags,modifier,facing,xoff,yoff,hdr,pc,ret,ani,wait,fbase,fi,d1,d2,sflags) in enumerate(pieces):
                im=(0x1200000 if large else 0x880000)+0x4000*i+64*j
                uc.mem_write(im,bytes(64))
                w(im+8,kind,2);byte(im+10,modifier);byte(im+11,facing);w(im+12,flags,2)
                byte(im+14,xoff);byte(im+15,yoff)
                for delta,num in [(16,hdr),(18,pc),(20,ret),(24,fbase),(26,fi)]:w(im+delta,num,2)
                byte(im+22,ani);byte(im+23,wait)
                write(im+0x2c,0x840000);byte(im+0x30,d1);byte(im+0x31,d2)
                write(im+0x38,{2:0x4d5d70,5:0x4d5d70,4:0x4d5d10,7:0x4d5d10}.get(modifier,0x830000))
                write(im+60,sp)
                byte(sp+14,sflags)
                if main:write(sp+24,im)
                if j==0:write(sp+28,im)
                else:write(im,im-64);write(im-60,im)
                write(sp+32,im)
                for slot in range(5):write(0x51f2a8+4*(slot*999+kind),0x870000)
        for j in (26,27,28,31,32,60,61,63,79,80,81,82):write(a+4*j,0)

        if owner in players:
            write(players[owner]+0x6c,a)
            write(a+0x68,players[owner])
        else:write(0x6283f8+4*owner,a)
        players[owner]=a
        boxes.append(box(unit_type,x,y))
        if r(a+0xdc,1)&4:
            addr=0x750000+x//48+y//48*171
            byte(addr,r(addr,1)+1)
        for idx in (5,23,48,50,52,59):
            if vals[idx] in mapping:write(a+4*idx,mapping[vals[idx]])
    a=unit(1)
    for addr in (0x582144,0x5821a4,0x5821d4,0x582234,0x582264,0x5822c4):write(addr,400)
    if mode>=50:
        for k in range(44):
            byte((0x58ce24 if k<24 else 0x58f038)+k,1)
            byte((0x58cf44 if k<24 else 0x58f128)+k,1)
    byte(0x57eee8+36,2);byte(0x58d634+1,0);byte(0x58d634+12,0)
    write(0x57f1ec,1);write(0x57f1f0,2)
    for k in range(46):byte(0x58d088+k,1)
    write(0x57f0f0,seeds[0][60]);write(0x57f120,seeds[0][61])
    write(0x59cca4,ctr);write(0x6283e8,ctr2)
    write(0x628430,a);write(0x62842c,0);write(0x6283ec,0);write(0x6283f4,0)
    # Spell fields and other summons need free unit slots.
    uc.mem_write(*links(0x628438,0x62843c,unit(max(3,len(seeds)+1)),336,24))
    write(0x628434,unit(len(seeds)))
    write(0x51ca14,rand)
    write(0x64b2e0,0x770000);write(0x64b2e4,0x770000+20*(capacity-1))
    for i in range(capacity):write(0x770000+i*20,0x770000+(i-1)*20 if i else 0);write(0x770004+i*20,0x770000+(i+1)*20 if i<capacity-1 else 0)
    for address, ptr in offset_ptrs.items():
        write(address, ptr)
    load_index(boxes)
def advance(address):
    # Path and multi-unit work can exceed the short single-routine
    # instruction limit of the older probe. Keep a finite per-pass bound.
    write(0x6bee64,0)
    write(0x6bee6c,0)
    write(stack,stop)
    rw(UC_X86_REG_ESP,stack)
    rw(UC_X86_REG_EAX,0)
    rw(UC_X86_REG_EBX,0)
    uc.emu_start(address,stop,count=20000000)
    if rr(UC_X86_REG_EIP)!=stop:
        raise RuntimeError('Unit pass did not return')

def sim(rows):
    for row in rows:
        if not row.startswith('! '):continue
        print(row.strip(),flush=True)
        mode,frames=map(int,row.split()[2:4])
        seeds=[];layers=[]
        for j in range(2 if (50<=mode<2000 or mode>=3000) else 1):
            layer=[]
            row=next(rows)
            while row.startswith('+'):
                layer.append(tuple(map(int,row.split()[1:])))
                row=next(rows)
            layers.append(layer)
            _,f,seed,c1,c2,buf=row.split()
            assert int(f)==0
            seeds.append(struct.unpack('>84I',bytes.fromhex(buf)))
        restore(seeds,int(seed),int(c1),int(c2),mode,layers)
        for f in range(frames+1):
            if f:
                write(0x57f23c,f)
                try:
                    advance(0x4ed000)
                    advance(0x48c3d0)
                except Exception as err:
                    print('frame',f,hex(rr(UC_X86_REG_EIP)),list(trace),err,file=sys.stderr)
                    raise
            for i in range(1,len(seeds)+1):
                a=unit(i)
                vals=list(struct.unpack('<84I',uc.mem_read(a,336)))
                vals[60]=read(0x57f0f0);vals[61]=read(0x57f120)
                print('@',f,read(0x51ca14),read(0x59cca4),read(0x6283e8),struct.pack('>84I',*vals).hex())
if __name__=='__main__':sim(sys.stdin)
