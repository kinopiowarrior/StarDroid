#!/usr/bin/env python3
"""Create the two original, CC0 StarDroid UMS feature laboratories.

Only scenario data is generated. No original game archives or artwork are read.
The output is deterministic and the same files are shipped as playable examples.
"""
from pathlib import Path
import argparse, hashlib, json, struct
from create_ums_fixtures89 import chunk, strings, unit, condition, action, trigger, mpq
ROOT = Path(__file__).resolve().parents[1]


def settings(names, add_text):
    data = bytearray([1] * 228 + [0] * (4168 - 228))
    # Complete ordinary stats for renamed units; names in UNIx require the
    # default-settings bit to be off. The Pylon's 48-frame build is intentional.
    stats = {0:(40,0,0,360,50,0), 64:(20,20,0,300,50,0),
             72:(300,150,4,2100,350,250), 106:(30000,0,1,1800,400,0), 156:(200,200,0,48,100,0)}
    for typ, name in names.items():
        hp, shields, armor, build, minerals, gas = stats[typ]
        data[typ] = 0
        struct.pack_into('<I',data,228+typ*4,hp*256)
        struct.pack_into('<H',data,1140+typ*2,shields)
        data[1596+typ] = armor
        for offset,value in ((1824,build),(2280,minerals),(2736,gas),(3192,add_text(name))):
            struct.pack_into('<H',data,offset+typ*2,value)
    # Gauss Rifle, Fusion Cutter and Particle Beam are the weapons belonging
    # to renamed Marine/Probe types. Carrier/Pylon have no directly firing gun.
    struct.pack_into('<H',data,3648,6)
    struct.pack_into('<H',data,3648+62*2,5)
    return {'UNIx': bytes(data), 'PUNI':bytes([1]*5700),
            'UPGx': bytes([1]*61+[0]*(794-61)), 'TECx':bytes([1]*44+[0]*(396-44)),
            'PUPx':bytes([3]*(12*61)+[0]*(12*61)+[3]*61+[0]*61+[1]*(12*61)),
            'PTEx':bytes([1]*(12*44)+[0]*(12*44)+[1]*44+[0]*44+[1]*(12*44))}


