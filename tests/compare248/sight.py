"""Exercise all eight PC vision masks in both playback modes."""
import sys,os
from pathlib import Path
sys.path.insert(0,"tests/compare236")
from base import *

for j in range(8):byte(0x57eee8+j*36,2)
byte(0x596874,1);byte(0x596877,0)
rows=[]
for mode in (0,1):
 write(0x6d0f14,mode)
 for h in (0,768):
  for j in range(8):
   write(0x512678,j)
   for m in range(256):
    write(0x57f1ec+j*4,h|(1<<j))
    byte(0x728000,13);w(0x728001,m,2)
    run(0x4bf9c0,0x728000)
    result=read(0x57f1ec+j*4)
    rows.append((mode,j,h,m,result))
assert len(rows)==8192
assert all(result==(high|mask|(1<<slot)) for mode,slot,high,mask,result in rows)
print("PASS 4096 shared vision masks in both PC modes")
