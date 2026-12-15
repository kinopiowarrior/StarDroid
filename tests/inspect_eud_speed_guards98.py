#!/usr/bin/env python3
"""Verify authored speed-guard branches, native traces, and static retail bytes.

This is a diagnostic assertion, not a map-playability test. Original archives,
extracted CHKs, caller-owned retail EXE, and trace_eud_speed_guards98.py output
are required. The Windows executable is treated as bytes and never launched.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct

BASE, DEATHS = 0x191943C8, 0x58A364
PAIRS = ((1000,1000), (1042,1190), (1302,1488), (1488,1701),
         (1736,1984), (2083,2381), (2604,2976))
RATES = (24,20,16,14,12,10,8)
CASES = (
    ('God Tower Defense.scx', 0x19B78E88, 0x19C07590, 0x19D861D0, 3),
    ('갓타워디펜스5V0.10.scx', 0x19B210E8, 0x197D2958, 0x19AC8D4C, 3),
    ('gbgt7z7p-Personal Wall Defense VT5.scx', 0x193C84D8, 0x19251478, 0x19421600, 4),
)
EXPECTED_EXE = 'ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
SPEED_SOURCE = dict(
    url='https://github.com/Nyxilian/epScript/blob/b8255ac6e9079df431cae812b3d85ce8d8422871/VultureC%20Bullet/BulidData_VultureC/eudplibData/TriggerEditor/__epspy__/functions.py',
    gitBlobSha='c9196b8bc53a95575359c8e0cce21b3d0f6aee6a', function='SpeedBan',
    limitation='Independent primary consumer with identical seven-pair signature; not asserted to be these maps original source.')


def need(value, why):
    if not value:
        raise ValueError(why)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def hx(value):
    return f'0x{value:08X}'


def strings(path):
    data, pos, result = path.read_bytes(), 0, None
    while pos + 8 <= len(data):
        tag, size = struct.unpack_from('<4sI', data, pos)
        pos += 8
        if size > len(data) - pos:
            break  # Only complete, bounded STR/STRx sections are inspected.
        if tag in (b'STR ', b'STRx'):
            result = data[pos:pos + size]
        pos += size
    need(result is not None, 'Missing bounded STR section')
    return result


def node(data, address):
    at = address - BASE
    need(0 <= at <= len(data) - 392, 'Node witness outside payload')
    c = struct.unpack_from('<3IH4BH', data, at + 8)
    a = struct.unpack_from('<6IH4BH', data, at + 328)
    return dict(address=address, next=struct.unpack_from('<I',data,at+4)[0],
                condition=dict(type=c[5], comparison=c[4], amount=c[2],
                               address=(DEATHS + c[1]*4 + c[3]*48)&0xffffffff),
                action=dict(type=a[7], operation=a[8], value=a[5],
                            target=(DEATHS + a[4]*4 + a[6]*48)&0xffffffff))


def branch(data, address):
    n = node(data,address)
    need(n['action']['type']==45 and n['action']['operation']==7 and
         n['action']['target']==address+4, 'Conditional next-pointer branch differs')
    reset = node(data,n['action']['value'])
    need(reset['action']['type']==45 and reset['action']['target']==address+4 and
         reset['action']['value']==n['next'], 'Branch reset differs')
    return n,reset['next']


def read_word(data,address):
    at=address-BASE
    need(0<=at<=len(data)-4,'Word outside STR payload')
    return struct.unpack_from('<I',data,at)[0]


TRACE = re.compile(r'^TRACE98 (\d+) ([0-9a-f]+) cp ([0-9a-f]+) flags ([0-9a-f]+) pass (-?\d+) read ([0-9a-f]+) value ([0-9a-f]+) amount ([0-9a-f]+) mask ([0-9a-f]+) cmp (\d+)$')


def inspect_case(index,case,args):
    filename,first,loop,null,limit=case
    archive=args.maps/filename
    chk=args.chks/(filename+'.chk')
    live_path=args.traces/f'map{index}-strings.bin'
    original,live=strings(chk),live_path.read_bytes()
    logpath=args.traces/f'map{index}.trace.log'
    log=logpath.read_text()
    rows=[]
    for line in log.splitlines():
        m=TRACE.fullmatch(line)
        if m:
            fields=m.groups()
            rows.append(dict(sequence=int(fields[0]),trigger=int(fields[1],16),cp=int(fields[2],16),
                             passed=int(fields[4]),read=int(fields[5],16),value=int(fields[6],16),
                             amount=int(fields[7],16),mask=int(fields[8],16),comparison=int(fields[9])))
    need(rows,'Missing evaluated-condition trace')
    need('WATCH98 ' not in log,'Literal-null condition was written at runtime')
    null_node,defeat=branch(original,null)
    need(node(original,defeat)['action']['type']==2,'Null true branch is not authored Defeat')
    continuation=null_node['next']
    need(node(original,defeat)['next']==continuation,'Defeat continuation differs')
    condition_bytes=bytes.fromhex('0000000027d7e9ff0000000000000a0f00000000')
    at=null-BASE+8
    need(original[at:at+20]==live[at:at+20]==condition_bytes,'Literal-null condition changed')
    need(original.count(condition_bytes)==1,'Original literal-null condition is not unique')
    comparisons=[]
    var_a,var_b=None,None
    current=first
    for expected_a,expected_b in PAIRS:
        n,next_true=branch(original,current)
        second,accepted=branch(original,next_true)
        ca,cb=n['condition'],second['condition']
        need(ca['type']==cb['type']==15 and ca['comparison']==cb['comparison']==10,'Expected exact EUD comparisons')
        need((ca['amount'],cb['amount'])==(expected_a,expected_b),'Accepted pair differs')
        need(accepted==continuation,'Accepted pair does not skip rejection branch')
        if var_a is None:
            var_a,var_b=ca['address'],cb['address']
        need((ca['address'],cb['address'])==(var_a,var_b),'Compared variables changed')
        observed=[r for r in rows if r['trigger']==current]
        need(len(observed)==1,'First-value comparison missing or repeated in final trace')
        observed=observed[0]
        need(observed['read']==var_a and observed['value']==4 and observed['amount']==expected_a and
             observed['comparison']==10 and observed['passed']==0,'Actual rejection predicate differs')
        comparisons.append(dict(first=hx(current),second=hx(second['address']),
                                expected=[expected_a,expected_b],observedFirst=4,passed=False,
                                traceSequence=observed['sequence']))
        current=n['next']
    need(read_word(live,var_a)==read_word(live,var_b)==4,'Final source variables differ')
    reject=node(original,current)
    loop_node=node(live,loop)
    need(reject['action']['type']==45 and reject['action']['value']==0,'Rejection loop initializer differs')
    variable=reject['action']['target']
    need(loop_node['next']==null and loop_node['condition']==dict(type=15,comparison=1,amount=limit,address=variable),'Rejection loop differs')
    need(read_word(live,variable)==limit+1,'Rejection loop did not finish')
    reads={}
    for address in (0x51CE84,0x51CE88):
        found=[r for r in rows if r['read']==address and r['passed']!=-1]
        need(found and all(r['value']==4 for r in found),'Actual timing field was not four')
        reads[hx(address)]=dict(observedValue=4,conditionReadCount=len(found),firstSequence=found[0]['sequence'])
    fault=[r for r in rows if r['trigger']==null]
    need(len(fault)==1 and fault[0]['read']==0 and fault[0]['passed']==-1,'Expected address-zero fault not observed')
    displays=[]
    for line in log.splitlines():
        match=re.fullmatch(r'DISPLAY98 at ([0-9a-f]+) cp ([0-9a-f]+) index (\d+) hex ([0-9a-f]+)',line)
        if not match:
            continue
        payload=bytes.fromhex(match[4])
        try: text=payload.decode('utf-8');encoding='utf-8'
        except UnicodeDecodeError: text=payload.decode('cp949');encoding='cp949'
        displays.append(dict(trigger=hx(int(match[1],16)),player=int(match[2],16),
                             stringIndex=int(match[3]),encoding=encoding,text=text))
    need(displays,'Rejection DisplayText was not observed')
    if index != 0:
        need(any('배속' in d['text'] for d in displays),'Accelerated-speed rejection text missing')
    else:
        string9=struct.unpack_from('<I',original,9*4)[0]
        need(original[string9:string9+3]==b'\x13\x1e\0' and all(d['text']=='\x13\x1e' for d in displays),
             'God4 original control-only rejection string differs')
    return dict(filename=filename,mapSha256=sha(archive.read_bytes()),chkSha256=sha(chk.read_bytes()),
                liveStringsSha256=sha(live),traceSha256=sha(logpath.read_bytes()),
                observedTimingReads=reads,acceptedPairs=comparisons,
                copiedVariables=[hx(var_a),hx(var_b)],copiedValues=[4,4],
                rejectionLoop=dict(initializer=hx(current),condition=hx(loop),counter=hx(variable),
                                   limit=limit,observedFinalValue=limit+1),
                rejectionDisplays=displays,literalNull=dict(trigger=hx(null),conditionHex=condition_bytes.hex(),
                   originalAndLiveIdentical=True,watchedRuntimeWrites=0,readSucceeded=False,
                   trueBranchDefeat=hx(defeat),acceptedContinuation=hx(continuation)),
                classification='Authored accelerated-speed rejection: timing ABI pair4/4 is outside all seven accepted pairs.',
                mapCompatibilityPassed=False)


def inspect_retail(path):
    data=path.read_bytes()
    need(sha(data)==EXPECTED_EXE,'Retail executable differs from inspected1.16.1')
    pe=struct.unpack_from('<I',data,0x3c)[0];opt=pe+24
    need(data[pe:pe+4]==b'PE\0\0','Invalid PE')
    base=struct.unpack_from('<I',data,opt+28)[0]
    section_start=opt+struct.unpack_from('<H',data,pe+20)[0]
    sections=[]
    for i in range(struct.unpack_from('<H',data,pe+6)[0]):
        _,rva,size,raw=struct.unpack_from('<4I',data,section_start+40*i+8)
        sections.append((rva,size,raw))
    def read(address,size):
        offset=address-base
        for begin,count,raw in sections:
            if begin<=offset and offset+size<=begin+count:
                return data[raw+offset-begin:raw+offset-begin+size]
        raise ValueError('Unbacked PE witness')
    expected=bytes.fromhex('83e90484db741c8bb9f42451000faffe33d2b8e8030000f7f785c089818cce5100750ac7818cce51000100000083f9e475ce')
    need(read(0x4D9327,len(expected))==expected,'Retail divide/store loop changed')
    intervals=struct.unpack('<7I',read(0x5124D8,28))
    need(intervals==(167,111,83,67,56,48,42),'Retail speed intervals changed')
    inferred=[(max(1000,round(1000000/(48*r))),max(1000,round(1000000/(42*r)))) for r in RATES]
    need(tuple(inferred)==PAIRS,'Consumer signature no longer matches inferred scaled formula')
    return dict(executableSha256=sha(data),executed=False,loopAddress=hx(0x4D9327),loopBytes=expected.hex(),
                frameIntervalsMs=list(intervals),retailArithmetic='max(1, floor(1000 / (frame_ms * provider_turn_rate))) in multiplayer; one in solo.',
                retailUnits='Integer simulation frames per provider turn, not milli-frames.',
                consumerPairInference=dict(rates=list(RATES),pairs=[list(p) for p in PAIRS],
                    formula='max(1000, round(1000000 / (frame_ms * turn_rate))) for48ms/42ms',
                    scope='Numerical inference from pinned primary consumer code; modern retail implementation was not inspected.'))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--maps',type=Path,required=True)
    parser.add_argument('--chks',type=Path,required=True)
    parser.add_argument('--traces',type=Path,required=True)
    parser.add_argument('--exe',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    build=json.loads((args.traces/'trace-build.json').read_text())
    manifest=json.loads(Path(__file__).with_name('eud_maps97_sources.json').read_text())
    expected_maps={m['filename']:m['sha256'] for m in manifest}
    for filename, *_ in CASES:
        need(sha((args.maps/filename).read_bytes())==expected_maps[filename],'Original map archive hash differs')
    results=[inspect_case(i,c,args) for i,c in enumerate(CASES)]
    for expected,actual in zip(results,build['maps']):
        need(expected['mapSha256']==actual['mapSha256'] and expected['traceSha256']==actual['logSha256'] and actual['exitCode']==1,'Trace build provenance differs')
    report=dict(analysisVerified=True,mapCompatibilityPassed=False,productionTimingChanged=False,
                diagnosticScriptSha256=sha(Path(__file__).read_bytes()),
                traceBuildReceiptSha256=sha((args.traces/'trace-build.json').read_bytes()),
                traceBinarySha256=build['binarySha256'],retail=inspect_retail(args.exe),
                primaryConsumer=SPEED_SOURCE,cases=results,
                conclusion='Known modern-consumer/native timing ABI mismatch, not unexplained null state. A coherent timing profile needs separate version and transport design; no null-memory fabrication, Defeat suppression, or per-map exception.')
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps(dict(analysisVerified=True,mapCompatibilityPassed=False,cases=len(results))))


if __name__=='__main__':
    main()
