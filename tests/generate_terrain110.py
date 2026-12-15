#!/usr/bin/env python3
"""Generate functional terrain deltas and caller-owned classic-art recipes.
Requires caller-owned classic tilesets, exact official modern CV5/VF4 and
modern artwork references. No source pixels are emitted. See TERRAIN110.md.
"""
import argparse,base64,hashlib,json,struct
from pathlib import Path
import numpy as np
from scipy.spatial import cKDTree
p=argparse.ArgumentParser();p.add_argument('--classic',type=Path,required=True);p.add_argument('--official',type=Path,required=True);p.add_argument('--art',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
NAMES=['badlands','platform','install','ashworld','jungle','desert','ice','twilight']
O={f.name.lower():f for f in a.official.iterdir()};a.output.mkdir(parents=True,exist_ok=True)
def fnv(b):
 h=14695981039346656037
 for v in b:h=((h^v)*1099511628211)&((1<<64)-1)
 return h
def sha(b):return hashlib.sha256(b).hexdigest()
head=['#ifndef BWGAME_TERRAIN_COMPAT110_H','#define BWGAME_TERRAIN_COMPAT110_H','// Generated functional geometry and caller-owned classic minitile indices. No pixels.','// Source/provenance: docs/TERRAIN110.md and tests/generate_terrain110.py.','namespace bwgame { namespace terrain_compat110 {','struct group { uint16_t index, flags; std::array<uint16_t,16> megatiles; };','struct megatile { std::array<uint16_t,16> flags, images; };','struct definition { size_t classic_groups, modern_groups, classic_megatiles; uint64_t cv5_hash, vf4_hash, vx4_hash, vr4_hash; const group* groups; size_t group_count; const megatile* megatiles; size_t megatile_count; };']
defs=[];receipt=[];preview=[]
for era,n in enumerate(NAMES):
 c={e:(a.classic/f'{n}.{e}').read_bytes() for e in ['cv5','vf4','vx4','vr4','wpe']};m={e:O[f'{n}.{e}'].read_bytes() for e in ['cv5','vf4']};art={e:(a.art/f'{n}.{e}').read_bytes() for e in ['cv5','vx4ex','vr4','wpe']}
 assert m['cv5']==art['cv5'];assert m['vf4'][:len(c['vf4'])]==c['vf4'];assert art['wpe']==c['wpe'];cg=len(c['cv5'])//52;cm=len(c['vf4'])//32;mm=len(m['vf4'])//32
 groups=[]
 for g in range(len(m['cv5'])//52):
  z=m['cv5'][g*52:(g+1)*52];old=c['cv5'][g*52:(g+1)*52]
  if old and old[2:4]==z[2:4] and old[20:]==z[20:]:continue
  assert not old or not any(old[20:]),'Previously populated classic group changed'
  groups.append((g,struct.unpack_from('<H',z,2)[0],struct.unpack_from('<16H',z,20)))
 new=range(cm,mm);vx=np.frombuffer(art['vx4ex'],dtype='<u4').reshape(-1,16);modernmini=np.frombuffer(art['vr4'],dtype=np.uint8).reshape(-1,8,8);classicmini=np.frombuffer(c['vr4'],dtype=np.uint8).reshape(-1,8,8)
 needed=sorted(set(int(x)>>1 for x in vx[cm:mm].reshape(-1)));recipes={};exact={}
 for i,t in enumerate(classicmini):exact.setdefault(t.tobytes(),i*2);exact.setdefault(t[:,::-1].tobytes(),i*2+1)
 missing=[]
 for i in needed:
  k=modernmini[i].tobytes()
  if k in exact:recipes[i]=exact[k]
  else:missing.append(i)
 if missing:
  # Restrict nearest-neighbour candidates using four 4x4 RGB block means,
  # then pick the smallest full 8x8 RGB squared error among 64 candidates.
  palette=np.frombuffer(c['wpe'],dtype=np.uint8).reshape(-1,4)[:,:3].astype(np.float32)
  rgb=palette[classicmini];allrgb=np.stack([rgb,rgb[:,:,::-1,:]],axis=1).reshape(-1,8,8,3)
  feature=lambda q:q.reshape(-1,2,4,2,4,3).mean(axis=(2,4)).reshape(-1,12)
  tree=cKDTree(feature(allrgb));rgbm=palette[modernmini[missing]];choice=[]
  for off in range(0,len(missing),256):
   block=rgbm[off:off+256];_,idx=tree.query(feature(block),k=64,workers=2);err=((allrgb[idx]-block[:,None,:,:,:])**2).sum(axis=(2,3,4));choice.extend(idx[np.arange(len(block)),err.argmin(axis=1)].tolist())
  for i,j in zip(missing,choice):recipes[i]=j
 images=[]
 for g in new:images.append(tuple(recipes[int(v)>>1]^(int(v)&1) for v in vx[g]))
 print(n,'groups',len(groups),'newmegas',len(images),'approximate minis',len(missing),flush=True)
 head.append(f'static const group groups_{era}[] = {{')
 for g,f,idx in groups:head.append('{%d,%d,{{%s}}},'%(g,f,','.join(map(str,idx))))
 if not groups:head.append('{0,0,{{0}}},')
 head.append('};');head.append(f'static const megatile megatiles_{era}[] = {{')
 for g,im in zip(new,images):head.append('{{{%s}},{{%s}}},'%(','.join(map(str,struct.unpack_from('<16H',m['vf4'],g*32))),','.join(map(str,im))))
 if not images:head.append('{{{0}},{{0}}},')
 head.append('};');defs.append('{%d,%d,%d,UINT64_C(0x%016x),UINT64_C(0x%016x),UINT64_C(0x%016x),UINT64_C(0x%016x),groups_%d,%d,megatiles_%d,%d}'%(cg,len(m['cv5'])//52,cm,fnv(c['cv5']),fnv(c['vf4']),fnv(c['vx4']),fnv(c['vr4']),era,len(groups),era,len(images)))
 previewdata=bytearray()
 for g,f,ids in groups:
  first=[]
  for mi in ids:
   if mi<cm:mini=struct.unpack_from('<H',c['vx4'],mi*32)[0]
   else:mini=images[mi-cm][0]
   first.append(mini)
  previewdata.extend(struct.pack('<H16H',g,*first))
 preview.append({'era':era,'classic_groups':cg,'modern_groups':len(m['cv5'])//52,'cv5_hash':fnv(c['cv5']),'vf4_hash':fnv(c['vf4']),'vx4_hash':fnv(c['vx4']),'vr4_hash':fnv(c['vr4']),'data':base64.b64encode(previewdata).decode()})
 receipt.append({'tileset':n,'classicGroups':cg,'modernGroups':len(m['cv5'])//52,'changedGroups':len(groups),'addedMegatiles':len(images),'exactMinitileRecipes':len(needed)-len(missing),'approximateMinitileRecipes':len(missing),'classic':{e:sha(b) for e,b in c.items()},'modern':{e:sha(b) for e,b in m.items()},'art':{e:sha(b) for e,b in art.items()}})
head.extend(['static const std::array<definition,8> definitions = {{',',\n'.join(defs),'}};','inline const group* find(const definition& d, size_t group_index) {',' size_t lo=0,hi=d.group_count; while(lo<hi){size_t mid=(lo+hi)/2; if(d.groups[mid].index<group_index)lo=mid+1;else hi=mid;}',' return lo<d.group_count&&d.groups[lo].index==group_index?d.groups+lo:nullptr;','}','inline bool positive_new_tile(const definition& d,uint16_t raw) {',' size_t group_index=(raw>>4)&0x7ff; if(group_index<d.classic_groups)return false;',' const auto* g=find(d,group_index);return g&&g->megatiles[raw&15]!=0;','}','} }','#endif'])
(a.output/'terrain_compat110.h').write_text('\n'.join(head)+'\n');(a.output/'terrain110-generation.json').write_text(json.dumps({'tilesets':receipt},indent=2)+'\n');(a.output/'terrain110-preview.json').write_text(json.dumps(preview)+'\n')
