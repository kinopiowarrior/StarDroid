"""Offline direct-LAN protocol peer for the observed 1.23.10.13515 two-player session.

The transport for this test is provided by the caller. It never opens a network socket.
Reference: SC4J-SCR e7bbdc79, scr-net provider, proxy and LAN capture tests.
"""
from dataclasses import dataclass
import struct


def require(ok, message):
    if not ok:
        raise ValueError(message)


def uvar(n):
    if n < 0 or n >= 1 << 64:
        raise ValueError('Invalid unsigned integer')
    out = bytearray()
    while n >= 128:
        out.append((n & 127) | 128)
        n >>= 7
    out.append(n)
    return bytes(out)


def var_from(data, offset):
    value = 0
    for shift in range(0, 70, 7):
        require(offset < len(data), 'Truncated variable integer')
        byte = data[offset]
        offset += 1
        require(shift < 63 or byte <= 1, 'Oversized variable integer')
        value |= (byte & 127) << shift
        if byte < 128:
            return value, offset
    raise ValueError('Oversized variable integer')


def fields(data):
    require(len(data) <= 2048, 'Game proxy datagram too large')
    out = {}
    pos = 0
    while pos < len(data):
        tag, pos = var_from(data, pos)
        n, wire = tag >> 3, tag & 7
        require(n > 0 and n not in out, 'Invalid or repeated direct-LAN field')
        value, pos = var_from(data, pos)
        if wire == 2:
            require(value <= len(data)-pos, 'Short bytes field')
            value, pos = data[pos:pos+value], pos+value
        elif wire != 0:
            raise ValueError('Unrecognized direct-LAN field encoding')
        out[n] = value
    return out


def encode_fields(items):
    encoded = bytearray()
    for number, value in items:
        if isinstance(value, bytes):
            encoded.extend(uvar((number << 3) | 2) + uvar(len(value)) + value)
        else:
            encoded.extend(uvar(number << 3) + uvar(value))
    return bytes(encoded)


def crc64(payload):
    value = 0
    for byte in payload:
        value ^= byte
        for _ in range(8):
            value = (value >> 1) ^ (0x95AC9329AC4BC9B5 if value & 1 else 0)
    return value


def residue(data):
    first, second = 0, 0
    for byte in reversed(data):
        first = (first + byte) % 255
        second = (second + first) % 255
    return first, second


@dataclass(frozen=True)
class Packet:
    sequence: int
    acknowledged: int
    channel: int
    subtype: int
    sender: int
    flags: int
    payload: bytes

    @classmethod
    def read(cls, raw):
        require(12 <= len(raw) <= 512, 'Unsupported provider packet length')
        length, seq, ack, channel, subtype, sender, flags = struct.unpack_from('<HHH4B', raw, 2)
        require(length == len(raw) and channel <= 2 and residue(raw) == (0, 0), 'Invalid provider packet')
        return cls(seq, ack, channel, subtype, sender, flags, raw[12:])

    def encode(self):
        rest = struct.pack('<HHH4B', 12+len(self.payload), self.sequence, self.acknowledged,
                           self.channel, self.subtype, self.sender, self.flags) + self.payload
        first, second = residue(rest)
        high = 255 - (first + second) % 255
        low = 255 - (first + high) % 255
        return bytes([low, high])+rest


def proxy_data(packet, sender_key, timestamp=0, address=b''):
    inner = bytes(4) + packet.encode()
    values = [(1,1),(2,inner),(5,crc64(inner)^sender_key)]
    if timestamp:
        values.append((9,timestamp))
    values.append((11,address))
    return encode_fields(values)


def read_proxy(data, sender_key):
    outer = fields(data)
    require(outer.get(1)==1 and outer.get(12,1)==1, 'Expected a direct data message')
    inner = outer.get(2)
    require(isinstance(inner,bytes) and inner[:4]==bytes(4), 'Unsupported game proxy service prefix')
    require(outer.get(5)==(crc64(inner)^sender_key), 'Game proxy payload tag differs')
    return Packet.read(inner[4:]), outer.get(9,0), outer.get(11,b'')


