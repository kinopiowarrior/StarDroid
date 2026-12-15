#!/usr/bin/env python3
"""Decode every available static original-map sound with the final native decoder.

This inventories asset compatibility, not audible-device or trigger-execution
coverage. Missing names remain missing and all original archives stay unchanged.
"""
from pathlib import Path
import argparse, datetime, hashlib, json, struct, subprocess

ROOT = Path(__file__).resolve().parents[1]
def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def current(hashes): return all(sha(ROOT / path) == digest for path,digest in hashes.items())

def empty_malformed_wave(path):
    """Recognize bounded empty PCM with an impossible declared fmt extension.

    No nonempty payload or unknown codec is excused by this classification.
    Independent decoding must additionally produce zero samples.
    """
    raw=Path(path).read_bytes()
    if len(raw)<12 or raw[:4]!=b'RIFF' or raw[8:12]!=b'WAVE':return None
    end=struct.unpack_from('<I',raw,4)[0]+8
    if end!=len(raw):return None
    at=12;chunks=[];formats=[];data=[]
    while at+8<=end:
        tag=raw[at:at+4];size=struct.unpack_from('<I',raw,at+4)[0]
        if size>end-at-8:return None
        payload=raw[at+8:at+8+size]
        chunks.append({'tag':tag.decode('ascii','replace'),'offset':at,'bytes':size})
        if tag==b'fmt ':formats.append(payload)
        if tag==b'data':data.append(payload)
        at+=8+size+(size&1)
    if at!=end or len(formats)!=1 or len(data)!=1 or data[0] or len(formats[0])<18:return None
    fmt=formats[0];codec,channels,rate,byte_rate,align,bits,extra=struct.unpack_from('<HHIIHHH',fmt)
    if codec!=1 or extra<=len(fmt)-18:return None
    return {'fileBytes':len(raw),'rawHex':raw.hex(),'riffBytes':end,'chunks':chunks,'codec':codec,'channels':channels,'sampleRate':rate,'byteRate':byte_rate,'blockAlign':align,'bitsPerSample':bits,'formatBytes':len(fmt),'declaredExtensionBytes':extra,'availableExtensionBytes':len(fmt)-18,'declaredAudioBytes':0,'structurallyMalformedExtension':True}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--inventory',type=Path,required=True)
    parser.add_argument('--decoder-report',type=Path,default=ROOT/'validation/audio102.json')
    parser.add_argument('--mpq-report',type=Path,default=ROOT/'validation/mpq-empty102.json')
    parser.add_argument('--audio-flow-report',type=Path,default=ROOT/'validation/audio-flow102.json')
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--report',type=Path,default=ROOT/'validation/audio-corpus102.json')
    args=parser.parse_args(); out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    inventory=json.loads(args.inventory.read_text()); decoder=json.loads(args.decoder_report.read_text()); mpq=json.loads(args.mpq_report.read_text()); audio_flow=json.loads(args.audio_flow_report.read_text())
    for report in (decoder,mpq,audio_flow):
        assert report['build']==102 and report['passed'] and report['sourcesUnchangedDuringRun']
        assert current(report['sourceSha256'])
    assert inventory['originalInputsUnchanged'] and current(inventory['inputSha256'])
    inventory_driver=ROOT/'tests/inventory_map_audio102.py'
    assert inventory['driverSha256']==sha(inventory_driver)
    assert inventory['extractorSourceSha256']==sha(ROOT/'tests/extract_map_audio102.cpp')
    extractor=next(Path(name)for name in mpq['artifactSha256']if Path(name).name=='extract-map-audio102')
    assert inventory['extractorSha256']==mpq['artifactSha256'][str(extractor)]==sha(extractor)
    binary=Path(decoder['binary']);assert sha(binary)==decoder['binarySha256']
    source_hashes={str(Path(__file__).resolve()):sha(__file__),'tests/inventory_map_audio102.py':sha(inventory_driver),'tests/eud_maps102_sources.json':sha(ROOT/'tests/eud_maps102_sources.json'),**decoder['sourceSha256'],**mpq['sourceSha256']}
    inputs={str(args.inventory.resolve()):sha(args.inventory),str(args.decoder_report.resolve()):sha(args.decoder_report),str(args.mpq_report.resolve()):sha(args.mpq_report),str(args.audio_flow_report.resolve()):sha(args.audio_flow_report),**inventory['inputSha256']}
    unique={};references=[];missing=[];lookup_errors=[]
    for item in inventory['maps']:
        for ref in item['references']:
            label={'map':item['filename'],'stringId':ref['stringId'],'rawHex':ref['rawHex'],'name':ref['displayName'],'authoredReferenceCount':ref['count']}
            assets=[('map',ref['mapAsset'])]+list(ref['coreAssets'].items())
            candidates=[]
            for origin,asset in assets:
                if asset['status']=='error':lookup_errors.append({**label,'origin':origin,'error':asset['error']})
                if asset['status']!='read':continue
                path=Path(asset['path']);assert sha(path)==asset['sha256'];inputs[str(path)]=asset['sha256']
                unique.setdefault(asset['sha256'],{'path':str(path),'sha256':asset['sha256'],'bytes':asset['bytes'],'references':[]})['references'].append({**label,'origin':origin})
                candidates.append((origin,asset['sha256']))
            if candidates:references.append({**label,'resolvedOrigin':candidates[0][0],'resolvedSha256':candidates[0][1]})
            else:missing.append(label)
    results=[]
    for index,(digest,asset) in enumerate(sorted(unique.items())):
        pcm=out/(digest+'.f32');log=out/(digest+'.log');command=[str(binary),asset['path'],str(pcm)]
        if pcm.exists():pcm.unlink()
        try:
            process=subprocess.run(command,text=True,capture_output=True,timeout=120)
            code=process.returncode;text=process.stdout+process.stderr
        except subprocess.TimeoutExpired as error:
            code=-1;text='TIMEOUT '+str(error)
        log.write_text(text);row={**asset,'command':command,'exitCode':code,'passed':False,'log':str(log),'logSha256':sha(log)}
        if code==0:
            info=json.loads(process.stdout);assert pcm.stat().st_size==info['samples']*4
            row.update(info,passed=True,accepted=True,outcome='decoded',output=str(pcm),outputSha256=sha(pcm))
        else:
            row.update(error=text[-2000:],accepted=False,outcome='unresolved decode failure')
            parsed=empty_malformed_wave(asset['path'])
            if parsed and code==1 and 'Truncated WAV format extension' in text:
                reference=out/(digest+'.independent.f32');reference_log=out/(digest+'.independent.log')
                oracle_command=['ffmpeg','-nostdin','-v','warning','-i',asset['path'],'-f','f32le','-y',str(reference)]
                oracle=subprocess.run(oracle_command,text=True,capture_output=True,timeout=120);reference_log.write_text(oracle.stdout+oracle.stderr)
                evidence={'riffParse':parsed,'command':oracle_command,'exitCode':oracle.returncode,'log':str(reference_log),'logSha256':sha(reference_log),'output':str(reference),'outputBytes':reference.stat().st_size if reference.exists()else None,'outputSha256':sha(reference)if reference.exists()else None,'decodedSamples':reference.stat().st_size//4 if reference.exists()else None}
                row['independentEmptyEvidence']=evidence
                if oracle.returncode==0 and reference.exists() and reference.stat().st_size==0:
                    row.update(accepted=True,outcome='safely rejected malformed/empty optional audio',originalMapTriggerPlaybackClaimed=False)
        results.append(row)
        if not row['passed'] or index%25==0:print(index+1,'/',len(unique),'PASS'if row['passed']else'FAIL',digest[:16],flush=True)
    successful={row['sha256']for row in results if row['passed']}
    counts={'originalMaps':len(inventory['maps']),'staticSoundReferences':len(references)+len(missing),'resolvedReferences':len(references),'missingEverywhereReferences':len(missing),'explicitTableOrTriggerReferencesResolved':sum(bool(row['authoredReferenceCount'])for row in references),'explicitTableOrTriggerReferencesMissing':sum(bool(row['authoredReferenceCount'])for row in missing),'lookupErrors':len(lookup_errors),'uniqueAvailableClips':len(unique),'decodedClips':len(successful),'decodeFailures':len(results)-len(successful),'safelyRejectedMalformedEmptyClips':sum(row['accepted']and not row['passed']for row in results),'unresolvedDecodeFailures':sum(not row['accepted']for row in results),'decodedSamples':sum(row.get('samples',0)for row in results),'resolvedReferencesDecoded':sum(row['resolvedSha256']in successful for row in references),'mapCodecs':inventory['mapCodecs']}
    stable=current(source_hashes);unchanged=current(inputs)
    accepted=stable and unchanged and not lookup_errors and all(row['accepted']for row in results)
    report={'build':102,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':accepted,'complete':accepted,'allAvailableClipsDecoded':len(successful)==len(unique),'sourcesUnchangedDuringRun':stable,'inputsUnchangedDuringRun':unchanged,'scope':'Static asset decode coverage, not trigger execution, gameplay acceptance, or Android speaker output','sourceSha256':source_hashes,'inputSha256':inputs,'binary':str(binary),'binarySha256':sha(binary),'inventory':str(args.inventory.resolve()),'inventorySha256':sha(args.inventory),'inventoryCounts':inventory['counts'],'audioFlowEvidence':{'path':str(args.audio_flow_report.resolve()),'sha256':sha(args.audio_flow_report),'scope':'Authored native fixtures verify optional decoder errors do not abort trigger processing; original Notting.wav trigger playback is not claimed.'},'ffmpegVersion':subprocess.run(['ffmpeg','-version'],text=True,capture_output=True).stdout.splitlines()[0],'counts':counts,'results':results,'resolvedReferences':references,'missingReferences':missing,'lookupErrors':lookup_errors,'limits':['Missing references are reported without synthesizing replacement audio.','Dynamic filenames or runtime-created sounds outside this static corpus are not covered.','Independent sample equality is established separately by validation/audio102.json for its stated subset.','One malformed empty original is safely rejected, not counted as a decoded recording.']}
    args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps(counts,indent=2));return 0 if report['passed']else 1

if __name__=='__main__':raise SystemExit(main())
