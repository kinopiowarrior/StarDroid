#!/usr/bin/env python3
"""Inventory the unchanged EUD regression archives without claiming playability.

The TRIG inventory follows the loader's bounded signed-CHK traversal and stops
at zero condition/action opcodes. STR pattern matches are deliberately labelled
heuristic: compiled payloads relocate and rewrite records, so those addresses
are not an executable program or a complete runtime address-use list.
"""
from pathlib import Path
import argparse, collections, datetime, hashlib, json, struct, subprocess
from scan_ums_corpus90 import sections

ROOT = Path(__file__).resolve().parents[1]
IDS = ['G4Dqc2dr', 'r3h3hgy5', 'xk9hpy5k', 'dDzjhH8B', '97RxyDYs']
ENDWAR = dict(id='EndWar2014', filename='EndWar2014.scx',
    sha256='b25cf1a35426362fd84d3a59b55c889e4be744c7ffb57b473a003e3580b0d71b',
    sourceUrl='https://github.com/charleschwang/SC-UMS-Maps/blob/00baf1dfb2064e60ab527d3aa8177d077283b2dc/Co-op%20Missions/EndWar2014.scx')

def sha(data): return hashlib.sha256(data).hexdigest()
def u16(b, p): return struct.unpack_from('<H', b, p)[0]
def u32(b, p): return struct.unpack_from('<I', b, p)[0]
def address(player, unit): return (0x58a364 + 4*player + 48*unit) & 0xffffffff
def extended(player, unit, mask): return player > 26 or unit == 228 or unit > 232 or mask
def hx(n): return '0x%08X' % n

def label(addr):
    if addr == 0x5993d4: return 'String table pointer'
    if addr == 0x6509b0: return 'Current Player trigger register'
    if addr == 0x628448: return 'Local camera X'
    if addr == 0x628470: return 'Local camera Y'
    if 0x596a18 <= addr < 0x596b18: return 'Local virtual-key bytes'
    if 0x58a364 <= addr < 0x58ce24: return 'Unit death counters'
    if 0x58dc60 <= addr < 0x58f04c: return 'Location table / bootstrap workspace'
    if 0x59cca8 <= addr < 0x6283e8: return 'Classic CUnit table (may be executable-data exploit)'
    if 0x51a280 <= addr < 0x51a310: return 'Per-player trigger list pointers'
    return 'Requires runtime mapping / relocation analysis'

def key_bytes(addr, value):
    if not 0x596a18 <= addr < 0x596b18: return []
    return [dict(virtualKey=hx(addr - 0x596a18 + n), value=(value >> (8*n)) & 255)
            for n in range(4) if (value >> (8*n)) & 255]

