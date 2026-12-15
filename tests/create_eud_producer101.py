#!/usr/bin/env python3
"""Original compact-table scenes using one audited, pinned upstream serializer.

No eudplib package is imported, installed or built. Only the hash-checked
EUDJumpBuffer.WritePayload AST is executed, with integer pointers and a bounded
byte sink. Everything surrounding the emitted table is original CC0-1.0.
"""
from pathlib import Path
import argparse, ast, hashlib, json, struct, types
from create_eud_vm95 import base, memory, memory_condition, DEATH, TRIG, STR
from create_ums_fixtures89 import chunk, strings, condition, action, trigger, mpq

ROOT=Path(__file__).resolve().parents[1]
PIN='979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf'
SOURCE=ROOT/'tests/fixtures/eudplib101/jumptable.py'
SOURCE_SHA256='4eed43aceff08f18cfea4c136c72b5985a2c06c6133a2da8d71d41cc745a3aaa'
BUFFER_OFFSET=1024
COUNTS=(593,594,4096)

def check(value,message='producer geometry mismatch'):
    if not value: raise AssertionError(message)

def upstream_payload(nextptrs,stride):
    data=SOURCE.read_bytes();check(hashlib.sha256(data).hexdigest()==SOURCE_SHA256,'audited upstream source changed')
    tree=ast.parse(data,filename=str(SOURCE))
    cls=next(n for n in tree.body if isinstance(n,ast.ClassDef) and n.name=='EUDJumpBuffer')
    method=next(n for n in cls.body if isinstance(n,ast.FunctionDef) and n.name=='WritePayload')
    module=ast.Module(body=[method],type_ignores=[])
    env={'__builtins__':{'len':len,'enumerate':enumerate,'range':range,'max':max},
         '_LFLAGS_OFFSET':2372,'_STRIDE4_MAX':593,'ep_assert':check,'_':lambda value:value}
    exec(compile(module,str(SOURCE),'exec'),env)
    class Sink:
        def __init__(self): self.data=bytearray()
        def WriteDword(self,value):
            check(0<=value<=0xffffffff);self.data.extend(struct.pack('<I',value))
        def WriteSpace(self,count):
            check(0<=count<=1<<20);self.data.extend(bytes(count))
    sink=Sink();env['WritePayload'](types.SimpleNamespace(_stride=stride,_nextptrs=nextptrs),sink)
    out=bytes(sink.data);check(len(out)==2372+stride*len(nextptrs))
    for i,target in enumerate(nextptrs):
        check(struct.unpack_from('<I',out,stride*i)[0]==target)
        check(struct.unpack_from('<I',out,stride*i+2372)[0]==8)
    return out

def scenario(count):
    check(count in COUNTS);stride=4 if count<=593 else 8
    sec=base('EUD producer table '+str(count))
    sec['STR ']=strings(['EUD producer table '+str(count),
        'Original CC0 test scene. Every pass dispatches '+str(count)+' compact jump entries. '
        'Minerals count completed passes; gas counts branch B. Upstream eudplib table serializer: MIT.'])
    nodes=[TRIG+2408*i for i in range(6)]
    setup,dispatch,branch_a,branch_b,finish_check,done=nodes
    table=STR+BUFFER_OFFSET;first=table-4
    counter=lambda unit:DEATH+48*unit
    branch=lambda i:((i*17+i//7)%5)<2
    targets=[branch_b if branch(i) else branch_a for i in range(count)]
    payload=upstream_payload(targets,stride)
    sec['STR ']+=bytes(BUFFER_OFFSET-len(sec['STR ']))+payload
    always=[condition(22)]
    def preserved(actions):return trigger(always,actions+[action(3)])
    records=[trigger(always,[action(26,group=0,value=0,modifier=7),action(26,group=0,unit=1,value=0,modifier=7),memory(dispatch+4,first),memory(branch_a+4,finish_check),
        memory(branch_b+4,finish_check),memory(finish_check+4,dispatch),memory(done+4,(~0x51a284)&0xffffffff)]),
        preserved([]),
        preserved([memory(counter(102),1,8),memory(counter(101),1,8),memory(dispatch+4,stride,8)]),
        preserved([memory(counter(103),1,8),memory(counter(101),1,8),memory(dispatch+4,stride,8),action(26,group=0,unit=1,value=1,modifier=8)]),
        trigger([memory_condition(counter(101),count)],[memory(dispatch+4,done),action(3)]),
        preserved([memory(counter(100),1,8),memory(counter(101),0),memory(dispatch+4,first),
                   memory(table,branch_a),action(26,group=0,value=1,modifier=8)])]
    sec['TRIG']=b''.join(records)
    return b''.join(chunk(k,v)for k,v in sec.items()),dict(entries=count,stride=stride,
        tableOffset=BUFFER_OFFSET,bufferBytes=len(payload),branchBFirstPass=sum(branch(i)for i in range(count)),
        mutatedFirstEntryFromBToA=branch(0),upstreamCommit=PIN,upstreamSerializerSha256=SOURCE_SHA256)

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,default=ROOT/'build-native/eud-producer101/fixtures');a=p.parse_args()
    a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for count in COUNTS:
        chk,info=scenario(count);archive=mpq(chk);name='eud101-producer-'+str(count)
        (a.output_dir/(name+'.chk')).write_bytes(chk);(a.output_dir/(name+'.scx')).write_bytes(archive)
        rows.append(dict(info,file=name+'.scx',sha256=hashlib.sha256(archive).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0 scene; MIT serializer',original=True))
    # A deliberately invalid stride-4 allocation must be rejected by upstream.
    rejected=False
    try:upstream_payload([TRIG]*594,4)
    except AssertionError:rejected=True
    check(rejected,'upstream accepted colliding 594-entry stride-4 buffer')
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n');print(json.dumps(rows))
if __name__=='__main__':main()
