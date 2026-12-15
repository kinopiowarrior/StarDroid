#!/usr/bin/env python3
"""Create small synthetic game-data fixtures; contains no StarCraft artwork or audio."""
import argparse, io, json, os, random, struct, subprocess, sys, zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
from rebuild_mission_mpq import cipher, hash_name

def mpq(entries):
    count=128;hashes=bytearray(b'\xff'*(count*16));blocks=bytearray();body=bytearray()
    for i,(name,data) in enumerate(entries.items()):
        slot=hash_name(name,0)&(count-1)
        while struct.unpack_from('<I',hashes,slot*16+12)[0]!=0xffffffff:slot=(slot+1)&(count-1)
        struct.pack_into('<IIHHI',hashes,slot*16,hash_name(name,1),hash_name(name,2),0,0,i)
        blocks+=struct.pack('<IIII',32+len(body),len(data),len(data),0x81000000);body+=data
    ht=32+len(body);bt=ht+len(hashes)
    header=struct.pack('<4sIIHHIIII',b'MPQ\x1a',32,bt+len(blocks),0,3,ht,bt,count,len(entries))
    return header+body+cipher(hashes,hash_name('(hash table)',3),True)+cipher(blocks,hash_name('(block table)',3),True)

def bundle(kind,names,mission=None):
    result={'header.bin':bytes(32),'hash-table.bin':bytes(16),'block-table.bin':bytes(16)}
    manifest={'format':'openbw-'+kind+'-bundle-v1','entries':[]}
    if mission:manifest['mission']=mission
    for i,name in enumerate(names):
        data=('synthetic-'+name).encode();result['blocks/'+str(i)+'.bin']=data
        manifest['entries'].append({'name':name,'block':i,'packedSize':len(data),'size':len(data)})
    result['manifest.json']=json.dumps(manifest).encode();return result

