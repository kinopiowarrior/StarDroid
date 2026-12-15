#!/usr/bin/env python3
"""Retained asynchronous failure gates plus independent Classic WebM budget stress."""
from pathlib import Path
import argparse,hashlib,json,sys
import run_menu_lifecycle131 as gate
ROOT=Path(__file__).resolve().parents[1]
EXTRA=r'''
  Hd2Movie.setMemoryLimits(0,0);
  Hd2Movie sd=new Hd2Movie(file("budget-classic"),1024,1024,true);ready(sd,0);
  check(field("bufferBytes")==0&&field("compressedBytes")==0,"Classic allocated HD buffers");
  check(Hd2Movie.classicMemoryStats140()[0]==8L*1024*1024,"Classic decoded budget wrong");
  Hd2Movie blocked=new Hd2Movie(file("budget-classic-two"),1024,1024,true);draw(blocked,0);Thread.sleep(20);
  check(!blocked.hasFrame()&&!blocked.failed(),"Classic cap did not defer overflow");
  sd.close();ready(blocked,0);check(Hd2Movie.classicMemoryStats140()[0]==8L*1024*1024,"Classic retry exceeded cap");
  Hd2Movie.discardResources();await(()->Hd2Movie.classicMemoryStats140()[0]==0&&Hd2Movie.classicMemoryStats140()[2]==0);
  ready(blocked,200);check(field("bufferBytes")==0,"Classic trim retry used HD");blocked.close();drained();
  ArrayList<Hd2Movie> originals=new ArrayList<>();
  for(int i=0;i<12;++i){File f=file("classic-compressed");try(RandomAccessFile z=new RandomAccessFile(f,"rw")){z.setLength(9L<<20);}Hd2Movie q=new Hd2Movie(f,240,240,true);ready(q,0);originals.add(q);check(Hd2Movie.classicMemoryStats140()[2]<=16L*1024*1024,"Classic compressed cap exceeded");check(field("compressedBytes")==0,"Classic charged compressed HD budget");}
  Hd2Movie.closeClassicResources140();await(()->Hd2Movie.classicMemoryStats140()[0]==0&&Hd2Movie.classicMemoryStats140()[2]==0);drained();
  for(Hd2Movie q:originals)check(!q.hasFrame(),"Generation replacement left an original owner active");
  NativeVideo.entered=new CountDownLatch(1);NativeVideo.gate=new CountDownLatch(1);
  Hd2Movie flight=new Hd2Movie(file("slow-classic-generation"),240,240,true);draw(flight,0);check(NativeVideo.entered.await(5,TimeUnit.SECONDS),"Classic worker did not start");
  Hd2Movie.closeClassicResources140();NativeVideo.gate.countDown();await(()->Hd2Movie.classicMemoryStats140()[0]==0&&Hd2Movie.classicMemoryStats140()[2]==0);drained();check(!flight.hasFrame(),"Retired Classic worker published a frame");
'''
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/classic-movie-memory140.json');a=p.parse_args()
 needle='  System.out.println("RESULT '
 assert gate.TEST.count(needle)==1
 gate.TEST=gate.TEST.replace(needle,EXTRA+'\n'+needle)
 sys.argv=[sys.argv[0],'--java-home',str(a.java_home),'--output',str(a.output),'--tested-build','140','--report',str(a.report)]
 gate.main();r=json.loads(a.report.read_text());r['sourceSha256'][str(Path(__file__).relative_to(ROOT))]=hashlib.sha256(Path(__file__).read_bytes()).hexdigest();r['executedHarnessSha256']=hashlib.sha256(gate.TEST.encode()).hexdigest();r['scope']+=' Independent Classic decoded/compressed limits with HD disabled, overflow retry, memory trim, generation replacement, and close during in-flight decode.';a.report.write_text(json.dumps(r,indent=2)+'\n')
if __name__=='__main__':main()
