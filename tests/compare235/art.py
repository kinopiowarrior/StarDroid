"""Run the PC carried-image decision for the same 135 cases as moving235.cpp.

Pass the local 1.16.1 executable as the only argument. The PC routine makes
the image choice, resource replacement, link and offset decisions. Prevent
calls to the graphics allocator, visibility, sound and order queue. Supply two
image modifier values to exercise both sides of the team color condition.
"""
from pathlib import Path
import hashlib
import struct
import sys

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_ESI,
                               UC_X86_REG_ESP, UC_X86_REG_EIP)

def require(ok, context):
    if not ok:
        raise RuntimeError(context)

def load(path):
    data = path.read_bytes()
    require(hashlib.sha256(data).hexdigest() ==
            'ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46',
            'Expected PC 1.16.1')
    pc = Uc(UC_ARCH_X86, UC_MODE_32)
    pc.mem_map(0x400000, 0x400000)
    pe, = struct.unpack_from('<I', data, 0x3c)
    count, = struct.unpack_from('<H', data, pe+6)
    size, = struct.unpack_from('<H', data, pe+20)
    for i in range(count):
        start, length, offset = struct.unpack_from('<III', data, pe+24+size+40*i+12)
        if length:
            pc.mem_write(0x400000+start, data[offset:offset+length])
    return pc

def verify(path):
    pc = load(path)
    worker, item = 0x59cb58, 0x59cb58+336
    stack, end, image, sprite = 0x740000, 0x730000, 0x724000, 0x726000
    def write(addr, value, size=4):
        pc.mem_write(addr, value.to_bytes(size,'little'))
    def get(addr, size=4):
        return int.from_bytes(pc.mem_read(addr, size),'little')

    # Intercept the subsystem boundaries called from 4F3CA0.
    calls = []
    def boundary(u, address, size, pop):
        sp = u.reg_read(UC_X86_REG_ESP)
        result = 0
        if address == 0x4f3900:
            require(u.reg_read(UC_X86_REG_EAX)==worker, 'cleared wrong worker')
        if address == 0x498e00:
            require(u.reg_read(UC_X86_REG_EAX)==sprite, 'wrong parent sprite')
            calls.append(('image', u.reg_read(UC_X86_REG_ESI)))
            result = image
        if address == 0x4d5a00:
            require(u.reg_read(UC_X86_REG_ECX)==image, 'wrong offset image')
        calls.append(address)
        u.reg_write(UC_X86_REG_EAX, result)
        u.reg_write(UC_X86_REG_EIP, get(sp))
        u.reg_write(UC_X86_REG_ESP, sp+4+pop)

    for addr, pop in ((0x4f3900,0),(0x4e3f30,4),(0x4e6340,0),(0x4745f0,8),
                      (0x475000,0),(0x498e00,12),(0x4d5a00,0)):
        pc.hook_add(UC_HOOK_CODE, boundary, user_data=pop, begin=addr, end=addr)
    count = 0
    for tid in (7,41,64):
        for kind in (128,129,*range(215,228)):
            for old in (0,1,2):
                for modifier in (0,14):
                    pc.mem_write(worker, bytes(672))
                    pc.mem_write(image, bytes(80))
                    write(worker+12, sprite)
                    write(worker+0x64, tid, 2)
                    write(worker+0xe0, old, 1)
                    write(item+0x64, kind, 2)
                    write(item+0x4c, 1, 1)
                    write(item+0x4d, 97, 1)
                    write(image+0xa, modifier, 1)
                    write(stack, end)
                    write(stack+4, worker)
                    write(stack+8, item)
                    calls.clear()
                    pc.reg_write(UC_X86_REG_ESP, stack)
                    pc.emu_start(0x4f3ca0, end, count=350)
                    intended = {128:958,129:959}.get(kind,kind+177)
                    require(pc.reg_read(UC_X86_REG_EIP)==end and
                            get(worker+0xc0)==item and get(item+0xd4)==worker and
                            get(worker+0xe0,1)==4 and get(image+0xc,2)&128 and
                            get(image+0x30)==int(modifier==14) and
                            ('image',intended) in calls and 0x4d5a00 in calls and
                            (0x4f3900 in calls)==bool(old) and
                            (0x4e3f30 in calls)==(kind==215),
                            (tid,kind,old,modifier,calls))
                    count += 1
    require(count==270,'wrong scenario count')
    print('PASS 135 PC carried image choices with two modifiers each, 270 runs')

if __name__=='__main__':
    verify(Path(sys.argv[1]))