def scenario(kind):
    texts = []
    def text(value):
        texts.append(value); return len(texts)
    title = 'StarDroid UMS ' + ('Names Text Carrier Lab' if kind=='presentation' else 'Lights Stacking Lab')
    title_id = text(title)
    desc_id = text('Original CC0-1.0 StarDroid diagnostic scenario. Play in Use Map Settings. No win or loss condition.')
    forces = [text(x) for x in ('Tester','Target','Unused','Unused')]
    s = {'VER ':struct.pack('<H',205),'TYPE':b'RAWB','DIM ':struct.pack('<HH',32,32),
         'ERA ':struct.pack('<H',5),'OWNR':bytes([6,0,0,0,0,0,5,0,0,0,0,7]),
         'SIDE':bytes([2,1,1,1,1,1,1,1,1,1,1,7]),
         'SPRP':struct.pack('<HH',title_id,desc_id),
         'FORC':bytes([0,2,2,2,2,2,1,2])+struct.pack('<4H',*forces)+bytes([0]*4),
         'VCOD':bytes(1040),'MTXM':struct.pack('<H',58)*(32*32),'THG2':b'',
         'MASK':bytes([255])*(32*32),'COLR':bytes(range(8)),'UPRP':bytes(1280)}
    loc = bytearray(255*20)
    bounds = {1:(160,144,720,560),2:(528,176,720,336),3:(416,416,608,608),64:(0,0,1024,1024)}
    for n,box in bounds.items(): struct.pack_into('<4IHH',loc,(n-1)*20,*box,0,0)
    s['MRGN'] = bytes(loc)
    common = [action(26,value=10000,modifier=7),action(26,unit=1,value=10000,modifier=7)]
    if kind == 'presentation':
        s.update(settings({0:'Café Test Marine',72:'Interceptor Test Carrier',106:'Carrier Target'},text))
        objective = text('Select the Carrier: Attack should glow while its Interceptors hit the Command Center.\nSelect the Marine: its name should read Café Test Marine.\nREFRESH A and B alternate every 2 seconds; old lines should clear.\nNo victory or defeat: leave through the game menu.')
        intro = text('UMS NAMES / TEXT / CARRIER LAB\nSelect the Carrier or Marine.\nRead Mission Objectives for the checks.')
        refresh_a = text('\n'*12+'\x07REFRESH A\nOnly this A message should remain.\nCarrier is attacking with Interceptors.')
        refresh_b = text('\n'*12+'\x10REFRESH B\nThe earlier A message should be gone.\nCustom unit names remain after refresh.')
        placed = [(72,0,352,256),(0,0,288,464),(106,6,608,256)]
        start = common+[action(12,text=objective),action(9,text=intro,flags=4),
                        action(53,location=64,unit=72,value=4,modifier=0),
                        action(46,location=1,unit=72,value=2,modifier=0),
                        action(10,location=1)]
        repeated = [action(49,location=64,group=6,unit=106,value=100),
                    action(9,text=refresh_a,flags=4),action(4,time=2016),
                    action(9,text=refresh_b,flags=4),action(4,time=2016),action(3)]
        tr = [trigger([condition(22)],start),trigger([condition(12,count=8)],repeated)]
    else:
        s.update(settings({64:'Stacking Probe',156:'Stacking Target'},text))
        objective = text('Select the Probe before the lights go out.\nLights switch OFF for 10 seconds and ON for 10 seconds.\nWhile OFF, keep the Probe selected and build a Pylon over the center Pylon.\nPylons build quickly in this lab. Lights ON reveals the result.\nNo victory or defeat: leave through the game menu.')
        on_text = text('\n'*12+'\x07LIGHTS ON - 10 seconds\nSelect the Probe now.\nRemember the center Pylon position.')
        off_text = text('\n'*12+'\x08LIGHTS OFF - 10 seconds\nKeep the Probe selected.\nBuild a Pylon over the old center Pylon.')
        placed = [(64,0,512,624),(156,0,512,512)]
        on = int.from_bytes(b'+Vi0','little'); off = int.from_bytes(b'-Vi0','little')
        start = common+[action(12,text=objective),action(10,location=3)]
        repeated = [action(15,value=on),action(9,text=on_text,flags=4),action(4,time=10080),
                    action(15,value=off),action(9,text=off_text,flags=4),action(4,time=10080),action(3)]
        tr = [trigger([condition(22)],start),trigger([condition(22)],repeated)]
    s['UNIT'] = b''.join(unit(*u,i+1) for i,u in enumerate(placed))
    s['TRIG'] = b''.join(tr)
    s['STR '] = strings(texts)
    return b''.join(chunk(k,v) for k,v in s.items())


def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,default=ROOT/'app/src/main/assets/ums')
    p.add_argument('--update-manifest',action='store_true');args=p.parse_args()
    args.output_dir.mkdir(parents=True,exist_ok=True);entries=[]
    for kind,file,title,summary in [
        ('presentation','StarDroid_UmsNamesTextCarrierLab.scx','StarDroid UMS Names Text Carrier Lab','Custom names, repeated text clearing and Carrier attack-button feedback.'),
        ('lights','StarDroid_UmsLightsStackingLab.scx','StarDroid UMS Lights Stacking Lab','Timed self-vision toggles and ordinary Probe/Pylon stacking practice.')]:
        wire=mpq(scenario(kind));path=args.output_dir/file;path.write_bytes(wire)
        entries.append({'id':'stardroid-ums-'+kind+'-lab-v1','title':title,'version':'1','filename':file,
            'author':'StarDroid project','license':'CC0-1.0','licenseUrl':'https://creativecommons.org/publicdomain/zero/1.0/',
            'licenseFile':'LICENSE-CC0-1.0.txt','sourceUrl':'https://github.com/kinopiowarrior/StarDroid',
            'projectUrl':'https://github.com/kinopiowarrior/StarDroid','sha256':hashlib.sha256(wire).hexdigest(),
            'bytes':len(wire),'playersMin':1,'playersMax':1,'summary':summary,'original':True,'modified':False})
    if args.update_manifest:
        manifest=args.output_dir/'manifest.json';content=json.loads(manifest.read_text())
        content['maps']=[e for e in content['maps'] if not e.get('id','').startswith('stardroid-ums-')]+entries
        manifest.write_text(json.dumps(content,ensure_ascii=False,indent=2)+'\n')
    print(json.dumps(entries,indent=2))

if __name__=='__main__': main()