def answer_direct_probe(data):
    probe = fields(data)
    require(probe.get(1)==1 and 9 in probe and 11 in probe, 'Expected probe data and timestamp')
    address = fields(probe[11])
    require(address.get(5,0)==0 and 6 in address and 7 in address, 'Only direct IPv4 probes supported')
    reply = encode_fields([(5,0),(6,address[6]),(7,address[7])])
    return encode_fields([(1,1),(3,probe.get(3,0)),(4,probe.get(4,0)),(9,probe[9]),(11,reply),(12,9)])


class JoinHandshake:
    """Generate the narrow, version-1 direct join handshake, with an explicit local nickname."""
    def __init__(self, nickname):
        require(0<len(nickname)<=24 and 0 not in nickname, 'Invalid player name')
        self.name = nickname
        self.state = 'new'

    def start(self):
        require(self.state=='new', 'Already started')
        self.state='requested'
        return Packet(0,1,0,1,255,0,struct.pack('<I',1))

    @staticmethod
    def host_accept(request):
        require(request.channel==0 and request.subtype==1 and request.sender==255
                and request.payload==struct.pack('<I',1),'Unsupported join request')
        return Packet(1,(request.sequence+1)&65535,0,2,0,0,struct.pack('<I',1))

    def accepted(self, answer):
        require(self.state=='requested' and answer.channel==0 and answer.subtype==2
                and answer.sender==0 and answer.payload==struct.pack('<I',1),'Unexpected join response')
        self.state='awaiting-room'
        # The local nickname, empty statistics and empty password are NUL-terminated fields.
        name = self.name + bytes(3)
        ack=(answer.sequence+1)&65535
        return (Packet(1,ack,0,3,255,0,struct.pack('<I',1)), Packet(2,ack,0,7,255,0,name))


class ReplayPeer:
    """Reassemble observed reliable streams and release only paired, ordered gameplay turns."""
    def __init__(self):
        self.by_direction = {}
        self.first = {}
        self.duplicate_count=0
        self.transport_flags={}
        self.complete_turns={}
        self.map_name=None
        self.map_size=None
        self.map_checksum=None
        self.map_ack=False
        self.seed=None
        self.seed_sequence=None
        self.countdown=False
        self.room_size=None
        self.assigned=None
        self.slots={}
        self.sync=[]
        self.actions=[]

    def feed(self, side, packet):
        require(side in ('H','J'),'Unknown trace direction')
        if packet.flags:
            self.transport_flags[packet.flags]=self.transport_flags.get(packet.flags,0)+1
            require(packet.flags in (1,2) and not packet.payload, 'Unsupported non-direct or flagged application message')
            return
        key=(side,packet.channel,packet.sequence)
        if key in self.by_direction:
            earlier=self.by_direction[key]
            require((earlier.payload,earlier.subtype,earlier.sender)==(packet.payload,packet.subtype,packet.sender),
                    'Provider sequence changed after first delivery')
            self.duplicate_count+=1
            return
        self.by_direction[key]=packet
        self.first.setdefault((side,packet.channel),packet.sequence)
        if packet.channel==1:
            self._lobby_message(side,packet.payload)
        if packet.channel==2:
            self.complete_turns.setdefault(packet.sequence,{})[side]=packet.payload

    def _lobby_message(self,side,p):
        require(p,'Empty lobby message')
        if side=='H' and p[0]==0x4a:
            require(len(p)>=5,'Short room dimensions')
            require(len(p)>=7 and p[1:3]==b'\x01\x00','Unsupported room information layout')
            self.room_size=list(struct.unpack_from('<HH',p,3))
        if side=='H' and p[0]==0x49:
            require(len(p)==5,'Invalid local player assignment')
            self.assigned=struct.unpack_from('<I',p,1)[0]
        if p[0]==0x4f:
            require(len(p)>=8 and int.from_bytes(p[1:3],'little')==len(p)-3,'Invalid map announcement length')
            if side=='H' and p[3]==1:
                require(len(p)>=15 and p[-1]==0,'Short map identity')
                self.map_size,self.map_checksum=struct.unpack_from('<II',p,5)
                self.map_name=p[13:-1].decode('ascii')
            if side=='J' and p[3]==0:
                require(len(p)==11,'Invalid matching-map acknowledgement')
                self.map_ack=int.from_bytes(p[7:11],'little')==self.map_size

    def finish(self):
        # Lobby-local 0x05 records occupy turn slots too. The starting seed is a
        # host command; two already-submitted lobby turns may follow it.
        for sequence, both in sorted(self.complete_turns.items()):
            host=both.get('H',b'')
            if host==b'\x3c':
                self.countdown=True
            if host[:1]==b'\x48':
                require(self.countdown and len(host)==13 and self.seed is None,'Invalid seed transition')
                self.seed=int.from_bytes(host[1:5],'little');self.seed_sequence=sequence
            if host[:1]==b'\x3e' and len(host)==6:
                self.slots[host[1]]=tuple(host[2:])
            if all(p[:1]!=b'\x37' for p in both.values()):
                continue
            require(self.seed is not None and self.map_ack and self.assigned==1,'Game turns before setup')
            parsed={}
            for side,p in both.items():
                require(len(p)>=7 and p[0]==0x37,'Short synchronization record')
                parsed[side]=p[:7]
                if len(p)>7:
                    # The reviewed ordinary action is a single remastered extended selection.
                    extra=p[7:]
                    require(extra[0]==0x63 and 2<=len(extra) and extra[1]<=12 and len(extra)==2+4*extra[1],
                            'Unsupported post-sync actions in reference')
                    ids=struct.unpack_from('<'+'I'*extra[1],extra,2)
                    self.actions.append((sequence,side,ids))
            self.sync.append((sequence,parsed))
        # Never infer missing remote inputs from the local player's packet.
        paired=[(q,r) for q,r in self.sync if len(r)==2]
        if paired:
            expected=list(range(paired[0][0],paired[-1][0]+1))
            require([q for q,_ in paired]==expected,'Missing complete turn in comparison window')
        return paired


