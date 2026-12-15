#!/usr/bin/env python3
"""Bounded BNUpdate type 0/1 reconstruction from caller-owned game data.
Derived independently from static inspection of the original StarCraft 1.02
BNUpdate decoder routines 0x402d40, 0x402f30, 0x403210 and 0x403290. This
Python implementation executes no Windows code. It reconstructs individual
records for offline reference fingerprinting; it never edits an installation.

The header contains the SOURCE CRC32, not a target checksum. Header checks and
output length alone do not prove a decoder correct: tests compare 12 decoded
members against a separate full-file 1.02 updater archive. See
validation/bnupdate-delta119.json and tests/test_bnupdate_delta119.py.
"""
import struct,zlib

def u16(b,i): return struct.unpack_from('<H',b,i)[0]
def u32(b,i): return struct.unpack_from('<I',b,i)[0]

class Reader:
 def __init__(self,b):self.b=b;self.at=0
 def bytes(self,n):
  if n<0 or n>len(self.b)-self.at:raise ValueError('Truncated delta')
  v=self.b[self.at:self.at+n];self.at+=n;return v
 def byte(self):return self.bytes(1)[0]
 def word(self):return int.from_bytes(self.bytes(2),'little')
 def var(self,signed=False):
  v=self.byte()
  if not(v&128):n=7;v&=127
  elif not(v&64):n=14;v=(v&63)|(self.byte()<<6)
  else:
   first=v;n=21;v=(v&31)|(self.byte()<<5)|(self.byte()<<13)
   if first&32:n=29;v|=self.byte()<<21
  if signed and v&(1<<(n-1)):v-=1<<n
  return v

def apply(record,base=b''):
 if len(record)<24 or len(record)>64*1024*1024+32 or record[:3]!=b'\x18\0\4':raise ValueError('Bad record header or record size')
 typ=record[3];crc,old,new=struct.unpack_from('<III',record,4)
 if old>64*1024*1024 or new>64*1024*1024:raise ValueError('Size limit')
 if old!=len(base):raise ValueError(('Wrong source size',old,len(base)))
 if crc!=zlib.crc32(base):raise ValueError(('Wrong source CRC',hex(crc),hex(zlib.crc32(base))))
 if typ==1:
  if len(record)!=24+new:raise ValueError('Wrong direct length')
  return record[24:]
 if typ!=0:raise ValueError(('Unsupported type',typ))
 if len(record)==24:
  if new!=old:raise ValueError('Empty delta resize')
  return base
 if len(record)<32:raise ValueError('Truncated section header')
 nctrl,nadj=struct.unpack_from('<II',record,24)
 if nctrl+nadj!=len(record)-32:raise ValueError('Section lengths')
 control=Reader(record[32:32+nctrl]);adjust=Reader(record[32+nctrl:])
 differences=bytearray(base)
 for at in range(len(base)-2,1,-2):struct.pack_into('<H',differences,at,(u16(base,at)-u16(base,at-2))&65535)
 out=bytearray();oldpos=0
 while control.at<len(control.b):
  op=control.word();kind=op&0xc000;n=op&0x3fff
  if kind in (0x4000,0x8000):oldpos+=control.var(True)
  if n>new-len(out):raise ValueError('Output overflow')
  if kind==0:out.extend(control.bytes(n))
  elif kind==0x4000:
   if oldpos<0 or oldpos+n>len(base):raise ValueError('Copy source bounds')
   out.extend(base[oldpos:oldpos+n])
  elif kind==0x8000:
   if n%2 or oldpos<0 or oldpos+n>len(differences) or (n and len(out)<2):raise ValueError('Differential copy bounds')
   for pos in range(oldpos,oldpos+n,2):out.extend(struct.pack('<H',(u16(differences,pos)+u16(out,len(out)-2))&65535))
  elif kind==0xc000:out.extend(b'\0'*n)
  oldpos+=n
 if len(out)!=new:raise ValueError(('Wrong decoded length',len(out),new))
 if nadj:
  # Original allocates one extra byte: a word addition at the final byte
  # changes its low byte, and the extra high byte is discarded.
  out.append(0)
  value=adjust.var(True)
  def group(value):
   pos=adjust.var()
   while True:
    if pos>=new:raise ValueError('Adjustment bounds')
    struct.pack_into('<H',out,pos,(u16(out,pos)+value)&65535)
    delta=adjust.var()
    if not delta:break
    pos+=delta
  if value:group(value)
  while True:
   delta=adjust.var()
   if not delta:break
   value+=delta;group(value)
  if adjust.at!=len(adjust.b):raise ValueError(('Trailing adjustments',adjust.at,len(adjust.b)))
 return bytes(out[:new])

if __name__=='__main__':
 import argparse
 from pathlib import Path
 p=argparse.ArgumentParser();p.add_argument('record');p.add_argument('base');p.add_argument('output');a=p.parse_args()
 result=apply(Path(a.record).read_bytes(),Path(a.base).read_bytes() if a.base!='-' else b'')
 Path(a.output).write_bytes(result);print('decoded',len(result),'bytes; CRC32',hex(zlib.crc32(result)))
