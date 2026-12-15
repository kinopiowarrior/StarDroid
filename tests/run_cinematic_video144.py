#!/usr/bin/env python3
"""Exercise the production full-film decoder's scoped Classic memory allowance."""
from pathlib import Path
import argparse, hashlib, json, sys
import run_classic_movie_memory140 as classic
import run_menu_lifecycle131 as gate
ROOT = Path(__file__).resolve().parents[1]
EXTRA = r'''
  File longFilm=file("cinematic-long");try(RandomAccessFile z=new RandomAccessFile(longFilm,"rw")){z.setLength(27L<<20);}
  Hd2Movie film=new Hd2Movie(longFilm,320,308,true,true);ready(film,0);
  check(Hd2Movie.classicMemoryStats140()[2]==27L*1024*1024,"Full SD film did not fit scoped allowance");
  check(Hd2Movie.classicMemoryStats140()[3]==16L*1024*1024,"Film raised ordinary Classic limit");
  check(field("bufferBytes")==0&&field("compressedBytes")==0,"Classic film borrowed HD memory");
  Hd2Movie anotherFilm=new Hd2Movie(longFilm,320,308,true,true);ready(anotherFilm,0);
  check(Hd2Movie.classicMemoryStats140()[2]<=32L*1024*1024,"Concurrent film decoders exceeded scoped cap");
  film.close();anotherFilm.close();Hd2Movie.closeClassicResources140();
  await(()->Hd2Movie.classicMemoryStats140()[0]==0&&Hd2Movie.classicMemoryStats140()[2]==0);drained();
  try(RandomAccessFile z=new RandomAccessFile(longFilm,"rw")){z.setLength(33L<<20);}
  boolean rejected=false;try{new Hd2Movie(longFilm,320,308,true,true);}catch(IllegalArgumentException expected){rejected=true;}
  check(rejected,"Oversized cinematic must fail instead of waiting forever for budget");
  Hd2Movie normal=new Hd2Movie(file("classic-after-film"),240,240,true);ready(normal,0);
  check(Hd2Movie.classicMemoryStats140()[2]<=16L*1024*1024,"Classic limit not restored after film");
  normal.close();Hd2Movie.closeClassicResources140();await(()->Hd2Movie.classicMemoryStats140()[0]==0&&Hd2Movie.classicMemoryStats140()[2]==0);drained();
'''
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--java-home',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--report',type=Path,default=ROOT/'validation/cinematic-video144.json')
    a=p.parse_args()
    needle='  System.out.println("RESULT '
    assert gate.TEST.count(needle)==1
    gate.TEST=gate.TEST.replace(needle,classic.EXTRA+'\n'+EXTRA+'\n'+needle)
    sys.argv=[sys.argv[0],'--java-home',str(a.java_home),'--output',str(a.output),'--tested-build','144','--report',str(a.report)]
    gate.main()
    result=json.loads(a.report.read_text())
    result['sourceSha256'][str(Path(__file__).relative_to(ROOT))]=hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
    result['sourceSha256']['tests/run_classic_movie_memory140.py']=hashlib.sha256((ROOT/'tests/run_classic_movie_memory140.py').read_bytes()).hexdigest()
    result['executedHarnessSha256']=hashlib.sha256(gate.TEST.encode()).hexdigest()
    result['scope']+=' SD film-specific32MiB admission, concurrent-film eviction, >32MiB rejection, and normal16MiB Classic cap before/after. Controlled JNI decoding boundary; no physical Android playback claim.'
    a.report.write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__': main()
