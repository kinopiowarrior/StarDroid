#!/usr/bin/env python3
"""Generate original, freely redistributable UMS regression scenarios.

No map or game archive is read. Tileset/tile/unit identifiers refer to game data
supplied separately by the player. The generated scenario content is CC0-1.0.
"""
from pathlib import Path
import argparse, hashlib, json, struct, sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from rebuild_mission_mpq import cipher, hash_name

def chunk(name, data):
    return name.encode('ascii') + struct.pack('<I', len(data)) + data

def strings(values):
    data = bytearray(struct.pack('<H', len(values)) + bytes(2 * len(values)))
    for i, value in enumerate(values):
        struct.pack_into('<H', data, 2 + 2 * i, len(data))
        data.extend(value.encode('utf-8') + b'\0')
    return bytes(data)

def unit(typ, owner, x, y, serial, hp=100, shields=100, energy=100):
    data = bytearray(36)
    struct.pack_into('<IHHH', data, 0, serial, x, y, typ)
    struct.pack_into('<H', data, 14, 2 | 4 | 8)
    data[16:20] = bytes([owner, hp, shields, energy])
    return bytes(data)

def condition(typ, *, location=0, group=13, count=0, unit=0, comparison=0, extra=0):
    return struct.pack('<IIIHBBBBH', location, group, count, unit, comparison, typ, extra, 0, 0)

def action(typ, *, location=0, text=0, sound=0, time=0, group=13, value=0, unit=0, modifier=0, flags=0):
    return struct.pack('<6IH3BxH', location, text, sound, time, group, value, unit, typ, modifier, flags, 0)

def trigger(conditions, actions, owners=(0,)):
    assert len(conditions) <= 16 and len(actions) <= 64
    data = bytearray(2400)
    for i, entry in enumerate(conditions): data[20*i:20*(i+1)] = entry
    for i, entry in enumerate(actions): data[320+32*i:320+32*(i+1)] = entry
    for owner in owners: data[2372+owner] = 1
    return bytes(data)

def defaults():
    # Fully explicit standard Brood War settings sections, independently built.
    unit_settings = bytearray([1] * 228 + [0] * (4168 - 228))
    # A custom Marine: 250 HP, armor 3, 25-frame training, 17/9 cost and custom name.
    unit_settings[0] = 0
    struct.pack_into('<I', unit_settings, 228, 250 * 256)
    unit_settings[228 + 228*4 + 228*2] = 3
    at = 228 + 228*4 + 228*2 + 228
    for offset, value in [(0,25),(228*2,17),(228*4,9),(228*6,9)]:
        struct.pack_into('<H', unit_settings, at + offset, value)
    struct.pack_into('<H', unit_settings, 3648, 30)  # Gauss rifle base damage.
    available = bytearray([1] * 5700)
    available[0] = 0
    available[12*228+228] = 0  # P1 Marine uses its disabled player setting.
    upgrades = bytearray([0] * (12*61*2) + [3]*61 + [0]*61 + [1]*(12*61))
    upgrades[7] = 3
    upgrades[12*61+7] = 2
    upgrades[12*61*2+61*2+7] = 0
    tech = bytearray([1]*(12*44) + [0]*(12*44) + [1]*44 + [0]*44 + [1]*(12*44))
    tech[0] = 0
    tech[12*44] = 1
    tech[12*44*2+44*2] = 0
    return {'UNIx':bytes(unit_settings), 'PUNI':bytes(available),
            'UPGx':bytes([1]*61+[0]*(794-61)), 'TECx':bytes([1]*44+[0]*(396-44)),
            'PUPx':bytes(upgrades), 'PTEx':bytes(tech)}

