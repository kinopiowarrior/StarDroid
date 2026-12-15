#!/usr/bin/env python3
"""CC0 original maps for pointer selection through Android HUD overlays."""
from pathlib import Path
import argparse,struct,json,hashlib
from create_ums_fixtures89 import chunk,strings,unit,mpq

def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
 for zoom in (.5,1,2,3):
  fields={'VER ':struct.pack('<H',205),'TYPE':b'RAWB','DIM ':struct.pack('<HH',64,64),'ERA ':struct.pack('<H',5),'OWNR':bytes([6]+[0]*10+[7]),'SIDE':bytes([1]*11+[7]),'STR ':strings(['HUD occlusion113','Original CC0 regression fixture.']),'SPRP':struct.pack('<HH',1,2),'FORC':bytes(20),'VCOD':bytes(1040),'MTXM':struct.pack('<H',58)*(64*64),'THG2':b'','MASK':bytes([255])*(64*64),'COLR':bytes(range(8)),'MRGN':bytes(5100),'TRIG':b'','UPRP':bytes(1280),'PUNI':bytes([1])*5700,'UNIx':bytes([1])*228+bytes(4168-228),'UPGx':bytes([1])*61+bytes(733),'TECx':bytes([1])*44+bytes(352),'PUPx':bytes(12*61*2)+bytes([3])*61+bytes(61)+bytes([1])*(12*61),'PTEx':bytes([1])*(44*38)}
  positions=[(200,200),(350,280),(500,340),(400,430)]
  fields['UNIT']=b''.join(unit(0,0,int(x/zoom),int(y/zoom),i+1)for i,(x,y)in enumerate(positions))
  data=mpq(b''.join(chunk(k,v)for k,v in fields.items()));name='ui-occlusion113-'+str(zoom)+'.scx';(a.output_dir/name).write_bytes(data);rows.append({'file':name,'sha256':hashlib.sha256(data).hexdigest(),'license':'CC0-1.0','regressionOnly':True})
 (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