def archive(entries):
    stream=io.BytesIO()
    with zipfile.ZipFile(stream,'w',zipfile.ZIP_DEFLATED) as z:
        for name,data in entries.items():z.writestr(name,data)
    return stream.getvalue()

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,required=True);p.add_argument('--rar5',type=Path);p.add_argument('--rar4',type=Path);a=p.parse_args()
    out=a.output;out.mkdir(parents=True,exist_ok=True);cases=[]
    def put(name,entries): (out/name).write_bytes(archive(entries));return name
    def case(name,select,ok,targets=(),cancel=False):cases.append({'name':name,'select':select,'success':ok,'targets':list(targets),'cancel':cancel})
    rng=random.Random(128);payload=bytes(rng.randrange(256) for _ in range(48000))
    base={n:mpq({'test\\asset.bin':payload+bytes([i])}) for i,n in enumerate(('StarDat.mpq','BrooDat.mpq','patch_rt.mpq'))}
    targets=['mpq/STARDAT.MPQ','mpq/BROODAT.MPQ','mpq/patch_rt.mpq']
    for name,data in base.items():(out/name).write_bytes(data)
    case('raw core MPQ',['StarDat.mpq'],True,[targets[0]])
    put('base.zip',{'Folder/Game/'+n:b for n,b in base.items()});case('ZIP core bundle',['base.zip'],True,targets)
    put('bad-base.zip',{'StarDat.mpq':base['StarDat.mpq'],'BrooDat.mpq':b'broken'});case('bad MPQ rollback',['bad-base.zip'],False)
    put('duplicate-base.zip',{'One/StarDat.mpq':base['StarDat.mpq'],'Two/STARDAT.MPQ':base['StarDat.mpq']});case('duplicate target rollback',['duplicate-base.zip'],False)
    case('cancel before commit',['base.zip'],False,cancel=True)
    packs={
      'StarDroid-Zerg01.zip':bundle('mission',['campaign\\zerg\\zerg01\\staredit\\scenario.chk'],'zerg01'),
      'StarDroid-Terran01.zip':bundle('mission',['campaign\\terran\\terran01\\staredit\\scenario.chk'],'terran01'),
      'StarDroid-Music.zip':bundle('music',['music\\terran1.wav']),
      'StarDroid-Music-BroodWar.zip':bundle('music',['music\\terran2.wav']),
      'StarDroid-Story.zip':bundle('story',['rez\\estp01.txt']),
      'StarDroid-Cinematics-BroodWar.zip':bundle('cinematic',['smk\\xprotoss.smk']),
      'StarDroid-Interface.zip':bundle('interface',['font\\font8.fnt','font\\font10.fnt'])}
    for name,entries in packs.items():put(name,entries)
    put('media-wrapped.zip',{f'Wrapped/{name[:-4]}/{path}':data for name,entries in packs.items() for path,data in entries.items()})
    case('loose prepared media folders',['media-wrapped.zip'],True,packs)
    put('nested.zip',{'Wrapper/Prepared/'+name:archive(entries) for name,entries in packs.items()})
    case('nested prepared ZIPs',['nested.zip'],True,packs)
    broken=dict(packs['StarDroid-Terran01.zip']);broken.pop('blocks/0.bin');put('broken-mission.zip',broken);case('broken prepared bundle',['broken-mission.zip'],False)
    put('duplicate-mission.zip',{f'{folder}/{p}':v for folder in ('One','Two') for p,v in packs['StarDroid-Terran01.zip'].items()});case('duplicate prepared target',['duplicate-mission.zip'],False)
    put('incomplete-interface.zip',bundle('interface',['font\\font8.fnt']));case('interface preservation',['incomplete-interface.zip'],False)
    # A valid synthetic full MPQ with every catalog mission and at least one
    # asset in each optional presentation category exercises strict extraction.
    full={m['prefix'].replace('/','\\')+'staredit\\scenario.chk':b'TEST'+bytes(4) for m in json.loads((ROOT/'missions.json').read_text()) if m['game']=='starcraft'}
    full.update({n:b'fixture' for n in ('music\\terran1.wav','rez\\estp01.txt','smk\\starintr.smk','font\\font8.fnt','font\\font10.fnt','glue\\palcs\\backgnd.pcx','glue\\palcs\\tfont.pcx')})
    (out/'Install.exe').write_bytes(b'MZ'+bytes(510)+mpq(full));case('original Install.exe',['Install.exe'],True,['StarDroid-Terran01.zip','StarDroid-Music.zip'])
    put('install-wrapped.zip',{'Installer/Install.exe':b'MZ'+bytes(510)+mpq(full),'Installer/StarCraft.exe':b'MZ-not-a-campaign'});case('Install.exe inside ZIP',['install-wrapped.zip'],True,['StarDroid-Terran01.zip'])
    (out/'StarCraft.mpq').write_bytes(mpq(full));case('full MPQ transactional export',['StarCraft.mpq'],True,['StarDroid-Terran01.zip','StarDroid-Music.zip','StarDroid-Story.zip','StarDroid-Cinematics.zip','StarDroid-Interface.zip'])
    preserve=dict(full);preserve.pop('font\\font10.fnt');(out/'Preserve.mpq').write_bytes(mpq(preserve));case('full MPQ keeps richer interface',['Preserve.mpq'],True,['StarDroid-Terran01.zip']);cases[-1]['preserveInterface']=True
    incomplete=dict(full);incomplete.pop('campaign\\zerg\\zerg01\\staredit\\scenario.chk');(out/'Incomplete.mpq').write_bytes(mpq(incomplete));case('partial MPQ keeps missing mission',['Incomplete.mpq'],True,['StarDroid-Terran01.zip']);cases[-1].update(seed=['StarDroid-Zerg01.zip'],keep=['StarDroid-Zerg01.zip'],warning='Not present in this archive')
    damaged=dict(full);damaged['campaign\\terran\\terran02\\staredit\\scenario.chk']=b'';(out/'Damaged.mpq').write_bytes(mpq(damaged));case('damaged mission entry rollback',['Damaged.mpq'],False)
    missing={k:v for k,v in full.items() if k.startswith('campaign\\')};(out/'NoMedia.mpq').write_bytes(mpq(missing));case('missing optional media keeps current files',['NoMedia.mpq'],True,['StarDroid-Terran01.zip']);cases[-1].update(seed=['StarDroid-Music.zip','StarDroid-Story.zip'],keep=['StarDroid-Music.zip','StarDroid-Story.zip','StarDroid-Interface.zip'],warning='not present in this archive')
    broken=dict(full);broken['music\\terran1.wav']=b'';(out/'BadMedia.mpq').write_bytes(mpq(broken));case('broken media is fatal',['BadMedia.mpq'],False)
    put('complete-game.zip',{**base,'StarCraft.mpq':mpq(full)});case('complete game ZIP',['complete-game.zip'],True,targets+['StarDroid-Terran01.zip'])
    if a.rar5:
        inputs=out/'rar-inputs';inputs.mkdir(exist_ok=True)
        def rar(name,entries,writer,flags):
            folder=inputs/name;folder.mkdir(exist_ok=True)
            for path,data in entries.items():
                dest=folder/path;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data);os.utime(dest,(1700000000,1700000000))
            target=(out/(name+'.rar')).resolve()
            subprocess.run([str(writer.resolve()),'a','-idq','-m5','-r',*flags,str(target),*sorted(p.name for p in folder.iterdir())],cwd=folder,check=True)
            return sorted(p.name for p in out.glob(name+'*') if p.is_file())
        names=rar('base-rar5',base,a.rar5,['-ma5','-s']);case('RAR5 solid core bundle',names,True,targets)
        entries={'Prepared/'+name:archive(value) for name,value in packs.items()}
        names=rar('prepared-rar5',entries,a.rar5,['-ma5']);case('RAR5 nested prepared bundles',names,True,packs)
        loose={f'Folder/{name[:-4]}/{path}':data for name,entries in packs.items() for path,data in entries.items()}
        names=rar('loose-rar5',loose,a.rar5,['-ma5','-s']);case('RAR5 loose prepared bundles',names,True,packs)
        names=rar('split-rar5',base,a.rar5,['-ma5','-s','-v32k']);case('RAR5 split core bundle',list(reversed(names)),True,targets)
        case('missing RAR5 part',names[:-1],False)
        if a.rar4:
            names=rar('base-rar4',base,a.rar4,['-ma4','-s']);case('RAR4 solid core bundle',names,True,targets)
            names=rar('split-rar4',base,a.rar4,['-ma4','-s','-vn','-v32k']);case('RAR4 split core bundle',list(reversed(names)),True,targets)
    (out/'cases.json').write_text(json.dumps(cases,indent=2)+'\n')
    print(json.dumps({'cases':len(cases),'directory':str(out)}))
if __name__=='__main__':main()