def scenario(kind):
    settings = kind.startswith('settings')
    title = 'StarDroid UMS ' + ('Settings Lab' if settings else 'Defense Lab')
    texts = [title, 'Original UMS compatibility fixture. CC0-1.0. No game assets included.',
             'Defenders', 'Waves', 'Rescue', 'Unused',
             'Hold the line until the countdown ends. Moving the Probe to the east beacon loses.',
             'Waves defeated', 'Veteran Marine']
    sections = {'VER ':struct.pack('<H',205), 'TYPE':b'RAWB', 'DIM ':struct.pack('<HH',64,64),
                'ERA ':struct.pack('<H',5), 'OWNR':bytes([6,6,0,0,0,0,5,3,0,0,0,7]),
                'SIDE':bytes([1,2,1,1,1,1,0,2,1,1,1,7]), 'STR ':strings(texts),
                'SPRP':struct.pack('<HH',1,2),
                'FORC':bytes([0,0,3,3,3,3,1,2])+struct.pack('<4H',3,4,5,6)+bytes([2|4|8,0,0,0]),
                'VCOD':bytes(1040), 'MTXM':struct.pack('<H',58)*(64*64), 'THG2':b'',
                'MASK':bytes([0xff])*(64*64), 'COLR':bytes(range(8)), 'UPRP':bytes(1280)}
    sections.update(defaults())
    # Trigger-created Wraiths use a real non-default UPRP record. Delaying their
    # creation below exercises restored property data during replay and saves.
    properties=bytearray(1280)
    struct.pack_into('<HH4BIHHI',properties,0,16,2|8,0,50,100,25,0,0,16,0)
    sections['UPRP']=bytes(properties)
    if kind == 'settings-human-only':
        owners=bytearray(sections['OWNR']);owners[6]=0;sections['OWNR']=bytes(owners)
    if kind == 'settings-neutral-computer':
        sides=bytearray(sections['SIDE']);sides[6]=4;sections['SIDE']=bytes(sides)
    if kind == 'settings-neutral-human':
        sides=bytearray(sections['SIDE']);sides[0]=3;sections['SIDE']=bytes(sides)
    if kind == 'settings-user-select':
        sides=bytearray(sections['SIDE']);sides[0]=5;sections['SIDE']=bytes(sides)
    locations = bytearray(255*20)
    for index, bounds in [(0,(448,960,512,1088)),(1,(1232,960,1296,1088)),
                          (2,(1664,1344,1792,1472)),(63,(0,0,2048,2048))]:
        struct.pack_into('<4IHH',locations,index*20,*bounds,0,0)
    sections['MRGN'] = bytes(locations)
    placed = [(0,0,1280,768),(64,0,1408,1408),(65,1,1536,768),(0,6,512,512),(65,7,1792,1792)]
    if kind == 'settings-human-only':placed=[u for u in placed if u[1]!=6]
    if kind == 'settings-user-select':placed.append((214,0,1280,768))
    if not settings:
        placed += [(156,0,992,1024),(162,0,864,928),(162,0,864,1120),
                   (162,0,1120,928),(162,0,1120,1120)]
    # Deliberately no start locations: UMS heroes/defenses must remain launchable.
    sections['UNIT'] = b''.join(unit(*u, i+1, hp=80 if i==0 else 100) for i,u in enumerate(placed))
    init = [action(12,text=7), action(26,value=1234,modifier=7), action(26,unit=1,value=321,modifier=7),
            action(45,unit=227,value=10,modifier=7)]
    triggers = [trigger([condition(22)],init,owners=(18,))]
    if settings:
        # Current-player counters, preserved triggers and wait continuations.
        triggers += [trigger([condition(22)],[action(45,unit=226,value=1,modifier=8),action(4,time=504),
                      action(45,unit=225,value=1,modifier=8),action(3)],owners=(18,))]
        triggers += [trigger([condition(12,count=3)],
                      [action(11,location=1,unit=8,value=1,modifier=1)],owners=(18,))]
    else:
        triggers[0] = trigger([condition(22)],init+[action(14,time=90,modifier=7),action(20,text=8,unit=0)],owners=(18,))
        for seconds in (2,8,14,20,26):
            triggers.append(trigger([condition(12,count=seconds)],
                [action(44,location=1,group=6,unit=37,modifier=8),
                 action(46,location=1,group=6,unit=37,value=2,modifier=0)]))
        triggers += [trigger([condition(1,count=0,comparison=1),condition(15,group=6,unit=37,count=40)],
                             [action(1)],owners=(18,)),
                     trigger([condition(3,location=3,unit=64,count=1)], [action(2)],owners=(18,))]
    sections['TRIG'] = b''.join(triggers)
    return b''.join(chunk(tag,data) for tag,data in sections.items())

def mpq(chk):
    # Single uncompressed, sector-addressed CHK file; MPQ metadata is generated.
    name = 'staredit\\scenario.chk'; hashes = bytearray(b'\xff'*128)
    struct.pack_into('<IIHHI',hashes,(hash_name(name,0)%8)*16,hash_name(name,1),hash_name(name,2),0,0,0)
    parts = [chk[i:i+4096] for i in range(0,len(chk),4096)]; offsets=[4*(len(parts)+1)]
    for part in parts: offsets.append(offsets[-1]+len(part))
    wire=struct.pack('<'+'I'*len(offsets),*offsets)+b''.join(parts)
    block=struct.pack('<4I',176,len(wire),len(chk),0x80000200)
    return (struct.pack('<4sIIHHIIII',b'MPQ\x1a',32,176+len(wire),0,3,32,160,8,1)
            +cipher(hashes,hash_name('(hash table)',3),True)
            +cipher(block,hash_name('(block table)',3),True)+wire)

def main():
    parser=argparse.ArgumentParser();parser.add_argument('--output-dir',type=Path,default=ROOT/'build-native/ums89-fixtures')
    args=parser.parse_args();args.output_dir.mkdir(parents=True,exist_ok=True);entries=[]
    for kind in ('settings','defense','settings-human-only','settings-neutral-computer','settings-neutral-human','settings-user-select'):
        chk=scenario(kind);path=args.output_dir/('ums89-'+kind+'.scx');archive=mpq(chk)
        # Parallel replay tests may have an identical fixture open on Windows.
        if not path.exists() or path.read_bytes()!=archive:path.write_bytes(archive)
        (args.output_dir/('ums89-'+kind+'.chk')).write_bytes(chk)
        entries.append({'file':path.name,'kind':kind,'bytes':path.stat().st_size,'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'license':'CC0-1.0','original':True})
    (args.output_dir/'fixtures.json').write_text(json.dumps(entries,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(entries,indent=2))

if __name__=='__main__':main()
