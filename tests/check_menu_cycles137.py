#!/usr/bin/env python3
"""Verify shared Start clocks against actual imported idle/hover cycle metadata."""
import argparse,hashlib,json,struct,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--assets',type=Path,required=True);p.add_argument('--classic-extracted',type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/menu-cycles137.json');a=p.parse_args()
 inputs={};rows=[]
 for room in ['readyt','readyz']:
  movies=[]
  for name in ['start','starton']:
   relative='glue/'+room+'/'+name+'.webm';path=a.assets/('hd2/'+relative)
   if not path.is_file():path=a.assets/relative
   probe=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_entries','format=duration:stream=nb_frames,r_frame_rate','-of','json',str(path)],text=True))
   movies.append({'path':str(path.relative_to(a.assets)),'durationSeconds':float(probe['format']['duration']),'streams':probe['streams']});inputs['imported/'+str(path.relative_to(a.assets))]=sha(path)
  assert abs(movies[0]['durationSeconds']-movies[1]['durationSeconds'])<.002,room+' HD variant loop mismatch'
  classic=[]
  for name in ['start','starton']:
   paths=sorted(a.classic_extracted.glob('*/glue/'+room+'/'+name+'.smk'));assert paths,'Missing Classic '+room+'/'+name
   path=paths[0];b=path.read_bytes();assert b[:3]==b'SMK';frames,clock=struct.unpack_from('<Ii',b,12)
   classic.append({'path':str(path.relative_to(a.classic_extracted)),'frames':frames,'storedClock':clock});inputs['classic/'+str(path.relative_to(a.classic_extracted))]=sha(path)
  assert classic[0]['frames']==classic[1]['frames'] and classic[0]['storedClock']==classic[1]['storedClock'],room+' Classic variant loop mismatch'
  rows.append({'room':room,'remastered':movies,'classic':classic})
 report={'passed':True,'testedBuild':137,'rooms':rows,'sourceSha256':{str(Path(__file__).relative_to(ROOT)):sha(Path(__file__))},'assetSha256':inputs,'scope':'Actual imported Start idle/hover loops share their timing within each graphics mode. Independent metadata check supports the single continuous clock; no decode-speed or physical-device claim.'}
 a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':True,'pairedLoops':4}))
if __name__=='__main__':main()