def inventory(chk):
    sec=sections(chk); operations=[]; cp=[]; conditions=collections.Counter(); actions=collections.Counter()
    triggers=active=0; ignored_disabled=ignored_unowned=0; unknown=collections.Counter()
    for block in sec['TRIG']:
        for offset in range(0,len(block)-2399,2400):
            t=block[offset:offset+2400]; index=triggers; triggers+=1
            if u32(t,2368)&8: ignored_disabled+=1; continue
            if not any(t[2372:2399]): ignored_unowned+=1; continue
            active+=1
            for slot in range(16):
                c=t[20*slot:20*slot+20]; kind=c[15]
                if not kind: break
                if c[17]&2: continue
                conditions[kind]+=1
                if kind>23: unknown[kind]+=1
                if kind != 15: continue
                player,unit,mask=u32(c,4),u16(c,12),u16(c,18)==0x4353
                if player==13: cp.append(dict(trigger=index,slot=slot,kind='condition',unit=unit))
                if extended(player,unit,mask):
                    addr=address(player,unit)
                    operations.append(dict(kind='read',trigger=index,slot=slot,address=hx(addr),
                        player=player,unit=unit,comparison=c[14],value=u32(c,8),
                        mask=hx(u32(c,0)) if mask else None, label=label(addr),
                        keyBytes=key_bytes(addr,u32(c,8))))
            for slot in range(64):
                a=t[320+32*slot:352+32*slot]; kind=a[26]
                if a[28]&2: continue
                if not kind: break
                actions[kind]+=1
                if kind != 45: continue
                player,unit,mask=u32(a,16),u16(a,24),u16(a,30)==0x4353
                if player==13: cp.append(dict(trigger=index,slot=slot,kind='action',unit=unit))
                if extended(player,unit,mask):
                    addr=address(player,unit)
                    operations.append(dict(kind='write',trigger=index,slot=slot,address=hx(addr),
                        player=player,unit=unit,modifier=a[27],value=u32(a,20),
                        mask=hx(u32(a,0)) if mask else None,label=label(addr)))
    grouped={}
    for op in operations:
        key=(op['kind'],op['address']); item=grouped.setdefault(key,dict(kind=op['kind'],address=op['address'],
            label=op['label'],count=0,maskedCount=0,samples=[]))
        item['count']+=1; item['maskedCount']+=op['mask'] is not None
        if len(item['samples'])<3:item['samples'].append({k:v for k,v in op.items()if k not in('kind','address','label')})
    owners=collections.Counter();owner_patterns=collections.Counter()
    for block in sec['UNIT']:
        for off in range(0,len(block)-35,36):
            if block[off+16]>=12:
                owners[(block[off+16],u16(block,off+8))]+=1
                owner_patterns[(block[off+16],u16(block,off+8),u16(block,off+12),u16(block,off+14),block[off+17],u16(block,off+26))]+=1
    payload=[]
    for section in ('STR ','STRx'):
        for block in sec[section]:
            # Exact opcode/flag/unused-field signatures, still only candidates.
            wr=collections.Counter(); rd=collections.Counter()
            for off in range(0,len(block)-31,4):
                if block[off+26]==45 and block[off+27] in (7,8,9) and block[off+28] in (0,4,16,20) and block[off+29]==0 and (block[off:off+16]==bytes(16) or block[off+30:off+32]==b'SC'):
                    p,u,m=u32(block,off+16),u16(block,off+24),block[off+30:off+32]==b'SC'
                    if extended(p,u,m):wr[address(p,u)]+=1
                if block[off+15]==15 and block[off+14] in (0,1,10) and block[off+16]==0 and block[off+17] in (0,16) and block[off+18:off+20] in (b'\0\0',b'SC'):
                    p,u,m=u32(block,off+4),u16(block,off+12),block[off+18:off+20]==b'SC'
                    if extended(p,u,m):rd[address(p,u)]+=1
            payload.append(dict(section=section,bytes=len(block),sha256=sha(block),
                heuristicReadCandidates=sum(rd.values()),heuristicWriteCandidates=sum(wr.values()),
                distinctReadAddresses=len(rd),distinctWriteAddresses=len(wr),
                mostFrequentReadCandidates=[dict(address=hx(a),count=n,label=label(a))for a,n in rd.most_common(12)],
                mostFrequentWriteCandidates=[dict(address=hx(a),count=n,label=label(a))for a,n in wr.most_common(12)]))
    return dict(triggerCount=triggers,activeTriggerCount=active,disabledTriggers=ignored_disabled,
        unownedTriggers=ignored_unowned,conditionTypes=dict(sorted(conditions.items())),
        actionTypes=dict(sorted(actions.items())),unknownConditionTypes=dict(sorted(unknown.items())),
        readOperations=sum(x['kind']=='read'for x in operations),writeOperations=sum(x['kind']=='write'for x in operations),
        memoryOperations=sorted(grouped.values(),key=lambda x:(x['kind'],x['address'])),
        currentPlayerDeathOperations=len(cp),currentPlayerExamples=cp[:6],
        extendedOwners=[dict(owner=o,unitType=u,count=n)for(o,u),n in sorted(owners.items())],
        extendedOwnerPatterns=[dict(owner=o,unitType=u,validFlags=vf,validProperties=vp,hpPercent=hp,stateFlags=sf,count=n)
            for(o,u,vf,vp,hp,sf),n in sorted(owner_patterns.items())],
        stringPayloadInventory=payload)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--corpus-dir',type=Path,required=True,help='Directory containing the40pinnedmaparchives')
    p.add_argument('--endwar',type=Path,help='Optional original pinned EndWar2014 archive')
    p.add_argument('--extractor',type=Path)
    p.add_argument('--work-dir',type=Path,default=ROOT/'build-native/eud95-audit')
    p.add_argument('--output',type=Path,default=ROOT/'validation/eud-corpus-audit95.json')
    a=p.parse_args();a.work_dir.mkdir(parents=True,exist_ok=True)
    extractor=a.extractor or a.work_dir/'extract-map'
    if not extractor.exists():subprocess.run(['g++','-std=c++17','-O1','-I',str(ROOT/'native-engine'),str(ROOT/'tests/native_mission_extract.cpp'),'-o',str(extractor)],check=True)
    manifest=ROOT/'tests/ums_corpus92_sources.json';pool=json.loads(manifest.read_text())['maps']
    selected=[dict(x,archive=str((a.corpus_dir/x['filename']).resolve()))for x in pool if x['id'] in IDS]
    assert sorted(x['id']for x in selected)==sorted(IDS)
    if a.endwar:selected.append(dict(ENDWAR,archive=str(a.endwar.resolve())))
    sources=[Path(__file__),ROOT/'tests/scan_ums_corpus90.py',ROOT/'tests/native_mission_extract.cpp',manifest]
    before={str(x.relative_to(ROOT)):sha(x.read_bytes())for x in sources};rows=[]
    for item in selected:
        archive=Path(item['archive']);digest=sha(archive.read_bytes())
        if digest!=item['sha256']:raise ValueError('Original archive differs: '+str(archive))
        chk=a.work_dir/(item['id']+'.chk');extractor.chmod(extractor.stat().st_mode|0o111)
        result=subprocess.run([str(extractor.resolve()),str(archive),'staredit/scenario.chk',str(chk)],capture_output=True,text=True,timeout=30,check=True)
        raw=chk.read_bytes();row=dict(id=item['id'],filename=item['filename'],sourceUrl=item['sourceUrl'],
            archiveSha256=digest,chkSha256=sha(raw),chkBytes=len(raw),inventory=inventory(raw))
        if sha(archive.read_bytes())!=digest:raise ValueError('Original changed during extraction')
        rows.append(row)
    stable=all(sha(x.read_bytes())==before[str(x.relative_to(ROOT))]for x in sources)
    report=dict(build=95,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        passed=stable,archiveBytesUnchanged=True,sourcesUnchangedDuringRun=stable,sourceSha256=before,
        mapCount=len(rows),scope='Static inventory of unchanged original maps, not a playability or compatibility pass.',
        maps=rows,limitations=['STR candidates may be unreachable, relocated, encrypted, or overwritten. They do not enumerate runtime addresses.',
            'Local camera/keyboard conditions require actual input integration; zero-valued stubs would not establish compatibility.',
            'EndWar2014 contains native x86 instruction bytes and a code-pointer hook; treating those bytes as ordinary unit fields would not execute the map correctly.'])
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps(dict(passed=stable,mapCount=len(rows),maps=[dict(id=x['id'],reads=x['inventory']['readOperations'],writes=x['inventory']['writeOperations'])for x in rows])))

if __name__=='__main__':main()
