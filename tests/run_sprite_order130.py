#!/usr/bin/env python3
"""Compare production equal-depth sort against contiguous-pool order under chunk relocation."""
from pathlib import Path
import argparse,hashlib,json,os,re,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--report',type=Path,default=ROOT/'validation/sprite-order130.json');a=p.parse_args()
 ui=(ROOT/'native-engine/ui/ui.h').read_text();start=ui.index('        using sprite_pool_type=decltype(st.sprites_container);');end=ui.index('        });',start)+len('        });');comparator=ui[start:end]
 state=(ROOT/'native-engine/bwgame.h').read_text();pool=re.search(r'(object_container<sprite_t,\s*\d+,\s*\d+,\s*\d+,\s*\d+>) sprites_container;',state).group(1)
 source=(ROOT/'tests/native_sprite_order130.cpp.in').read_text().replace('/* COMPARATOR */',comparator).replace('/* POOL_TYPE */',pool)
 tracked=[ROOT/'native-engine'/name for name in ['ui/ui.h','game_types.h','bwgame.h','util.h','data_types.h','containers.h']]+[ROOT/'patches/native-hd2-cache130.patch',ROOT/'tests/native_sprite_order130.cpp.in',Path(__file__)]
 before={str(path.relative_to(ROOT)):sha(path) for path in tracked}
 with tempfile.TemporaryDirectory(prefix='stardroid-sprite-order130-') as temporary:
  out=Path(temporary);cpp=out/'order.cpp';cpp.write_text(source)
  subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O1','-g0','-I'+str(ROOT/'native-engine'),str(cpp),'-o',str(out/'order')],check=True)
  result=subprocess.run([str(out/'order')],capture_output=True,text=True,check=True);print(result.stdout)
 assert before=={str(path.relative_to(ROOT)):sha(path) for path in tracked},'Sort sources changed during test'
 report=json.loads(result.stdout.strip().removeprefix('RESULT '));report.update(sourceSha256=before,comparatorSha256=hashlib.sha256(comparator.encode()).hexdigest(),poolType=pool,physicalAndroidTested=False,scope='The exact production comparator and full production sprite/object_container definitions execute against real pointers into independently permuted25-entry storage chunks. The independent oracle is old pair-pointer sorting on a single contiguous pool, covering every classic/legacy/EUD index. This is an address-relocation ordering property test; full-scene raster/simulation parity is a separate gate.')
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
