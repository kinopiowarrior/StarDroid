"""Brood War 1.16.1 PC. Inspect the real 8-slot sorter and the local minimap dot renderer."""
from ai_ref import *
from unicorn.x86_const import *
stack=0x7ff000
stop=0x7fc000
rw=uc.reg_write
rr=uc.reg_read
def invoke(addr,*args,eax=0):
 for i,v in enumerate([stop,*args]):write(stack+4*i,v)
 rw(UC_X86_REG_EAX,eax);rw(UC_X86_REG_ESP,stack)
 uc.emu_start(addr,stop,count=60000)
 assert rr(UC_X86_REG_EIP) in [stop,0x4a4e74,0x4a4f48]
def rank(types,states,scores):
 base=0x59a0f0
 write(0x51268c,0);write(0x59b3d0,states[0])
 uc.mem_write(base,bytes(8*0x25c))
 for i,score in enumerate(scores):
    r=base+i*0x25c
    write(r+0x14,1);write(r+0x18,i);write(r+0x24c,score)
    write(0x59b418+72*i,types[i]);write(0x59b414+72*i,i);write(0x59b73c+4*i,states[i])
 invoke(0x4b34d0,base,len(types))
 print('PC',types,states,scores,[read(base+0x25c*i+0x18) for i in range(len(types))])
rank([2,2],[0,0],[50,100])
rank([2,2,2],[0,0,0],[50,50,100])
rank([2,2,2],[1,2,0],[25,200,100])
rank([2,1,1],[1,2,1],[100,200,10])
rank([2,2,2],[1,2,2],[10,200000000,20])
rank([2,2],[0,0],[1,268435456])
def hook(uc,addr,size,_):
 if addr==0x4a3fd0:
    colors.append(rr(UC_X86_REG_ECX)&255)
    st=rr(UC_X86_REG_ESP);rw(UC_X86_REG_EIP,read(st));rw(UC_X86_REG_ESP,st+20)
 else:uc.emu_stop()
for addr in (0x4a3fd0,0x4a4e74,0x4a4f48):uc.hook_add(UC_HOOK_CODE,hook,None,addr,addr)
p=0x59cca8;sp=0x743000
write(0x6283f8,p);write(0x57f0b0,1);write(0x5993ac,0);write(p+12,sp);write(p+0x64,0);write(p+0xdc,1)
write(sp+12,1);write(sp+20,750+65536*750);write(p+0x6c,0);write(0x664080,0x18010000)
# Two stand-in palette indices mark the local color and the secondary warning color.
uc.mem_write(0x6ceb32,bytes([117,0,42]))
for name,duration,index,sweep in [('hit',20,42,False),('alert',8,16,True),('ready',8,17,True)]:
 colors=[];uc.mem_write(p+0x8a,bytes([duration,index]));write(0x6d5bc0,0)
 uc.mem_write(0x59c1b8,bytes(256));write(0x59c1b8,int(sweep))
 invoke(0x4a48e0)
 for tick in range(1,43):
    redraw=False
    if not tick%2:
        invoke(0x4a4e40)
        redraw=rr(UC_X86_REG_EIP)==0x4a4e74
    invoke(0x4a4f10)
    redraw=redraw or rr(UC_X86_REG_EIP)==0x4a4f48
    if redraw:invoke(0x4a48e0)
    if tick in [8,20,22,40]:print(name,'ms',tick*100,'counter',read(p+0x8a)&255)
 print(name,'local paint indices',colors)

colors=[]
uc.mem_write(p+0x8a,bytes([20,42]))
write(sp+12,0)
for tick in range(25):invoke(0x4a48e0)
print('hidden, 25 redraws',read(p+0x8a)&255,'paints',colors)
write(sp+12,1)
for tick in range(2):invoke(0x4a48e0)
print('visible, two redraws',read(p+0x8a)&255,'paints',colors)
