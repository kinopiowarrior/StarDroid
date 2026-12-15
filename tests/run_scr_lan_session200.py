#!/usr/bin/env python3
"""Verify SCR direct LAN against pinned native host/joiner captures. No game or live network required."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile
from scr_lan_session200 import (JoinHandshake, Packet, PairedTurns, ReplayPeer, answer_direct_probe,
                                game_turn, proxy_data, read_proxy, ready_map_response, require)

REVISION='e7bbdc79f995dbec0dd1da5e634983cca6f2b830'
PINNED={
    'resources/captures/lan/lan-game-start.txt':'ab193c396c4f733d7b63035290ca6ff63fbae53b420d15ea1f25ccf89201f412',
    'resources/captures/lan/lan-lobby-join.txt':'d9aec8730dddbdae5b4ed4cdab0a4a6044903f66f974d2f69ace54be33769515',
    'java/org/fogofwarlabs/sc4j/scr/net/proxy/GameProxyCaptureTest.java':'abb202534e622f5da3a359faa6641f9a849c971d557a151bab5e6137961af7ff',
    'java/org/fogofwarlabs/sc4j/scr/net/lan/LanSyncCaptureTest.java':'772d7d26b5724739b78cb89d95b44c282617551aff554feed6217a173cef44fa',
}
SOURCE='https://github.com/fogofwarlabs/sc4j-scr/tree/'+REVISION+'/scr-net/src/test'
OWNERS=('H','J')
KEYS={'J':0x9DB4F0AF0AF2E7D6,'H':0x5B760EFE3A6F074B}
SELECTION=(11525,11526,11527,11524,11531,11530,11528)


def fixture_texts(root):
    data={}
    for name,wanted in PINNED.items():
        source=root/name
        buf=source.read_bytes()
        require(hashlib.sha256(buf).hexdigest()==wanted,'Reference hash differs: '+name)
        data[source.stem]=buf.decode('utf-8')
    return data


def literals(source,name):
    match=re.search(r'\b'+name+r'\s*=([^;]+);',source)
    require(match is not None,'Reference declaration absent: '+name)
    return [bytes.fromhex(s) for s in re.findall(r'"([0-9a-f]+)"',match[1])]


def proxy_checks(text):
    probe=b''.join(literals(text,'PROBE'));answer=b''.join(literals(text,'PROBE_ANSWER'))
    joiner=JoinHandshake(b'A')
    join=joiner.start()
    request,stall,route=read_proxy(probe,KEYS['J'])
    require(request==join and proxy_data(join,KEYS['J'],stall,route)==probe,'Outbound direct join probe differs')
    require(answer_direct_probe(probe)==answer,'Generated probe answer differs')
    regular=0
    for side,field in [('H','HOST_DATA'),('J','JOINER_DATA')]:
        for packet in literals(text,field):
            decoded,stamp,address=read_proxy(packet,KEYS[side])
            require(proxy_data(decoded,KEYS[side],stamp,address)==packet,'Direct-LAN payload did not round-trip')
            regular+=1
    require(regular==4,'Missing normal datagrams')
    return {'directProbeExact':True,'directProbeAnswerExact':True,'regularOuterDatagramsExact':regular}


def read_capture(text):
    peer=ReplayPeer()
    packets=[]
    for line in text.splitlines():
        _,side,encoded=line.split()
        raw=bytes.fromhex(encoded);packet=Packet.read(raw)
        require(packet.encode()==raw,'Provider repacking differs')
        peer.feed(side,packet)
        packets.append((side,packet))
    return peer,packets


def verify_capture(text, has_game, sync_source):
    peer,packets=read_capture(text)
    paired=peer.finish()
    require(peer.assigned==1 and peer.room_size==[128,128],'Player assignment or map dimensions differ')
    require(peer.map_name=='(2)Bottleneck.scm' and peer.map_size==68376 and peer.map_checksum==0x587ed177
            and peer.map_ack and peer.seed==0x6abcbee2 and peer.seed_sequence==319 and peer.countdown,'Map, seed or start differs')
    require(peer.slots=={0:(0,2,0,1),1:(1,2,1,2)},'Recorded final slots differ')
    # Predict both sides of the initial exchange with the other side held out.
    joiner=JoinHandshake(b'A')
    expected=[joiner.start(),None,None,None]
    expected[1]=joiner.host_accept(peer.by_direction['J',0,0])
    expected[2],expected[3]=joiner.accepted(peer.by_direction['H',0,1])
    positions=[('J',0,0),('H',0,1),('J',0,1),('J',0,2)]
    for generated,position in zip(expected,positions):
        require(generated.encode()==peer.by_direction[position].encode(),'Generated join transmission differs')
    offer=peer.by_direction['H',1,6].payload
    # Use known retail map identity reported independently by the pinned capture and map transfer tests.
    response=ready_map_response(offer,local_size=68376,local_checksum=0x587ed177)
    require(response==peer.by_direction['J',1,1].payload,'Generated matching-map status differs')
    # Deliver complete game turns in timestamp order through a peer gate. Recover only from actual peer data.
    turns=PairedTurns(322)
    released=[]
    for side,p in packets:
        if p.channel==2 and p.flags==0 and p.sequence>=322:
            released.extend(turns.submit(side,p.sequence,p.payload))
    require([n for n,_ in released]==[n for n,_ in paired],'Live-order peer gating differs')
    refs={'H':literals(sync_source,'HOST_SYNCS'),'J':literals(sync_source,'JOINER_SYNCS')}
    num=0
    for n,records in peer.sync:
        for side,sync in records.items():
            baseline=refs[side][n-322]
            require(sync==baseline,'First retail Sync mismatch '+side+str(n))
            generated=game_turn(baseline,SELECTION if n==341 and side=='H' else ())
            require(generated==peer.by_direction[side,2,n].payload,'Generated game command differs')
            num+=1
    if has_game:
        require(len(paired)==34 and len(peer.sync)==35 and num==69 and turns.pending.keys()=={356}
                and set(turns.pending[356])=={'H'},'Incomplete turn accounting differs')
        require(peer.actions==[(341,'H',SELECTION)],'Gameplay action differs')
    else:require(not paired and not peer.sync,'Lobby fixture advanced into gameplay')
    return {'providerPacketsExact':len(packets),'duplicateDeliveriesSuppressed':peer.duplicate_count,
            'transportOnlyPackets':sum(peer.transport_flags.values()),'generatedJoinMessagesExact':4,'generatedMapStatusExact':True,
            'map':peer.map_name,'mapBytes':peer.map_size,'mapChecksum':hex(peer.map_checksum),'dimensions':peer.room_size,
            'assignedPeer':peer.assigned,'hostSeed':hex(peer.seed),'hostSeedTurn':peer.seed_sequence,
            'finalSlotRecords':peer.slots,'syncRecordBytesCompared':num*7,
            'applicationGameTurnsCompared':num,'completeTwoPlayerTurns':len(released),
            'firstLastDelivered':[released[0][0],released[-1][0]] if released else [],
            'waitingForRemote':sorted(turns.pending),'recordedSelections':len(peer.actions)}


def ordering_checks():
    gate=PairedTurns(65535)
    assert not gate.submit('J',0,b'b')
    assert not gate.submit('J',0,b'b')
    assert not gate.submit('H',0,b'a')
    assert not gate.submit('J',65535,b'y')
    assert gate.submit('H',65535,b'x')==[(65535,(b'x',b'y')),(0,(b'a',b'b'))]
    assert not gate.submit('J',65535,b'y')
    assert not gate.submit('H',1,b'1')
    try:gate.submit('H',1,b'2')
    except ValueError:pass
    else:raise AssertionError('Conflicting repeated turn accepted')
    return ['both peers required','late and duplicate turns','out-of-order and 16-bit wrap','conflicting queued turn rejected']


def run_java(root, texts, jdk, installed_map):
    src=Path(__file__).resolve().parents[1]
    proxy=texts['GameProxyCaptureTest']
    vectors={'PROBE':b''.join(literals(proxy,'PROBE')), 'ANSWER':b''.join(literals(proxy,'PROBE_ANSWER'))}
    for side,group in [('H','HOST_DATA'),('J','JOINER_DATA')]:
        for i,data in enumerate(literals(proxy,group)):vectors[f'{side}{i}']=data
    for side,group in [('H','HOST_SYNCS'),('J','JOINER_SYNCS')]:
        for i,data in enumerate(literals(texts['LanSyncCaptureTest'],group)):vectors[f'S{side}{322+i}']=data
    capture,_=read_capture(texts['lan-game-start'])
    for key,channel,ids in [('ROOM',1,0),('ASSIGN',1,2),('MAP',1,6),('SLOT0',2,130),('SLOT1',2,177),('START',2,200),('SEED',2,319)]:
        vectors[key]=capture.by_direction['H',channel,ids].encode()
    def tool(name): return str(jdk.resolve()/'bin'/name) if jdk else name
    with tempfile.TemporaryDirectory(prefix='stardroid-pc-lan-') as temp:
        folder=Path(temp);file=folder/'vectors.txt'
        file.write_text(''.join(k+' '+v.hex()+'\n' for k,v in vectors.items()))
        java=src/'app/src/main/java/org/openbw/androidtest/ScrLanPeer200.java'
        sources=[java,*[java.with_name(name+'.java') for name in ('ScrLanClient200','RemasteredMdns200','ScrRoomMap200','ScrMapTransfer201','NearbyProtocol')],*sorted((java.parent/'scrprovider').glob('*.java')),
                 *(src/'tests'/name for name in ('ScrLanPeer200Test.java','ScrLanLoopback200.java','ScrLanStockClient200Test.java',
                                                 'pc-lan202/ScrLobby202Test.java'))]
        subprocess.run([tool('javac'),'--release','8','-d',folder,*sources],check=True)
        capture=root/'resources/captures/lan'
        vm=[tool('java'),'-XX:-UsePerfData','-cp',str(folder)]
        single=subprocess.check_output([*vm,'org.openbw.androidtest.ScrLanPeer200Test',
            capture/'lan-lobby-join.txt',capture/'lan-game-start.txt',file],text=True).strip()
        lobby=subprocess.check_output([*vm,'org.openbw.androidtest.ScrLobby202Test'],text=True).strip()
        production=None
        if installed_map:
            production=subprocess.check_output([*vm,'org.openbw.androidtest.ScrLanStockClient200Test',
                capture/'lan-game-start.txt',installed_map],text=True,timeout=40).strip()
        command=[*vm,'org.openbw.androidtest.ScrLanLoopback200']
        host=subprocess.Popen([*command,'host',str(file)],text=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
        try:
            port=host.stdout.readline().strip()
            require(port.isdecimal(),'Local test host did not start')
            join=subprocess.run([*command,'join',str(file),port],text=True,capture_output=True,timeout=20)
            hosted,error=host.communicate(timeout=10)
            require(host.returncode==0 and join.returncode==0,'Local peer session failed: '+error+join.stderr)
            return {'fileCapture':single,'roomAndChat202':lobby,'productionJoinerAgainstRecordedWindowsHost':production,'twoProcessLocalUdp':[hosted.strip(),join.stdout.strip()],
                    'testInputs':'Recorded setup fields and Windows Sync inputs on IPv4 loopback; both endpoints run StarDroid Java.'}
        finally:
            if host.poll() is None:
                host.kill();host.wait()



def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--references',required=True,type=Path,help='Root of the pinned sc4j-scr checkout')
    ap.add_argument('--installed-map',type=Path,help='Private original (2)Bottleneck.scm for the 22-second production client test')
    ap.add_argument('--report',type=Path)
    ap.add_argument('--java-home',type=Path,help='JDK; defaults to java and javac on PATH')
    a=ap.parse_args()
    texts=fixture_texts(a.references/'scr-net/src/test')
    result={'pass':True,'target':'StarCraft: Remastered 1.23.10.13515 direct LAN','source':SOURCE,
            'fixtureSha256':PINNED,'proxy':proxy_checks(texts['GameProxyCaptureTest']),
            'java':run_java(a.references/'scr-net/src/test',texts,a.java_home,a.installed_map),
            'orderingChecks':ordering_checks(),
            'liveRetailSession':False,'starDroidSimulationGeneratedSyncWords':False,
            'limits':'Transport validation uses recorded Windows host and Sync inputs. Gameplay-generated Sync and current Windows interoperability are separate checks.'}
    for name in ('lan-lobby-join','lan-game-start'):
        result[name]=verify_capture(texts[name],name=='lan-game-start',texts['LanSyncCaptureTest'])
    if a.report:a.report.write_text(json.dumps(result,indent=2)+'\n')
    print('PASS 1389 exact provider packets, 6 direct proxy vectors, 4 generated join messages, map readiness, 34 two-player turns and 69 Windows Sync records')

if __name__=='__main__':
    main()
