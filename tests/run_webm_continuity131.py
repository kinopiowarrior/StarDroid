#!/usr/bin/env python3
"""Bind unchanged software-codec pixels to immutable historical corpus receipts."""
from pathlib import Path
import argparse,hashlib,json
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--baseline',type=Path,required=True);p.add_argument('--vpx-library',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/webm-continuity131.json');a=p.parse_args();gates=[];receipts=[]
 native=['native/remastered/webm.h','native/remastered/webm_jni.cpp','vendor/libvpx-1.15.2.tar.gz'];helpers=['tests/native_hd2_webm.cpp','tests/run_hd2_webm.py','tests/run_hd2_cinematic_pixels.py'];codec=sha(a.vpx_library)
 for filename in ['hd2-webm126.json','hd2-webm-root-glue126.json','hd2-cinematic-pixels126.json','hd2-interstitial-pixels127.json']:
  path=a.baseline/'validation'/filename;old=json.loads(path.read_text());oracle=[n for n in helpers if n in old['sourceSha256']];unchanged=all(sha(ROOT/n)==old['sourceSha256'][n] for n in native+oracle)
  gates.append({'name':filename+' unchanged software decoder and original corpus oracle','passed':old['passed'] and unchanged and old['codecLibrarySha256']==codec})
  receipts.append({'path':'validation/'+filename,'immutableBaselineReceiptSha256':sha(path),'retainedReceiptMatches':sha(path)==sha(ROOT/'validation'/filename),'videos':old['videos'],'selectedFramesCompared':old['selectedFramesCompared'],'maxRgbDifference':old['maxRgbDifference'],'maxAlphaDifference':old['maxAlphaDifference'],'executedAgain':False})
 report={'passed':all(g['passed']for g in gates)and all(r['retainedReceiptMatches']for r in receipts),'gates':gates,'receipts':receipts,'sourceSha256':{n:sha(ROOT/n)for n in native+helpers+[str(Path(__file__).relative_to(ROOT))]},'hostCodecLibrarySha256':codec,'physicalAndroidTested':False,'retainedVideos':sum(r['videos']for r in receipts),'retainedSelectedFrames':sum(r['selectedFramesCompared']for r in receipts),'scope':'Current-source continuity proof only. The exact native WebM/JNI implementation, pinned host codec archive and independent FFmpeg oracle are unchanged from the retained pixel receipts. Those 676 videos / 2,704 selected frames are not claimed to have been rerun. Changed Java scheduling and portrait presentation are executed separately by menu-animation131, movie-lifecycle131 and portrait-playback131. ARM64 NEON is cross-compiled in vpx-abi131; no physical-device codec performance or raster run is claimed.'};a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':report['passed'],'gates':len(gates)}));raise SystemExit(0 if report['passed']else 1)
if __name__=='__main__':main()
