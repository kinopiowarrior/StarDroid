#!/usr/bin/env python3
"""Original CC0 audio regression scene; broken helpers are excluded from map packs."""
from pathlib import Path
import hashlib,json,struct
from create_ums_fixtures89 import scenario,chunk,strings,condition,action,trigger
from create_eud_archive101 import pack_files,epd
ROOT=Path(__file__).resolve().parents[1]

def pcm(value=8192):
    data=struct.pack('<h',value)*1600
    fmt=struct.pack('<HHIIHH',1,1,8000,16000,2,16)
    body=b'WAVE'+chunk('fmt ',fmt)+chunk('data',data)
    return b'RIFF'+struct.pack('<I',len(body))+body

def make(cache_paths=0):
    raw=scenario('settings');sections={};at=0
    while at<len(raw):
        tag=raw[at:at+4].decode();n=struct.unpack_from('<I',raw,at+4)[0];sections[tag]=raw[at+8:at+8+n];at+=8+n
    names=['StarDroid Audio 102','Original CC0 audio test: a custom tone, a game sound, transmission and GSM tone.',
      'Defenders','Waves','Rescue','Unused','Audio sequence in progress.','Audio test finished.','Veteran Marine',
      'staredit\\wav\\tone-a.wav','sound\\Misc\\Transmission.wav','staredit\\wav\\missing.wav',
      'staredit\\wav\\truncated.wav','staredit\\wav\\unknown.wav','staredit\\wav\\tone-b.wav',
      'staredit\\wav\\tone-a.wav','audio102\\stock.wav','staredit\\wav\\gsm.wav',
      'This transmission keeps its text and authored timer even if its sound cannot play.']
    names+=['staredit\\wav\\tone-a.wav']*cache_paths
    sections['STR ']=strings(names)
    rows=[]
    for frame,actions in [(2,[action(9,text=7),action(8,sound=10)]),(36,[action(8,sound=11)]),
                          (72,[action(7,location=1,text=19,sound=15,time=200,value=1200,unit=0,modifier=7)]),
                          (132,[action(8,sound=18)]),(168,[action(9,text=8)])]:
        rows.append(trigger([condition(15,group=epd(0x57f23c),count=frame,comparison=0)],actions,owners=(0,)))
    sections['TRIG']=b''.join(rows)
    return b''.join(chunk(tag,data)for tag,data in sections.items())

def main(out):
    out.mkdir(parents=True,exist_ok=True)
    gsm=(ROOT/'tests/fixtures/audio102/gsm610-original-tone.wav').read_bytes()
    assert hashlib.sha256(gsm).hexdigest()=='2d36fd93e219436898f2c8d1e33fb782553a9a570302d225362cfe7d77093d2f'
    files={'staredit\\scenario.chk':make(),'staredit\\wav\\tone-a.wav':pcm(8192),'staredit\\wav\\tone-b.wav':pcm(-8192),'staredit\\wav\\gsm.wav':gsm,
           'sound\\misc\\youwin.wav':pcm(4096)}
    (out/'eud-audio102.scx').write_bytes(pack_files(files))
    # Test-only malformed resources. They are never distributed as positive scenes.
    bad=dict(files);bad['staredit\\wav\\truncated.wav']=pcm()[:-1]
    invalid=bytearray(pcm());struct.pack_into('<H',invalid,20,65535);bad['staredit\\wav\\unknown.wav']=invalid
    (out/'audio-negative102.scx').write_bytes(pack_files(bad))
    other=dict(files);other['staredit\\wav\\tone-a.wav']=pcm(16384)
    (out/'audio-other102.scx').write_bytes(pack_files(other))
    cached=dict(files);cached['staredit\\scenario.chk']=make(cache_paths=150)
    (out/'audio-cache102.scx').write_bytes(pack_files(cached))
    # Valid PCM crosses strong-cache sample budgets; test helpers only.
    for name,frames in [('oversized',16*1024*1024+1),('budget',8*1024*1024+1)]:
        body=b'WAVE'+chunk('fmt ',struct.pack('<HHIIHH',1,1,8000,8000,1,8))+chunk('data',bytes([160])*frames)
        large=dict(cached);large['staredit\\wav\\tone-a.wav']=b'RIFF'+struct.pack('<I',len(body))+body
        (out/('audio-'+name+'102.scx')).write_bytes(pack_files(large))
    for name,value in [('patch',2048),('brood',4096),('star',6144)]:
        (out/(name+'-audio102.mpq')).write_bytes(pack_files({'audio102\\stock.wav':pcm(value)}))
    (out/'audio102-fixtures.json').write_text(json.dumps({'license':'CC0-1.0','positive':'eud-audio102.scx','files':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(out.glob('*.scx'))}},indent=2)+'\n')
if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=Path);a=p.parse_args();main(a.output)
