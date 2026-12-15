#!/usr/bin/env python3
"""Drive the UI's real PC join callbacks with a captured room, map file, and a render worker."""
import argparse, hashlib, os, shutil, subprocess, tempfile, zlib
from pathlib import Path
from run_room_picker199 import method
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--map',type=Path,help='Exact caller-owned (2)Bottleneck.scm for the unchanged capture')
    args=p.parse_args()
    with tempfile.TemporaryDirectory(prefix='pc-ui-200-') as tmp:
        out=Path(tmp);ad=(ROOT/'tests/fixtures/remastered-lan200/game_announcement.bin').read_bytes()
        if args.map:
            local=args.map.resolve()
            if hashlib.md5(local.read_bytes()).hexdigest()!='725eaa6b3c05137a2ecaf973f1441ca0':raise ValueError('Original Bottleneck map expected')
        else:
            for seed in range(256):
                data=bytes((i+seed)%256 for i in range(68376));crc=(~zlib.crc32(data))&0xffffffff
                if len(str(crc))==10:break
            ad=ad.replace(b'725EAA6B3C05137A2ECAF973F1441CA0',hashlib.md5(data).hexdigest().upper().encode()).replace(b'1484706167',str(crc).encode())
            local=out/'original.scm';local.write_bytes(data)
        (out/'game.bin').write_bytes(ad)
        for k,old,new in [('observers_current','0','1'),('game_speed','6','9'),('_type','13','09'),('net_turn_rate','24','27'),('save_game_id','0','1'),('players_current','1','2'),('proxy','false','other')]:
            pattern=k.encode()+bytes([18,len(old)])+old.encode();updated=ad.replace(pattern,k.encode()+bytes([18,len(new)])+new.encode(),1)
            assert updated!=ad,k
            (out/('bad-'+k+'.bin')).write_bytes(updated)
        surface=(SRC/'NativeSurface.java').read_text();methods=['private void addGameChat203(','private void closeNearby(','private void selectRoom200(','private void cancelScrLookup200(','private void joinSelectedRoom199(','private void joinSelectedRoom204(','private void joinScrRoom200(','private <T> T scrWorker200(','private void prepareScrGame203(','private void startScrGame200(','private void endScrRoom200(']
        java='\n'.join(method(surface,signature) for signature in methods).replace('android.net.Network','Network')
        source=(ROOT/'tests/ScrRoomUi200.java.in').read_text().replace('/* FUNCTIONS */',java);file=out/'ScrRoomUi200.java';file.write_text(source)
        for m in ['private void tick(','private void drawNearby(','private void drawRoomPicker199(']:assert 'scr' in method(surface,m).lower()
        assert 'if(scrClient200!=null)accumulator=0;' in method(surface,'private void tick(')
        assert 'scrClient200.close()' in method(surface,'private void loop(')
        jdk=ROOT/'.tools/jdk-17.0.21+9/bin'
        if not (jdk/'javac').is_file():jdk=Path(os.environ['JAVA_HOME'])/'bin' if os.environ.get('JAVA_HOME') else Path(shutil.which('javac')).resolve().parent
        subprocess.run([jdk/'javac','-encoding','UTF-8','-d',out,file,SRC/'scrprovider/StandardGame201.java',*[SRC/(n+'.java') for n in ('ScrRoomMap200','RemasteredMdns200','NearbyProtocol','GameChat203')]],check=True)
        subprocess.run([jdk/'java','-cp',out,'org.openbw.androidtest.ScrRoomUi200',out,local],check=True)

if __name__=='__main__':main()
