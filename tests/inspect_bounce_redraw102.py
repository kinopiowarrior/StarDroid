#!/usr/bin/env python3
"""Bind Bounce's remaining renderer boundary to unchanged native and source evidence."""
from pathlib import Path
import argparse, hashlib, json

ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source',type=Path,required=True)
    p.add_argument('--provenance',type=Path,required=True)
    p.add_argument('--file-catalog',type=Path,required=True)
    p.add_argument('--run',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'validation/eud-bounce-redraw102.json')
    a=p.parse_args();raw=a.source.read_bytes();lines=raw.decode().splitlines()
    commit='05c006c2f74ad11285c39d37135aed03d1fb8806'
    provenance=json.loads(a.provenance.read_text());repo=next(x for x in provenance['repositories']if x['repo']=='neivv/teippi')
    assert repo['commit']==commit
    catalog=json.loads(a.file_catalog.read_text());entry=next(x for x in catalog if x['path']=='neivv_teippi/offsets.h')
    blob=hashlib.sha1(b'blob '+str(len(raw)).encode()+b'\0'+raw).hexdigest()
    assert entry['sha256']==sha(a.source)=='26f0478368dedeeeb8557dc255bf77963594c2aba1b43909c173c3532705f94f'
    assert entry['gitBlob']==blob=='b2e03638be3fdb11fa40043370e8f5c2fddf7d6b' and entry['bytes']==len(raw)==27945
    assert lines[196].strip()=='const offset<Surface> game_screen = 0x006CEFF0;'
    assert lines[202].strip()=='const array_offset<uint8_t, 0x28 * 0x1e> screen_redraw_tiles = 0x006CEFF8;'
    run=json.loads(a.run.read_text());log=Path(run['log']);binary=Path(run['command'][0]);original=Path(run['command'][2])
    assert run['mode']=='smoke' and run['command'][6:]==['1','24']
    assert not run['passed'] and run['exitCode']==1 and run['failureFrame']==2
    expected='FAIL: EUD compatibility: unsupported memory write at 0x006CEFF8 (trigger 0x109565D0, player 8, frame 2).'
    assert expected in log.read_text() and sha(log)==run['logSha256']
    assert sha(binary)==run['binarySha256'] and sha(original)==run['mapSha256']
    manifest=json.loads((ROOT/'tests/eud_maps102_sources.json').read_text())
    assert manifest[23]['sha256']==run['mapSha256'] and manifest[23]['filename']==original.name
    inputs=[a.source,a.provenance,a.file_catalog,a.run,log,original,binary]
    report={'build':102,'analysisVerified':True,'mapCompatibilityPassed':False,'productionChanged':False,'sourceSha256':{'tests/inspect_bounce_redraw102.py':sha(__file__)},'inputSha256':{str(x.resolve()):sha(x)for x in inputs},'originalMap':{'filename':original.name,'sha256':run['mapSha256'],'bytes':original.stat().st_size},'run':{'path':str(a.run.resolve()),'sha256':sha(a.run),'binarySha256':sha(binary),'log':str(log),'logSha256':sha(log),'failure':expected,'frame':2,'timingProfile':'classic','trigger':'0x109565D0','playerOneBased':8},'reference':{'repository':'neivv/teippi','commit':commit,'repositoryPath':'src/offsets.h','url':f'https://github.com/neivv/teippi/blob/{commit}/src/offsets.h#L197-L203','gitBlob':blob,'bytes':len(raw),'sha256':sha(a.source),'lines':[{'line':197,'text':lines[196]},{'line':203,'text':lines[202]}]},'declaration':{'address':'0x006CEFF8','name':'screen_redraw_tiles','elementType':'uint8_t','dimensions':[40,30],'declaredBytes':1200},'scope':'A pinned declaration identifies the next rejected write. It does not establish all renderer consumers, side effects, save/hash ownership, or complete map compatibility.','nextInvestigation':'Trace original writes and rendering consumers, then implement a bounded presentation invalidation adapter with actual renderer behavior; do not admit anonymous storage or ignore writes.'}
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'analysisVerified':True,'mapCompatibilityPassed':False,'remainingAddress':'0x006CEFF8','declaredBytes':1200}))

if __name__=='__main__':main()
