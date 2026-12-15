#!/usr/bin/env python3
"""Emit Java preview recipes from generate_terrain110 output; no source pixels."""
from pathlib import Path
import json,base64,struct
import argparse
p=argparse.ArgumentParser();p.add_argument('--recipes',type=Path,required=True);p.add_argument('--official',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
data=json.loads(a.recipes.read_text());official=a.official;files={p.name.lower():p for p in official.iterdir()};names=['badlands','platform','install','ashworld','jungle','desert','ice','twilight']
s=['package org.openbw.androidtest;','import android.util.Base64;','/** Generated classic-pixel preview recipes. No pixels or game archives. */','final class NativeTerrain110 {',' private static final int[] CLASSIC={'+','.join(str(d['classic_groups']) for d in data)+'};']
for k,j in [('CV5','cv5_hash'),('VF4','vf4_hash'),('VX4','vx4_hash'),('VR4','vr4_hash')]:s.append(' private static final long[] '+k+'={'+','.join('0x%016xL'%d[j] for d in data)+'};')
s+=[' private static final byte[][] CACHE=new byte[8][];',' private static String encoded(int era) { switch(era) {']
for d,n in zip(data,names):
 old=base64.b64decode(d['data']);raw=bytearray();cv=files[n+'.cv5'].read_bytes()
 for p in range(0,len(old),34):
  g=struct.unpack_from('<H',old,p)[0];mask=sum((int(struct.unpack_from('<H',cv,g*52+20+j*2)[0]!=0)<<j) for j in range(16));raw.extend(old[p:p+2]);raw.extend(struct.pack('<H',mask));raw.extend(old[p+2:p+34])
 enc=base64.b64encode(raw).decode();chunks=[enc[p:p+24000] for p in range(0,len(enc),24000)] or [''];s.append(' case '+str(d['era'])+': return new StringBuilder()'+''.join('.append("'+x+'")' for x in chunks)+'.toString();')
s+=[' default:return "";}}',' private static byte[] data(int era){if(CACHE[era]==null)CACHE[era]=Base64.decode(encoded(era),Base64.DEFAULT);return CACHE[era];}',' private static int u16(byte[] b,int p){return (b[p]&255)|((b[p+1]&255)<<8);}',' private static long hash(byte[] b){long h=0xcbf29ce484222325L;for(byte v:b)h=(h^(v&255))*0x100000001b3L;return h;}',' static boolean modern(int era,byte[] mtxm,int cells){byte[] d=data(era);for(int p=0;p<cells*2;p+=2){int raw=u16(mtxm,p)&32767,g=raw>>4;if(g<CLASSIC[era])continue;if(era==7&&(raw==29687||raw==30145||raw==30388||raw==30883||raw==31122))continue;int lo=0,hi=d.length/36;while(lo<hi){int m=(lo+hi)/2;if(u16(d,m*36)<g)lo=m+1;else hi=m;}if(lo<d.length/36&&u16(d,lo*36)==g&&(u16(d,lo*36+2)&(1<<(raw&15)))!=0)return true;}return false;}',' static boolean apply(int era,byte[] cv,byte[] vf,byte[] vx,byte[] vr,byte[] wpe,int[] palette){if(hash(cv)!=CV5[era]||hash(vf)!=VF4[era]||hash(vx)!=VX4[era]||hash(vr)!=VR4[era])return false;byte[] d=data(era);for(int p=0;p<d.length;p+=36){int group=u16(d,p);for(int j=0;j<16;j++){int mini=u16(d,p+4+j*2)/2,pixel=vr[mini*64+55]&255;palette[group*16+j]=0xff000000|((wpe[pixel*4]&255)<<16)|((wpe[pixel*4+1]&255)<<8)|(wpe[pixel*4+2]&255);}}return true;}','}']
a.output.write_text('\n'.join(s)+'\n')