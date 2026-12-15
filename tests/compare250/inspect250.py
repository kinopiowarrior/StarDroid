"""Retain the original raw differences and check the membership of each image.
Path comparisons include the exact short waypoints and retained region list.
"""
from collections import Counter
from hashlib import sha256
import struct

class Observer:
    def __init__(self, pc):
        self.pc=pc
        self.mainMismatch=0
        self.detached=0
        self.primaryLive=0
        self.selected=0
        self.frames=0
        self.npaths=0
        self.hashes=[sha256(),sha256()]
        self.diff=Counter()
        self.first={}
        self.host=sha256()

    def read(self,rows,tick,j,right):
        line=next(rows)
        if line.startswith('P '):
            self.path(tick,j,line.split()[1],right)
            line=next(rows)
        self.host.update(line.encode())
        return line

    def images(self,tick,j,parts,sprites,left,right):
        self.frames+=1
        if [p[-1]for p in parts]!=[p[-1]for p in sprites]:
            self.selected+=1
        if not any(left[12:16]) or not any(right[12:16]):return
        if left[104:114]==right[104:114] and left[124:132]==right[124:132]:return
        self.mainMismatch+=1
        if not any(p[-1]for p in sprites) and not any(p[-1]for p in parts):
            self.detached+=1
        else:self.primaryLive+=1

    def path(self,tick,j,text,right):
        self.npaths+=1
        ptr=struct.unpack_from('<I',right,256)[0] if any(right[12:16]) else 0
        a=bytes.fromhex(text) if text!='-' else b''
        b=b''
        if ptr:
            p=bytes(self.pc.uc.mem_read(ptr,128))
            count=4*p[30]+2*p[28]
            if count>96:raise ValueError(('Invalid path length',tick,j,p[:32].hex()))
            b=p[:16]+p[24:26]+p[27:32]+p[32:32+count]
        for h,r in zip(self.hashes,(a,b)):
            h.update(bytes([len(r)])+r)
        if a==b:return
        if not a or not b:changed=['allocated']
        else:
            changed=[k for k,i,w in [('start',0,4),('next',4,4),('goal',8,4),('creation',12,4),
                ('flags',16,1),('delay',17,1),('total',18,1),('retained',19,1),('regionIndex',20,1),
                ('waypoints',21,1),('pointIndex',22,1)] if a[i:i+w]!=b[i:i+w]]
            if a[23:23+4*a[21]]!=b[23:23+4*b[21]]:changed.append('points')
            if a[23+4*a[21]:]!=b[23+4*b[21]:]:changed.append('regions')
        for k in changed:
            self.diff[k]+=1
            if k not in self.first:self.first[k]=[tick,j,a.hex(),b.hex()]

    def result(self):
        return dict(actors=self.frames,hostRows=self.host.hexdigest(),role=self.selected,
            rawPrimary=self.mainMismatch,offList=self.detached,livePrimary=self.primaryLive,
            pathChecks=self.npaths,paths=[h.hexdigest() for h in self.hashes],
            pathCounts=self.diff,pathFirst=self.first)
