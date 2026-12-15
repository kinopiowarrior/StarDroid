"""Join offline numeric records by literal simulation frame. Missing rows stay unpaired."""
from pathlib import Path
import csv,gzip,json,sys,collections
columns=['frame','seconds','rng']+[f'p{n}_{k}' for n in range(8)for k in ('units','mix_hash','minerals','gas','staging_plus_one')]+['script_owner','instruction','wait']
def read(file):
 rows={}
 if not file.exists():return rows
 for l in file.read_text().splitlines():
  if not l[:1].isdigit():continue
  vals=list(map(int,l.split()));assert len(vals)==len(columns)
  assert vals[0] not in rows
  rows[vals[0]]=vals
 return rows
def changes(rows,k):
 ret=[]
 for tick in sorted(rows):
  v=rows[tick][k]
  if not ret or v!=ret[-1][1]:ret.append((tick,v))
 return ret
def output(file,rows,limit):
 with gzip.open(file,'wt',newline='') as g:
  w=csv.writer(g);w.writerow(columns)
  w.writerows(rows[k]for k in sorted(rows)if k<=limit)
def compare(dst,code,pc,sd):
 common=sorted(pc.keys()&sd.keys());assert common
 assert pc[0][2]==sd[0][2],('wrong seed',code,pc[0][2],sd[0][2])
 def summary(indices):
  diffs=[f for f in common if any(pc[f][i]!=sd[f][i] for i in indices)]
  return [len(diffs),min(diffs)if diffs else None]
 group=lambda i:[i+5*p for p in range(8)]
 result=dict(code=code,seed=pc[0][2],pc_end=max(pc),sd_end=max(sd),pairs=len(common),gaps=[i for i in range(min(max(pc),max(sd))+1)if i not in common],unit_totals=summary(group(3)),composition=summary(group(4)),stocks=summary(group(5)+group(6)),stage=summary(group(7)),random=summary([2]),timer=summary([1]),thread_head=summary([43,44,45]))
 output(dst/(str(code)+'-pc.csv.gz'),pc,max(pc))
 output(dst/(str(code)+'-stardroid.csv.gz'),sd,max(sd))
 return result