class PairedTurns:
    """Deliver one update in peer order only when both complete turn payloads are present."""
    def __init__(self, first, senders=('H','J')):
        self.next=first
        self.senders=senders
        self.pending={}

    def submit(self, sender, number, payload):
        require(sender in self.senders,'Unexpected turn owner')
        distance=(number-self.next)&65535
        if distance>=32768:
            return []
        require(distance<64,'Future turn outside direct-LAN window')
        pair=self.pending.setdefault(number,{})
        require(sender not in pair or pair[sender]==payload,'Conflicting peer turn')
        pair[sender]=payload
        ready=[]
        while self.next in self.pending and len(self.pending[self.next])==len(self.senders):
            ordered=self.pending.pop(self.next)
            ready.append((self.next,tuple(ordered[s] for s in self.senders)))
            self.next=(self.next+1)&65535
        return ready


def ready_map_response(offer, *, local_size, local_checksum):
    """Advertise local completion only for a verified matching original MPQ."""
    require(len(offer)>=15 and offer[0]==0x4f and offer[3]==1 and offer[-1]==0, 'Unsupported map offer')
    require(struct.unpack_from('<H',offer,1)[0]==len(offer)-3,'Invalid map offer length')
    size,checksum=struct.unpack_from('<II',offer,5)
    require((local_size,local_checksum)==(size,checksum),'Original map does not match advertised identity')
    # Status, transfer id, owner's player number, complete flag and available byte count.
    status=bytes((0,offer[4],0,1))+struct.pack('<I',size)
    return bytes((0x4f,))+struct.pack('<H',len(status))+status


def game_turn(sync_command, selected_tags=()):
    """Construct an ordinary SCR turn from the simulation's Sync and retail-tagged selections."""
    require(len(sync_command)==7 and sync_command[0]==0x37,'Missing seven-byte retail simulation Sync')
    require(len(selected_tags)<=12 and all(0<tag<2**32 for tag in selected_tags),'Invalid extended selection')
    if not selected_tags:
        return sync_command
    return sync_command+bytes((0x63,len(selected_tags)))+struct.pack('<'+'I'*len(selected_tags),*selected_tags)
