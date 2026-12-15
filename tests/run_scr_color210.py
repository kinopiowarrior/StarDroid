#!/usr/bin/env python3
"""Run a production Android LAN lobby client against a Windows capture adapted for color.
The UDP peer verifies the guest request before transmitting the host's color decision.
"""
import argparse
from dataclasses import replace
import hashlib
from pathlib import Path
import socket
import struct
import subprocess
import tempfile
import time
import zlib

from create_gameplay113 import mpq, scenario
from scr_lan_session200 import Packet, crc64, fields, proxy_data, read_proxy

ROOT = Path(__file__).resolve().parents[1]
CAPTURE_SHA256 = 'ab193c396c4f733d7b63035290ca6ff63fbae53b420d15ea1f25ccf89201f412'
COLOR_REQUEST = bytes.fromhex('670113')
COLOR_OVERRIDE = bytes.fromhex('680105')
COLOR_DECISION = bytes.fromhex('680113')


def adapted_packet(packet, name, data):
    body = bytearray(packet.payload)
    if packet.channel == 1 and body[:1] == b'\x4a':
        struct.pack_into('<HHH', body, 1, 5, 64, 64)  # Desert fixture, 64x64 tiles
    if packet.channel == 1 and body[:1] == b'\x4f' and body[3] == 1:
        body[13:] = name.encode('ascii') + b'\0'
        struct.pack_into('<H', body, 1, len(body)-3)
        struct.pack_into('<II', body, 5, len(data), ~zlib.crc32(data) & 0xffffffff)
    return replace(packet,payload=bytes(body))


def run(capture):
    if hashlib.sha256(capture.read_bytes()).hexdigest() != CAPTURE_SHA256:
        raise ValueError('The Windows lobby capture differs from the tested version')
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        fixture = work/'color-network.scx'
        map_data = mpq(scenario(False,True))
        fixture.write_bytes(map_data)
        rows = []
        for line in capture.read_text().splitlines():
            stamp, side, raw = line.split()
            if side == 'H':
                packet = Packet.read(bytes.fromhex(raw))
                rows.append((int(stamp)/1000,adapted_packet(packet,fixture.name,map_data)))
        code = ROOT/'app/src/main/java/org/openbw/androidtest'
        sources = list((code/'scrprovider').glob('*.java'))
        sources += [code/(n+'.java') for n in ['ScrLanPeer200','ScrLanClient200','RemasteredMdns200','ScrRoomMap200','ScrMapTransfer201','NearbyProtocol']]
        sources.append(ROOT/'tests/pc-lan202/ScrColorGuest210.java')
        subprocess.run(['javac','--release','8','-d',work,*sources],check=True)
        with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as host:
            host.bind(('127.0.0.1',0))
            host.settimeout(.003)
            cmd = ['java','-cp',str(work),'org.openbw.androidtest.ScrColorGuest210',str(host.getsockname()[1]),str(fixture)]
            guest = subprocess.Popen(cmd,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
            address, key, map_ack, cursor = None, None, False, 0
            requests = []
            replies = {}
            started = time.monotonic()
            try:
                while guest.poll() is None and time.monotonic()-started < 18:
                    try:
                        wire, sender = host.recvfrom(2048)
                        if address is None:
                            address = sender
                            started = time.monotonic()
                        assert sender==address
                        outer = fields(wire)
                        if isinstance(outer.get(2),bytes):
                            if key is None:
                                key = outer[5]^crc64(outer[2])
                            packet = read_proxy(wire,key)[0]
                            if packet.channel==1 and not packet.flags and packet.payload[:4]==bytes.fromhex('4f080000'):
                                assert int.from_bytes(packet.payload[7:11],'little')==fixture.stat().st_size
                                map_ack = True
                            if packet.channel==2 and not packet.flags and packet.payload==COLOR_REQUEST:
                                if packet.sequence not in requests: requests.append(packet.sequence)
                    except socket.timeout:
                        pass
                    if not address: continue
                    elapsed = time.monotonic()-started
                    while cursor<len(rows) and rows[cursor][0]<=elapsed:
                        _,packet = rows[cursor]
                        cursor+=1
                        if requests and packet.channel==2 and not packet.flags and packet.payload==b'\x05':
                            if len(requests)>len(replies) and packet.sequence not in replies:
                                replies[packet.sequence] = COLOR_OVERRIDE if not replies else COLOR_DECISION
                            if packet.sequence in replies:
                                packet=replace(packet,payload=replies[packet.sequence])
                        host.sendto(proxy_data(packet,0x12345678),address)
                try:
                    output = guest.communicate(timeout=2)[0]
                except subprocess.TimeoutExpired:
                    guest.kill()
                    output = guest.communicate()[0]
                if guest.returncode or len(requests)!=2 or list(replies.values())!=[COLOR_OVERRIDE,COLOR_DECISION] or not map_ack:
                    raise AssertionError(f'Color handshake failed requests={requests} replies={replies} map={map_ack}\n{output}')
                print(output.strip())
                print(f'PASS localhost UDP map acknowledgment, guest 670113 turns {requests}, host 680105 and 680113 turns {list(replies)}')
            finally:
                if guest.poll() is None: guest.kill()
                guest.wait()


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('windows_capture',type=Path)
    run(parser.parse_args().windows_capture)
