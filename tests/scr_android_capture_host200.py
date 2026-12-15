#!/usr/bin/env python3
"""Serve pinned, unmodified Windows host provider packets to one local device and check its actual SCGP sends."""
import argparse
import hashlib
import json
from pathlib import Path
import socket
import time
from scr_lan_session200 import Packet, proxy_data, fields as parse_fields


def decode(wire):
    fields = parse_fields(wire)
    return Packet.read(fields[2][4:]) if fields.get(12,1)==1 and 2 in fields else None


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--trace',type=Path,required=True)
    parser.add_argument('--port',type=int,default=37612)
    parser.add_argument('--bind',default='127.0.0.1')
    parser.add_argument('--report',type=Path)
    args=parser.parse_args()
    raw=args.trace.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='ab193c396c4f733d7b63035290ca6ff63fbae53b420d15ea1f25ccf89201f412':
        raise ValueError('Unsupported Windows trace')
    outgoing=[];expected={}
    for line in raw.decode('ascii').splitlines():
        clock,side,encoded=line.split()
        p=Packet.read(bytes.fromhex(encoded))
        if side=='H':outgoing.append((int(clock)/1000,proxy_data(p,0x12345678)))
        if side=='J' and p.channel==2 and p.flags==0 and 322<=p.sequence<=355:
            expected[p.sequence]=p.payload
    known=set();index=0;peer=None;epoch=None;first=None;last=0;start_wait=time.monotonic()
    join=identity=map_ready=leave=False
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as transport:
        transport.bind((args.bind,args.port));transport.settimeout(.005)
        print('PC_CAPTURE_HOST_READY '+str(transport.getsockname()[1]),flush=True)
        while time.monotonic()-start_wait<160 and not (leave and len(known)==34):
            try:
                wire,source=transport.recvfrom(2048)
                packet=decode(wire)
                if packet and peer is None and packet.channel==0 and packet.subtype==1:
                    peer=source;epoch=time.monotonic()
                if packet and source==peer and packet.flags==0:
                    if packet.channel==0 and packet.subtype==11:leave=True
                    if packet.channel==1 and packet.payload[:1]==b'\x3a':
                        identity=b'StarDroidTest\0' in packet.payload
                    if packet.channel==1 and packet.payload==bytes.fromhex('4f080000000001180b0100'):map_ready=True
                    if packet.channel==2 and packet.payload[:1]==b'\x40' and len(packet.payload)==364:join=True
                    if packet.channel==2 and packet.sequence in expected:
                        if packet.payload!=expected[packet.sequence]:
                            raise ValueError('Native turn '+str(packet.sequence)+' differs: '+packet.payload.hex()+' expected '+expected[packet.sequence].hex())
                        known.add(packet.sequence)
                        if first is None: first=time.monotonic()
                        last=time.monotonic()
            except socket.timeout:
                pass
            if peer:
                elapsed=time.monotonic()-epoch
                while index<len(outgoing) and outgoing[index][0]<=elapsed:
                    transport.sendto(outgoing[index][1],peer);index+=1
            if len(known)==34 and time.monotonic()-last>=8:break
    result={'pass':set(expected)==known and join and identity and map_ready,'realWindowsHost':False,
            'windowsHostTranscript':True,'join':join,'localName':identity,'installedMapAcknowledged':map_ready,
            'nativeJoinerTurnsMatched':len(known),'first':min(known) if known else None,'last':max(known) if known else None,
            'ordinaryLeave':leave,'hostProviderDatagramsSent':index}
    if args.report: args.report.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result),flush=True)
    if not result['pass']:raise SystemExit(1)

if __name__=='__main__':
    main()
