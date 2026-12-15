#!/usr/bin/env python3
"""Exercise the 201 discovery-to-eligibility boundary, optionally with records emitted by an independent host."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import tempfile


def var(value):
    result=bytearray()
    while value>=128:
        result.append((value&127)|128);value>>=7
    result.append(value)
    return bytes(result)


def text(field,data):
    return var(field*8+2)+var(len(data))+data


def dns(name):
    return b''.join(bytes([len(label)])+label for label in name.split(b'.'))+b'\0'


def announcement(overrides):
    attrs={'_name':'Test PC','host_name':'Host','map_name':"Opposing City States '98",'map_file_name':'Opposing.scm',
           'map_md5':'4AA2C23BF68D5D857082DEB1A777A878','map_file_size':'77080','map_crc':'645329533',
           '_type':'1','_subtype':'1','game_speed':'6','net_turn_rate':'24','players_current':'1','players_max':'4',
           'players_ai':'0','closed_slots':'0','observers_current':'0','flags':'0','_flags':'0','save_game_id':'0','proxy':'false','is_replay':'false'}
    attrs.update(overrides)
    payload=b''.join(text(3,text(1,k.encode())+text(2,v.encode())) for k,v in attrs.items())
    service=b'_blizzard._udp.local';room=b'room.'+service
    def rr(owner,t,data):return dns(owner)+struct.pack('>HHIH',t,1,60,len(data))+data
    return bytes.fromhex('000084000000000300000000')+rr(b'_sexpe9._sub.'+service,12,dns(room))+rr(room,33,bytes(4)+struct.pack('<H',6112)+dns(b'pc.local'))+rr(room,66,payload)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--record',type=Path,action='append',default=[],help='Real discovery datagram for an upstream 1/4 game')
    parser.add_argument('--java-home',type=Path)
    parser.add_argument('--report',type=Path,help='Write a machine-readable receipt after all checks pass')
    args=parser.parse_args();project=Path(__file__).resolve().parents[1]
    jdk=(args.java_home or project/'.tools/temurin17').resolve()/'bin';src=project/'app/src/main/java/org/openbw/androidtest'
    cases=[('one_of_four',{},''),('two_of_four',{'players_current':'2'},''),('closed_empty_seats',{'closed_slots':'2'},''),
           ('eight_seats',{'players_max':'8'},''),('slow_rate',{'net_turn_rate':'8'},''),
           ('tvb_split',{'_type':'13','_subtype':'3'},''),('ffa',{'_type':'2'},''),
           ('full',{'players_current':'4'},'full'),('saved',{'save_game_id':'42'},'saved PC game'),
           ('relay',{'proxy':'true'},'relayed'),('replay',{'is_replay':'true'},'replay'),
           ('obs',{'observers_current':'1'},'observers'),('ai',{'players_ai':'1'},'computer'),
           ('eud',{'flags':'16'},'EUD'),('classic',{'flags':'4'},'Original Unit Limits'),
           ('ums',{'_type':'9'},'game type'),('bad_rate',{'net_turn_rate':'11'},'turn rate'),
           ('bad_map',{'map_md5':'bad'},'checksum')]
    with tempfile.TemporaryDirectory(prefix='pc-room-profiles-') as temp:
        root=Path(temp)
        for name,patch,_ in cases:(root/(name+'.dns')).write_bytes(announcement(patch))
        (root/'cases.tsv').write_text(''.join(name+'\t'+reason+'\n' for name,_,reason in cases))
        subprocess.run([jdk/'javac','--release','8','-d',root,src/'RemasteredMdns200.java',src/'ScrRoomMap200.java',
                        src/'NearbyProtocol.java',src/'scrprovider/StandardGame201.java',project/'tests/pc-lan201/RoomAcceptance201.java'],check=True)
        subprocess.run([jdk/'java','-cp',root,'org.openbw.androidtest.RoomAcceptance201',root,*args.record],check=True)
    if args.report:
        args.report.write_text(json.dumps({'passed':True,'eligibilityCases':[case[0] for case in cases],
            'standardModes':['Melee','Free For All','Top vs Bottom'],'gameSpeeds':list(range(7)),
            'networkTurnRateInputs':[0,8,10,12,14,16,20,24],'eligibleModeSpeedRateCombinations':168,
            'independentFourSlotAdvertisements':[{'case':record.stem,'sha256':hashlib.sha256(record.read_bytes()).hexdigest()} for record in args.record],
            'scope':'The timing matrix checks admission and turn budgets. Live simulation coverage is recorded separately.'},indent=2)+'\n')

if __name__=='__main__':main()
