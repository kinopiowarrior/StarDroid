from base import *
byte(0x58d634+12*2+1,0);byte(0x58d634+12*1+2,0)
write(0x6bee68,128);write(0x6bb930,128)
write(0x6284a0,0);write(0x6284a4,2048*65537)
def box(i,x,y):
    b=struct.unpack('<hhhh',uc.mem_read(0x6617c8+8*i,8))
    return (x-b[0],y-b[1],x+b[2],y+b[3])
