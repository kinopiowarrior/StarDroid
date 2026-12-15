#!/usr/bin/env python3
"""Build the original CC0 Dead Man's Orbit EUD poker-defense map.

Python standard library only. No game archive, extracted art, private helper or
engine patch is required. Four ordinary human slots cooperate against the House.
"""
from __future__ import annotations
import argparse, hashlib, json, struct, zlib
from pathlib import Path
from orbit_layout118 import terrain_bytes, layout_contract, decorative_bytes

TITLE="Dead Man's Orbit - Poker Defense"
RANK_NAMES=('HIGH CARD','PAIR','TWO PAIR','THREE OF A KIND','STRAIGHT','FLUSH','FULL HOUSE','FOUR OF A KIND','STRAIGHT FLUSH','ROYAL FLUSH')
RANK_CHARS='23456789TJQKA'; SUIT_CHARS='HDCS'
P=dict(messageTicks=193,category=210,redraws=211,prepared=212,committed=213,active=214,pairs=215,trips=216,drawIndex=217,candidate=218,stage=219,flush=220,straight=221,inputLock=222,holdCount=223,commitStage=224,plan=225,quads=226,royal=227)
G=dict(phase=100,wave=101,ticks=102,active=103,ready=104,raisers=105,rule=106,hull=107,waveLeaks=108,challenge=109,initialized=110,step=111,spawned=112,announce=113,runFrames=114,cleanup=115)
BANK=7; ENEMY=6; DEALER=15; CORE=156
TICKS_PER_SECOND=8; PREP_SECONDS=60; EARLY_SECONDS=12; BATTLE_SECONDS=90
PREP=PREP_SECONDS*TICKS_PER_SECOND; EARLY=EARLY_SECONDS*TICKS_PER_SECOND; BATTLE=BATTLE_SECONDS*TICKS_PER_SECOND
LOC_ALL=1; LOC_CORE=2; LOC_LEAK=3; LOC_ARENA=4
LOC_PORTAL=[70+i for i in range(4)]; LOC_ARMY=[80+i for i in range(4)]
# Every combat type is below100. Reserved per-human counter IDs are never killed units.
ARMIES={0:[(0,3)],1:[(32,2),(0,3)],2:[(3,4)],3:[(38,5)],4:[(66,4)],5:[(68,3)],6:[(5,3),(3,2)],7:[(20,2)],8:[(78,2),(34,2)],9:[(28,1),(76,1)]}
ARMY_TYPES=sorted({u for army in ARMIES.values() for u,n in army}|{0,32,3,34,30})
# type: (HP, shields, armor, visible role)
UNIT_STATS={0:(110,0,1,'High Card - Deckhand'),32:(190,0,2,'Pair - Pit Crew'),3:(260,0,2,'Two Pair - Crossfire'),38:(190,0,1,'Trips - Card Shark'),66:(300,100,2,'Straight - Railgun'),68:(80,600,3,'Flush - Jackpot'),5:(300,0,2,'Full House - Heavy House'),30:(300,0,2,'Full House - Siege House'),20:(600,0,3,'Four of a Kind - Wild Ace'),78:(700,400,3,'Straight Flush - Royal Guard'),34:(150,0,1,'Hearts - Field Medic'),28:(1500,0,4,'Royal Flush - Crownship'),76:(120,1400,4,'Royal Flush - Sovereign'),15:(1000,0,0,'DEALER - move onto table pads'),156:(20000,20000,10,'THE VAULT - protect shared Hull'),194:(1000,0,0,'YOUR TABLE'),195:(1000,0,0,'HOLD - cards 1-5, left to right'),196:(1000,0,0,'DEAL / REDRAW'),197:(1000,0,0,'PLAY HAND'),198:(1000,0,0,'PLAN: SAFE / RAISE / REPAIR'),37:(80,0,0,'Debt Collector'),39:(900,0,2,'Bouncer'),43:(180,0,0,'Air Mail'),53:(1600,0,2,'The Card Shark'),48:(3500,0,3,'The Bouncer'),55:(3000,0,2,'The Auditor'),54:(4000,0,3,'The House')}
# Original fixed weapon indices; current rule writes the same value for all seats.
PLAYER_WEAPONS={0:(12,15),25:(18,22),7:(28,22),8:(24,22),38:(24,15),66:(46,30),70:(65,20),11:(65,30),27:(95,45),1:(75,15),67:(100,22),23:(100,22),24:(100,22),71:(125,18)}
ENEMY_WEAPONS={35:(8,8),40:(20,15),48:(10,30),39:(24,15),41:(35,15),49:(24,30),36:(22,8)}
BOSS_TYPES={6:48,12:55,18:53,24:54}
RULE_NAMES=('OPEN TABLE','CROSSFIRE','AIR MAIL','OVERCLOCK')
HUD_ROWS=(3,4,5)
HUD_HEADER="\x03ORBIT W:01/24 HULL:40 PLAN:SAFE   "
HUD_CARDS='1:--  2:--  3:--  4:--  5:--  | '+'DRAW TO DEAL'.ljust(18)
HUD_DETAIL='DRAW:0/2 NEXT:2 | '+'BETTING OPEN TABLE'.ljust(22)


def chunk(tag,data): return tag.encode('ascii')+struct.pack('<I',len(data))+data

def cond(typ, *, location=0, group=13, count=0, unit=0, comparison=0, extra=0):
    return struct.pack('<IIIHBBBBH',location,group,count&0xffffffff,unit,comparison,typ,extra,0,0)

def act(typ, *, location=0,text=0,sound=0,time=0,group=13,value=0,unit=0,modifier=0,flags=0):
    return struct.pack('<6IH3BxH',location,text,sound,time,group,value&0xffffffff,unit,typ,modifier,flags,0)

def dc(owner,key,value=0,cmp=10):
    if isinstance(key,str):key=P[key]
    return cond(15,group=owner,unit=key,count=value,comparison=cmp)

def gd(key,value=0,cmp=10):return dc(BANK,G[key],value,cmp)

def setdc(owner,key,value=0,modifier=7):
    if isinstance(key,str):key=P[key]
    return act(45,group=owner,unit=key,value=value,modifier=modifier)

def gs(key,value=0,modifier=7):return setdc(BANK,G[key],value,modifier)

def mem(address,value,modifier=7,mask=None):
    a=bytearray(act(45,group=((address-0x58a364)//4)&0xffffffff,value=value,modifier=modifier))
    if mask is not None:struct.pack_into('<I',a,0,mask);struct.pack_into('<H',a,30,0x4353)
    return bytes(a)

def memcond(address,value,cmp=10,mask=None):
    c=bytearray(cond(15,group=((address-0x58a364)//4)&0xffffffff,count=value,comparison=cmp))
    if mask is not None:struct.pack_into('<I',c,0,mask);struct.pack_into('<H',c,18,0x4353)
    return bytes(c)

def write_bytes(address,data):
    result=[]
    for aligned in range(address&~3,(address+len(data)+3)&~3,4):
        value=mask=0
        for n in range(4):
            i=aligned+n-address
            if 0<=i<len(data):value|=data[i]<<(8*n);mask|=255<<(8*n)
        result.append(mem(aligned,value,mask=mask))
    return result

def text(row,body,offset=0):return write_bytes(0x640b60+218*row+offset,body.encode('ascii'))

def line(row,body):return text(row,body+'\0')

def resource(owner,n,mod=8):return act(26,group=owner,value=n,modifier=mod)

def money(owner,n,cmp=0):return cond(4,group=owner,count=n,comparison=cmp,extra=0)

def bring(owner,unit,location,n=1,cmp=0):return cond(3,group=owner,unit=unit,location=location,count=n,comparison=cmp)

def command(owner,unit,n=0,cmp=10):return cond(2,group=owner,unit=unit,count=n,comparison=cmp)

def create(owner,unit,n,loc):return act(44,group=owner,unit=unit,modifier=n,location=loc)

def remove(owner,unit,n=0,loc=LOC_ALL):return act(25,group=owner,unit=unit,modifier=n,location=loc)

def order(owner,unit,source,target,attack=True):return act(46,group=owner,unit=unit,location=source,value=target,modifier=2 if attack else 0)

def move_home(p):return act(39,group=p,unit=DEALER,location=10+p*10,value=11+p*10,modifier=1)

def roster(p,present=True):return memcond(0x57eee8+36*p,2 if present else 10,mask=255)


class Map:
    def __init__(self):self.triggers=[];self.strings=[];self.units=[];self.locations=bytearray(255*20);self.tags=[]
    def string(self,s):
        if s not in self.strings:self.strings.append(s)
        return self.strings.index(s)+1
    def trig(self,conditions,actions,owners=(BANK,),preserve=True,tag=''):
        actions=list(actions)
        expanded=[]
        for a in actions:
            expanded.append(a)
            if a[26]==39 and struct.unpack_from('<H',a,24)[0]==DEALER:
                seat=struct.unpack_from('<I',a,16)[0];home=struct.unpack_from('<I',a,20)[0]
                expanded.append(order(seat,DEALER,home,home,False))
        actions=expanded
        # Splitting never changes a stage until the final chunk. All chunks keep identical guards.
        for at in range(0,max(1,len(actions)),63 if preserve else 64):
            block=actions[at:at+(63 if preserve else 64)]
            if preserve:block=block+[act(3)]
            if len(conditions)>16:raise ValueError('Too many conditions '+tag)
            t=bytearray(2400)
            for i,c in enumerate(conditions):t[i*20:(i+1)*20]=c
            for i,a in enumerate(block):t[320+i*32:320+(i+1)*32]=a
            for owner in owners:t[2372+owner]=1
            self.triggers.append(bytes(t));self.tags.append(tag)
    def location(self,index,bounds,name=''):
        struct.pack_into('<4IHH',self.locations,(index-1)*20,*bounds,self.string(name) if name else 0,0)
    def spot(self,index,pos,radius,name=''):
        x,y=pos;self.location(index,(x-radius,y-radius,x+radius,y+radius),name)
    def unit(self,typ,owner,x,y,invincible=False):
        u=bytearray(36);struct.pack_into('<IHHH',u,0,len(self.units)+1,x,y,typ)
        struct.pack_into('<HH',u,12,16 if invincible else 0,2|4|8)
        u[16:20]=bytes((owner,100,100,100));struct.pack_into('<H',u,24,16 if invincible else 0)
        self.units.append(bytes(u))
    def msg(self,p,body):return line(11,body)+[setdc(p,'messageTicks',6*TICKS_PER_SECOND),mem(0x640b24+11*4,0x7fffffff),mem(0x640b58,0)]


def settings(m):
    uni=bytearray([1]*228+[0]*(4168-228))
    # UNI arrays: HP, shield, armor, time, minerals, gas, name; then weapon damage/bonus.
    for typ,(hp,shields,armor,name) in UNIT_STATS.items():
        uni[typ]=0;struct.pack_into('<I',uni,228+typ*4,hp*256);struct.pack_into('<H',uni,1140+typ*2,shields)
        uni[1596+typ]=armor
        for base,value in ((1824,1),(2280,0),(2736,0),(3192,m.string(name))):struct.pack_into('<H',uni,base+typ*2,value)
    for wid,(damage,cooldown) in {**PLAYER_WEAPONS,**ENEMY_WEAPONS}.items():struct.pack_into('<H',uni,3648+2*wid,damage)
    # No production is needed. Existing deployed units retain normal movement/attack/spells.
    available=bytearray(5700)
    tech=bytearray([1]*528+[1]*528+[1]*44+[1]*44+[1]*528)
    # Explicitly remove destructive self-cheese/irrelevant train morphs and tech.
    for ident in (0,8,10,11,16,17,18,19,20,21,22,23,24,25,27,28,30,31,32,33,35,36,37,38,39,40,41,42,43):
        tech[24*44+ident]=0;tech[25*44+ident]=0
    return {'UNIx':bytes(uni),'PUNI':bytes(available),'UPGx':bytes([1]*61+[0]*(794-61)),'TECx':bytes([1]*44+[0]*(396-44)),
        'PUPx':bytes([0]*(12*61*2)+[0]*61+[0]*61+[1]*(12*61)),'PTEx':bytes(tech)}


def layout(m):
    d=layout_contract();m.location(LOC_ALL,(0,0,4096,4096),'Anywhere');m.spot(LOC_CORE,d['core'],160,'The Vault')
    m.spot(LOC_LEAK,d['core'],48,'Hull breach');m.location(LOC_ARENA,(1152,1152,2944,2944),'Defense deck')
    m.unit(CORE,BANK,*d['core'],True)
    for p,pos in enumerate(d['portals']):m.spot(LOC_PORTAL[p],pos,112,'Gate '+str(p+1));m.unit(199,BANK,*pos,True)
    for p,pos in enumerate(d['armySpawns']):m.spot(LOC_ARMY[p],pos,112,'Fleet '+str(p+1))
    for seat in d['seats']:
        p=seat['player'];b=10+p*10;m.location(b,seat['room'],'Table '+str(p+1));m.spot(b+1,seat['home'],24,'Dealer '+str(p+1))
        m.unit(DEALER,p,*seat['home'],True);m.unit(194,p,*seat['banner'],True)
        for i,pos in enumerate(seat['holds']):m.spot(b+2+i,pos,32,'Hold '+str(i+1));m.unit(195,BANK,*pos,True)
        for off,key,typ in ((7,'redraw',196),(8,'commit',197),(9,'plan',198)):
            pos=seat['actions'][key];m.spot(b+off,pos,32,key);m.unit(typ,BANK,*pos,True)
    # P8 shares a full view of the station with the allied players.
    for y in (256,768,1280,1792,2304,2816,3328,3840):
        for x in (256,768,1280,1792,2304,2816,3328,3840):m.unit(101,BANK,x,y,True)
    return d


def player_logic(m,p):
    base=10+10*p;active=[roster(p),dc(p,'active',1)];betting=active+[gd('phase',0)];idle=betting+[dc(p,'stage',0),dc(p,'committed',0)]
    # Each player bootstraps only when the native live roster says human.
    init=[resource(p,12,7),act(26,group=p,unit=1,value=0,modifier=7),act(10,location=base),
          create(p,0,3,LOC_ARMY[p]),create(p,34,1,LOC_ARMY[p]),create(p,3,1,LOC_ARMY[p]),order(p,230,LOC_ARMY[p],LOC_CORE),act(15,value=int.from_bytes(b'+Vi7','little'))]
    for ally in (0,1,2,3,BANK):init.append(act(57,group=ally,unit=1))
    init += [setdc(p,200+i,255) for i in range(5)]+[setdc(p,205+i,0) for i in range(5)]
    init += line(HUD_ROWS[0],HUD_HEADER)+line(HUD_ROWS[1],HUD_CARDS)+line(HUD_ROWS[2],HUD_DETAIL)
    init += m.msg(p,'Move your DEALER: top HOLD 1-5; bottom DRAW / PLAY / PLAN.')
    init += [mem(0x640b24+i*4,0x7fffffff) for i in HUD_ROWS]+[mem(0x640b58,0),setdc(p,'active',1)]
    m.trig([roster(p),dc(p,'active',0)],init,owners=(p,),tag='seat init')
    # New betting phase reset, controlled by per-seat fresh marker previous prepared/commit states.
    reset=[setdc(p,'prepared',0),setdc(p,'committed',0),setdc(p,'redraws',0),setdc(p,'stage',0),setdc(p,'holdCount',0),setdc(p,'plan',0),setdc(p,'inputLock',0),setdc(p,'commitStage',0)]
    reset += [setdc(p,205+i,0) for i in range(5)]+[setdc(p,200+i,255) for i in range(5)]
    reset += [act(10,location=base),move_home(p)]+m.msg(p,'Top: HOLD 1-5. Bottom: DRAW / PLAY / PLAN.')
    m.trig(active+[gd('phase',0),gd('ticks',0)],reset,owners=(p,),tag='new table')
    # A six-switch heartbeat advances synchronized randomness even before the first choice.
    m.trig(active,[act(13,value=p*8+6,modifier=11)],owners=(p,),tag='shared rng heartbeat')
    # Input lock cleared only after physical return; one pad arrival means one operation.
    m.trig(active+[bring(p,DEALER,base+1)], [setdc(p,'inputLock',0)],owners=(p,),tag='home unlock')
    gate=idle+[dc(p,'inputLock',0)]
    # First deal: click DRAW, or receive visible cards after10seconds. State1 actually samples eachcard.
    fresh=[setdc(p,i,0) for i in range(100,152)]+[setdc(p,205+i,0) for i in range(5)]+[setdc(p,'drawIndex',0),setdc(p,'holdCount',0),setdc(p,'inputLock',1),move_home(p),setdc(p,'stage',1)]
    m.trig(gate+[dc(p,'prepared',0),bring(p,DEALER,base+7)],fresh,owners=(p,),tag='deal input')
    m.trig(idle+[dc(p,'prepared',0),gd('ticks',10*TICKS_PER_SECOND,0)],fresh,owners=(p,),tag='automatic visible deal')
    for i in range(5):
        for held in (0,1):
            actions=[setdc(p,205+i,1-held),setdc(p,'holdCount',1,8 if not held else 9),setdc(p,'inputLock',1),move_home(p)]
            m.trig(gate+[dc(p,'prepared',1),bring(p,DEALER,base+2+i),dc(p,205+i,held)],actions,owners=(p,),tag='hold toggle')
    for draws,cost in enumerate((2,4)):
        m.trig(gate+[dc(p,'prepared',1),dc(p,'redraws',draws),dc(p,'holdCount',4,1),bring(p,DEALER,base+7),money(p,cost)],
            [resource(p,cost,9),setdc(p,'redraws',1,8),setdc(p,'prepared',0),setdc(p,'drawIndex',0),setdc(p,'inputLock',1),move_home(p),setdc(p,'stage',1)],owners=(p,),tag='paid redraw')
    # Invalid action attempts return safely and explain; never charge or queue repeated requests.
    for cs,message in (([dc(p,'redraws',2)],'Two redraws used. PLAY or change PLAN.'),([dc(p,'holdCount',5)],'Release a HOLD before redrawing.'),([dc(p,'redraws',0),money(p,1,1)],'First redraw costs 2 chips.'),([dc(p,'redraws',1),money(p,3,1)],'Second redraw costs 4 chips.')):
        m.trig(gate+[dc(p,'prepared',1),bring(p,DEALER,base+7)]+cs,[setdc(p,'inputLock',1),move_home(p)]+m.msg(p,message),owners=(p,),tag='redraw rejection')
    for plan in range(3):
        new=(plan+1)%3
        m.trig(gate+[bring(p,DEALER,base+9),dc(p,'plan',plan)],[setdc(p,'plan',new),setdc(p,'inputLock',1),move_home(p)]+m.msg(p,('SAFE: keep your chips.','RAISE 4: majority adds guards; clean wave pays 10.','REPAIR 8: PLAY restores 3 shared Hull (max 40).')[new]),owners=(p,),tag='plan toggle')
    # Draw sampling: rejection sampling gives a uniform six-bit candidate and real52-card deck.
    for i in range(5):m.trig(betting+[dc(p,'stage',1),dc(p,'drawIndex',i),dc(p,205+i,1)],[setdc(p,'drawIndex',1,8)],owners=(p,),tag='skip held')
    m.trig(betting+[dc(p,'stage',1),dc(p,'drawIndex',5)],[setdc(p,'stage',20)],owners=(p,),tag='draw complete')
    m.trig(betting+[dc(p,'stage',1),dc(p,'drawIndex',4,1)], [setdc(p,'candidate',0)]+[act(13,value=p*8+b,modifier=11) for b in range(6)]+[setdc(p,'stage',2)],owners=(p,),tag='roll six bits')
    for bit in range(6):m.trig(betting+[dc(p,'stage',2),cond(11,extra=p*8+bit,comparison=2)],[setdc(p,'candidate',1<<bit,8)],owners=(p,),tag='assemble rng')
    m.trig(betting+[dc(p,'stage',2)],[setdc(p,'stage',3)],owners=(p,),tag='candidate ready')
    m.trig(betting+[dc(p,'stage',3),dc(p,'candidate',52,0)],[setdc(p,'stage',1)],owners=(p,),tag='reject out of deck')
    for card in range(52):
        m.trig(betting+[dc(p,'stage',3),dc(p,'candidate',card),dc(p,100+card,1)],[setdc(p,'stage',1)],owners=(p,),tag='reject used card')
        for i in range(5):
            m.trig(betting+[dc(p,'stage',3),dc(p,'drawIndex',i),dc(p,'candidate',card),dc(p,100+card,0)],
                [setdc(p,200+i,card),setdc(p,100+card,1),setdc(p,'drawIndex',1,8),setdc(p,'stage',1)],owners=(p,),tag='assign unique card')
    # Evaluator: stages20..22 are normal runtime stages, not QA-only hooks.
    clear=[setdc(p,i,0) for i in range(176,193)]+[setdc(p,key,0) for key in ('category','pairs','trips','flush','straight','quads','royal')]+[setdc(p,'stage',21)]
    m.trig(betting+[dc(p,'stage',20)],clear,owners=(p,),tag='clear evaluation')
    for i in range(5):
        for card in range(52):m.trig(betting+[dc(p,'stage',21),dc(p,200+i,card)],[setdc(p,180+card//4,1,8),setdc(p,176+card%4,1,8)],owners=(p,),tag='count actual card')
    m.trig(betting+[dc(p,'stage',21)],[setdc(p,'stage',22)],owners=(p,),tag='counts complete')
    evaluate=betting+[dc(p,'stage',22)]
    for rank in range(13):
        for n,key in ((2,'pairs'),(3,'trips'),(4,'quads')):m.trig(evaluate+[dc(p,180+rank,n)],[setdc(p,key,1,8)],owners=(p,),tag='rank multiplicity')
    for suit in range(4):m.trig(evaluate+[dc(p,176+suit,5)],[setdc(p,'flush',1)],owners=(p,),tag='flush')
    for lo in range(9):m.trig(evaluate+[dc(p,180+rank,1,0) for rank in range(lo,lo+5)],[setdc(p,'straight',1)],owners=(p,),tag='straight')
    m.trig(evaluate+[dc(p,180+rank,1,0) for rank in (12,0,1,2,3)],[setdc(p,'straight',1)],owners=(p,),tag='ace low straight')
    classes=[(1,[dc(p,'pairs',1)]),(2,[dc(p,'pairs',2)]),(3,[dc(p,'trips',1)]),(4,[dc(p,'straight',1)]),(5,[dc(p,'flush',1)]),(6,[dc(p,'pairs',1),dc(p,'trips',1)]),(7,[dc(p,'quads',1)]),(8,[dc(p,'straight',1),dc(p,'flush',1)]),(9,[dc(p,'straight',1),dc(p,'flush',1),dc(p,188,1),dc(p,192,1)])]
    for category,cs in classes:m.trig(evaluate+cs,[setdc(p,'category',category)],owners=(p,),tag='classify precedence')
    m.trig(evaluate,[setdc(p,'prepared',1),setdc(p,'stage',0)],owners=(p,),tag='evaluation finish')
    # PLAY is accepted once. A deadline folds rather than granting the full unattended hand.
    m.trig(gate+[dc(p,'prepared',1),bring(p,DEALER,base+8)],[setdc(p,'commitStage',1),setdc(p,'inputLock',1),move_home(p)],owners=(p,),tag='play input')
    fold=idle+[dc(p,'prepared',1),gd('ticks',PREP,0)]
    m.trig(fold+[command(p,230,65,0)],[resource(p,3)]+m.msg(p,'Folded: fleet full; 3 bonus chips banked.'),owners=(p,),tag='full fleet fold')
    m.trig(fold+[command(p,230,64,1)],[create(p,0,1,LOC_ARMY[p]),order(p,230,LOC_ARMY[p],LOC_CORE)]+m.msg(p,'Folded: 1 guard. PLAY next hand for the full army.'),owners=(p,),tag='fold guard')
    m.trig(fold,[setdc(p,'committed',2),setdc(p,'plan',0),act(10,location=LOC_CORE)],owners=(p,),tag='deadline fold')
    commit=betting+[dc(p,'commitStage',1),dc(p,'committed',0)]
    m.trig(commit+[dc(p,'plan',2),gd('hull',40,0)],
        [setdc(p,'plan',0)]+m.msg(p,'Hull already full. Played SAFE; no repair charge.'),owners=(p,),tag='repair unnecessary')
    for plan,cost in ((1,4),(2,8)):
        m.trig(commit+[dc(p,'plan',plan),money(p,cost-1,1)],[setdc(p,'plan',0)]+m.msg(p,'Not enough chips for that PLAN. Played SAFE.'),owners=(p,),tag='plan affordability')
        extra=[gs('hull',3,8)] if plan==2 else[]
        m.trig(commit+[dc(p,'plan',plan),money(p,cost)],[resource(p,cost,9)]+extra,owners=(p,),tag='pay chosen plan')
    # Maximum64combat troops. Full fleets bank a clearly announced hand value instead.
    for rank,army in ARMIES.items():
        acts=[create(p,u,n,LOC_ARMY[p]) for u,n in army]
        # Dealer counts as Men: bank at61Men =60combat; check before creation.
        m.trig(commit+[dc(p,'category',rank),command(p,230,61,0)],[resource(p,12+rank*3)]+m.msg(p,'Fleet full: hand BANKED for bonus chips instead.'),owners=(p,),tag='bank full fleet')
        m.trig(commit+[dc(p,'category',rank),command(p,230,60,1)],acts,owners=(p,),tag='hand army')
    for suit in range(4):
        bonus=([create(p,34,1,LOC_ARMY[p])],[resource(p,2)],[create(p,32,1,LOC_ARMY[p])],[create(p,3,1,LOC_ARMY[p])])[suit]
        m.trig(commit+[dc(p,176+suit,3,0)]+([] if suit==1 else [command(p,230,64,1)]),bonus,owners=(p,),tag='suit synergy')
    m.trig(commit,[order(p,230,LOC_ARMY[p],LOC_CORE),setdc(p,'committed',1),setdc(p,'commitStage',0),act(10,location=LOC_CORE)],owners=(p,),tag='play committed')
    # A settled hand pays once, and a majoritarian clean wager earns its clear advertised prize.
    for rank in range(10):m.trig(active+[gd('phase',2),dc(p,'committed',1),dc(p,'category',rank)],[resource(p,6+rank)],owners=(p,),tag='hand income')
    m.trig(active+[gd('phase',2),dc(p,'committed',2)],[resource(p,3)],owners=(p,),tag='fold income')
    m.trig(active+[gd('phase',2),gd('challenge',1),gd('waveLeaks',0)],[resource(p,2)],owners=(p,),tag='team clean challenge')
    m.trig(active+[gd('phase',2),gd('challenge',1),gd('waveLeaks',0),dc(p,'plan',1),dc(p,'committed',1)],[resource(p,10)],owners=(p,),tag='raise payout')
    # Expose actual category as custom score for a useful shared leaderboard.
    m.trig(active,[act(27,group=p,unit=7,value=0,modifier=7)],owners=(p,),tag='clear score')
    for rank in range(10):m.trig(active+[dc(p,'category',rank)],[act(27,group=p,unit=7,value=rank,modifier=7)],owners=(p,),tag='shared hand rank')
    # Three compact owner-specific EUD lines. Blank rows above/below preserve the
    # stock eleven-row screen layout; these middle rows sit between table pads.
    header,cards,detail=HUD_ROWS
    for i in range(5):
        for card in range(52):m.trig(active+[dc(p,200+i,card)],text(cards,RANK_CHARS[card//4]+SUIT_CHARS[card%4],i*6+2),owners=(p,),tag='live card hud')
        m.trig(active+[dc(p,200+i,255)],text(cards,'--',i*6+2),owners=(p,),tag='empty card hud')
        for held in (0,1):m.trig(active+[dc(p,205+i,held)],text(cards,'*' if held else' ',i*6+4),owners=(p,),tag='held hud')
    rank_offset=HUD_CARDS.index('DRAW TO DEAL')
    for rank,name in enumerate(RANK_NAMES):m.trig(active+[dc(p,'prepared',1),dc(p,'category',rank)],text(cards,name.ljust(18),rank_offset),owners=(p,),tag='rank hud')
    m.trig(active+[dc(p,'prepared',0),dc(p,'stage',0)],text(cards,'DRAW TO DEAL'.ljust(18),rank_offset),owners=(p,),tag='waiting rank hud')
    m.trig(active+[dc(p,'prepared',0),dc(p,'stage',1,0)],text(cards,'DEALING...'.ljust(18),rank_offset),owners=(p,),tag='dealing rank hud')
    for n in range(3):m.trig(active+[dc(p,'redraws',n)],text(detail,str(n),HUD_DETAIL.index('0/2'))+text(detail,('2','4','-')[n],HUD_DETAIL.index('NEXT:')+5),owners=(p,),tag='redraw hud')
    m.trig(active+[dc(p,'prepared',0),dc(p,'stage',0)],text(detail,'0',HUD_DETAIL.index('NEXT:')+5),owners=(p,),tag='free first deal cost')
    for plan,name in enumerate(('SAFE   ','RAISE4 ','REPAIR8')):m.trig(active+[dc(p,'plan',plan)],text(header,name,HUD_HEADER.index('SAFE')),owners=(p,),tag='plan hud')
    for wave in range(1,25):m.trig(active+[gd('wave',wave)],text(header,f'{wave:02}',HUD_HEADER.index('01')),owners=(p,),tag='wave hud')
    for hull in range(41):m.trig(active+[gd('hull',hull)],text(header,f'{hull:02}',HUD_HEADER.index('40')),owners=(p,),tag='hull hud')
    for rule,name in enumerate(RULE_NAMES):
        for phase,label in ((0,'BETTING'),(1,'DEFEND!'),(2,'PAID!')):
            m.trig(active+[gd('rule',rule),gd('phase',phase)],text(detail,f'{label} {name}'.ljust(22),HUD_DETAIL.index('BETTING')),owners=(p,),tag='rule hud')
    m.trig(active+[dc(p,'messageTicks',1,0)],[setdc(p,'messageTicks',1,9)],owners=(p,),tag='hint clock')
    m.trig(active+[dc(p,'messageTicks',0)],line(11,''),owners=(p,),tag='hint expired')
    m.trig(active,[mem(0x640b58,0)]+[mem(0x640b24+i*4,0x7fffffff) for i in HUD_ROWS],owners=(p,),tag='hud deadlines')
    m.trig(active+[gd('phase',3)],[act(1)],owners=(p,),preserve=False,tag='victory')
    m.trig(active+[gd('phase',4)],[act(2)],owners=(p,),preserve=False,tag='defeat')


def global_logic(m):
    # OwnerP8is always acomputer. Native roster read permits sparse/non-P1 human seats.
    m.trig([gd('initialized',0)],[gs('phase',0),gs('wave',1),gs('ticks',0),gs('hull',40),gs('initialized',1),act(14,time=PREP_SECONDS,modifier=7),act(21,text=m.string('POKER HANDS  0=HIGH  9=ROYAL'),unit=7),act(32,modifier=5)]+[act(57,group=p,unit=1) for p in range(4)],tag='house init')
    # Sharedvisionusesordinary built-ins, not local view state.
    # Shared station view is enabled by each human's +Vi7 bootstrap above.
    m.trig([cond(22)],[mem(0x6509a0,1)],tag='two-frame deterministic trigger clock')
    m.trig([gd('phase',2,1)],[gs('runFrames',2,8)],tag='run frame counter')
    # Live human roster reduces future spawns/majorities immediately after an actual leave.
    m.trig([cond(22)],[gs('active',0),gs('ready',0),gs('raisers',0)],tag='census start')
    for p in range(4):
        m.trig([roster(p),dc(p,'active',1)],[gs('active',1,8)],tag='active human')
        m.trig([roster(p),dc(p,'active',1),dc(p,'committed',1,0)],[gs('ready',1,8)],tag='committed human')
        m.trig([roster(p),dc(p,'active',1),dc(p,'committed',1),dc(p,'plan',1)],[gs('raisers',1,8)],tag='raise vote')
        # A real native leave neutralizes the old owner's units before triggers run.
        # This map has no neutral combat troops, so their transfer is unambiguous.
        rescue=[remove(p,DEALER),remove(p,194),remove(11,DEALER,loc=10+p*10),remove(11,194,loc=10+p*10)]
        rescue += [act(48,group=owner,unit=u,location=LOC_ALL,value=BANK,modifier=0) for owner in (p,11) for u in ARMY_TYPES]
        rescue += [order(BANK,230,LOC_ALL,LOC_CORE),setdc(p,'active',0)]
        m.trig([roster(p,False),dc(p,'active',1)],rescue,tag='leave rescue fleet')
    m.trig([gd('hull',40,0)],[gs('hull',40)],tag='hull cap')
    for wave in range(1,25):m.trig([gd('phase',0),gd('wave',wave)],[gs('rule',(wave-1)%4)],tag='announce upcoming rule')
    # Start the battle at the deadline or when all occupied players actively PLAYed early.
    for n in range(1,5):
        m.trig([gd('phase',0),gd('active',n),gd('ready',n),gd('ticks',EARLY,0)],[gs('phase',1),gs('ticks',0),gs('spawned',0),gs('waveLeaks',0),gs('challenge',0),act(14,time=BATTLE_SECONDS,modifier=7)],tag='all ready launch')
    # Strict majority only; a lone raiser cannot force the four-player team into danger.
    for n in range(1,5):m.trig([gd('phase',1),gd('spawned',0),gd('active',n),gd('raisers',n//2+1,0)],[gs('challenge',1)],tag='majority raise')
    for p in range(4):m.trig([gd('phase',1),gd('spawned',0),gd('challenge',0),dc(p,'active',1),dc(p,'plan',1),dc(p,'committed',1)],[resource(p,4),setdc(p,'plan',0)],tag='minority refund')
    # Everywave rewrites concrete supported DATfields. Combat consumes these values.
    for wave in range(1,25):
        rule=(wave-1)%4;hp=83+8*(wave-1)+(wave-1)*(wave-1)//4;boss=wave in BOSS_TYPES
        for challenge in (0,1):
            cs=[gd('phase',1),gd('spawned',0),gd('wave',wave),gd('challenge',challenge)]
            acts=[gs('rule',rule)]
            for typ,mult in ((37,1),(39,5),(43,2),(48,14),(55,10),(53,12),(54,18)):
                val=hp*mult*(5 if challenge else 4)//4
                acts.append(mem(0x662350+typ*4,val*256))
            for wid,(damage,cool) in PLAYER_WEAPONS.items():
                acts+=write_bytes(0x656eb0+2*wid,struct.pack('<H',damage))
                acts+=write_bytes(0x656fb8+wid,bytes([max(4,cool*3//4) if rule==3 else cool]))
            for wid,(damage,cool) in ENEMY_WEAPONS.items():
                dmg=damage+wave//2
                acts+=write_bytes(0x656eb0+2*wid,struct.pack('<H',dmg))
                acts+=write_bytes(0x656fb8+wid,bytes([max(4,cool*3//4) if rule==3 else cool]))
            m.trig(cs,acts,tag='wave EUD combat stats')
            # More bodies share the same firing perimeter. Total opposition grows
            # with the crew, without assuming four fleets can all fire at once.
            for active_seats,percent in ((3,80),(4,65)):
                scaled=[mem(0x662350+typ*4,(hp*mult*(5 if challenge else 4)//4)*percent//100*256)
                        for typ,mult in ((37,1),(39,5),(43,2),(48,14),(55,10),(53,12),(54,18))]
                m.trig(cs+[gd('active',active_seats)],scaled,tag='shared arena HP scaling')
        for p in range(4):
            cs=[gd('phase',1),gd('spawned',0),gd('wave',wave),roster(p),dc(p,'active',1)]
            portal=LOC_PORTAL[(p+wave-1)%4];n=6+wave//3
            acts=[]
            if rule==1:acts=[create(ENEMY,37,n//2,portal),create(ENEMY,37,n-n//2,LOC_PORTAL[(p+wave+1)%4])]
            elif rule==2:acts=[create(ENEMY,43,max(2,n//3),portal),create(ENEMY,37,n//2,portal)]
            else:acts=[create(ENEMY,37,n,portal)]
            if wave>=4:acts.append(create(ENEMY,39,min(2,1+wave//10),portal))
            if boss:acts.append(create(ENEMY,BOSS_TYPES[wave],1,portal))
            m.trig(cs,acts,tag='scaled primary wave')
            m.trig(cs+[gd('challenge',1)],[create(ENEMY,39,2,portal)],tag='raise bodyguards')
        # Late boss reinforcements from another gate change positioning needs.
        if boss:
            for p in range(4):m.trig([gd('phase',1),gd('wave',wave),gd('ticks',20*TICKS_PER_SECOND),roster(p),dc(p,'active',1)],
                [create(ENEMY,43,2,LOC_PORTAL[(p+wave//6)%4]),order(ENEMY,230,LOC_ALL,LOC_CORE)],tag='boss air flank')
    m.trig([gd('phase',1),gd('spawned',0)],[order(ENEMY,230,LOC_ALL,LOC_CORE),gs('spawned',1)],tag='wave advance')
    # Retarget waves at a modest cadence. Human army orders are never overwritten.
    for at in range(6*TICKS_PER_SECOND,BATTLE,6*TICKS_PER_SECOND):m.trig([gd('phase',1),gd('ticks',at)],[order(ENEMY,230,LOC_ALL,LOC_CORE)],tag='house march')
    # Single-unit breaches are charged exactly once; special bosses countfour.
    for typ in sorted(set(BOSS_TYPES.values())):
        m.trig([gd('phase',1),bring(ENEMY,typ,LOC_LEAK)],[remove(ENEMY,typ,1,LOC_LEAK),gs('hull',4,9),gs('waveLeaks',4,8)],tag='boss breach')
    for typ in (37,39,43):m.trig([gd('phase',1),bring(ENEMY,typ,LOC_LEAK)],[remove(ENEMY,typ,1,LOC_LEAK),gs('hull',1,9),gs('waveLeaks',1,8)],tag='breach')
    # Timeout cleans residuals oneperpass, charging actualunits ratherthan a flat hidden penalty.
    for typ in (37,39,43,*sorted(set(BOSS_TYPES.values()))):m.trig([gd('phase',1),gd('ticks',BATTLE,0),command(ENEMY,typ,1,0)],[remove(ENEMY,typ,1),gs('hull',4 if typ in BOSS_TYPES.values() else 1,9),gs('waveLeaks',4 if typ in BOSS_TYPES.values() else 1,8)],tag='battle timeout debt')
    m.trig([gd('hull',0),gd('initialized',1)],[gs('phase',4)],tag='vault destroyed')
    m.trig([gd('phase',1),gd('spawned',1),command(ENEMY,230,0),gd('ticks',1,0)],[gs('phase',2),gs('ticks',0)],tag='wave cleared')
    # Station pit stop repairs surviving fleets, including mechanical units.
    # Dead troops stay dead, and shared Hull still requires the paid REPAIR plan.
    m.trig([gd('phase',2),gd('ticks',1)],
        [act(kind,group=owner,unit=230,location=LOC_ALL,value=100) for owner in (0,1,2,3,BANK) for kind in (49,51,50)],tag='survivor station refit')
    # P8 executesafterhumans; oneentire nextpass lets eachhuman settle beforeadvance.
    m.trig([gd('phase',2),gd('ticks',1,0),gd('wave',24)],[gs('phase',3)],tag='last hand won')
    m.trig([gd('phase',2),gd('ticks',1,0),gd('wave',23,1)],[gs('wave',1,8),gs('phase',0),gs('ticks',0),gs('spawned',0),gs('cleanup',1),act(14,time=PREP_SECONDS,modifier=7)],tag='next hand')
    # Incrementlast; phase0startswithticks0visibletohumans exactlyonce.
    m.trig([gd('phase',2,1),gd('cleanup',0)],[gs('ticks',1,8)],tag='phase clock')
    m.trig([gd('cleanup',1)],[gs('cleanup',0)],tag='new hand clock hold')


def build_map():
    m=Map();m.string(TITLE);m.string('A cooperative orbital casino for 1-4 players. Real 52-card hands build your fleet. Hold, redraw, vote to RAISE, repair shared Hull, and survive 24 House waves. Original CC0 map. Requires Brood War and EUD support.');m.string('The Players');m.string('The House');m.string('Station');m.string('Closed')
    d=layout(m)
    for p in range(4):player_logic(m,p)
    global_logic(m)
    sec={'VER ':struct.pack('<H',205),'TYPE':b'RAWB','DIM ':struct.pack('<HH',128,128),'ERA ':struct.pack('<H',1),'OWNR':bytes([6,6,6,6,0,0,5,5,0,0,0,7]),'SIDE':bytes([1,1,1,1,1,1,0,2,1,1,1,7]),'SPRP':struct.pack('<HH',1,2),'FORC':bytes([0,0,0,0,3,3,1,2])+struct.pack('<4H',3,4,5,6)+bytes([2|4|8,0,0,0]),'VCOD':bytes(1040),'MTXM':terrain_bytes(),'THG2':decorative_bytes(),'MASK':bytes([255])*16384,'COLR':bytes([0,1,2,3,4,5,6,7]),'UPRP':bytes(1280),'MRGN':bytes(m.locations),'UNIT':b''.join(m.units)}
    sec.update(settings(m));sec['TRIG']=b''.join(m.triggers)
    briefing=("Welcome to DEAD MAN'S ORBIT. The House wants its station back.\n\n"
        "Select your DEALER and move it onto a pad. The five top pads toggle HOLD for cards 1-5, left to right; a star (*) marks a held card. Bottom pads: DRAW / PLAY / PLAN. "
        "The first deal is free. Your two redraws cost 2 and 4 chips. PLAY turns your real poker hand into troops. "
        "The betting clock lasts 60 game seconds; a missed hand folds into one guard.\n\n"
        "PLAN cycles SAFE, RAISE (4 chips), REPAIR (8 chips). A strict majority of RAISE votes adds enemy bodyguards "
        "and 25% enemy HP. A clean wave pays 10 chips to bettors and 2 to everyone. Without a majority, bets "
        "are refunded. REPAIR restores 3 shared Hull (max 40); a full Vault costs nothing. Charges happen when you PLAY.\n\n"
        "Three matching suits add a Heart Medic, Diamond chips, Club Firebat or Spade Goliath. Better hands "
        "build stronger troops. Reinforcements rally to the Vault; you can reposition or siege them. "
        "Surviving troops refit to full HP, shields and energy between waves; destroyed troops stay lost. At 60 troops, a hand banks 12 + 3 x rank chips instead.\n\n"
        "Stop enemies before they touch the Vault. Survive 24 waves; bosses arrive every six. "
        "Crossfire attacks two gates, Air Mail brings flyers, and Overclock speeds up weapons on both sides. "
        "Minerals are chips. Protect the shared 40 Hull. Good luck!")
    # Mission briefingusesstandard DisplayText; maphasnopackagedaudio.
    bid=m.string(briefing);b=bytearray(2400)
    struct.pack_into('<6IH3BxH',b,320,0,bid,0,180000,0,0,0,3,0,0,0)
    for p in range(4):b[2372+p]=1
    sec['MBRF']=bytes(b)
    raw=bytearray(struct.pack('<H',len(m.strings))+bytes(2*len(m.strings)))
    for i,s in enumerate(m.strings):struct.pack_into('<H',raw,2+i*2,len(raw));raw+=s.encode('utf-8')+b'\0'
    if len(raw)>65535:raise ValueError('STR overflow')
    sec['STR ']=bytes(raw)
    chk=b''.join(chunk(k,v) for k,v in sec.items())
    metadata={'title':TITLE,'version':1,'players':4,'waves':24,'triggers':len(m.triggers),'strings':len(m.strings),'placedUnits':len(m.units),'chkSha256':hashlib.sha256(chk).hexdigest(),'categories':list(RANK_NAMES),'playerCounters':P,'globalCounters':G,'globalOwner':BANK,'humanOwners':[0,1,2,3],'enemyOwner':ENEMY,'dealerUnit':DEALER,'coreUnit':CORE,'armyTypes':ARMY_TYPES,'armies':ARMIES,'unitStats':UNIT_STATS,'playerWeapons':PLAYER_WEAPONS,'enemyWeapons':ENEMY_WEAPONS,'locations':{'all':1,'core':2,'leak':3,'arena':4,'portal':LOC_PORTAL,'army':LOC_ARMY},'ticksPerSecond':TICKS_PER_SECOND,'framesPerTriggerTick':2,'gameFramesPerSecond':16,'prepSeconds':PREP_SECONDS,'earlySeconds':EARLY_SECONDS,'battleSeconds':BATTLE_SECONDS,'hudRows':HUD_ROWS,'hintRow':11,'hintTicks':6*TICKS_PER_SECOND,'bossTypes':BOSS_TYPES,'ruleNames':RULE_NAMES,'prepTicks':PREP,'earlyTicks':EARLY,'battleTicks':BATTLE,'layout':d,'license':'CC0-1.0','original':True}
    return chk,metadata


def contract(meta):
    """Machine-readable gameplay and native-test contract, from the shipped rules."""
    return {
        'title':TITLE, 'file':'DeadMansOrbit-PokerDefense-v1.scx',
        'players':4, 'humanPlayers':[0,1,2,3], 'enemyPlayer':ENEMY, 'bankPlayer':BANK,
        'dealerUnit':DEALER, 'coreUnit':CORE, 'bannerUnit':194,
        'waves':24, 'hull':40, 'initialArmy':[[0,3],[34,1],[3,1]],
        'prepSeconds':PREP_SECONDS, 'earlyReadySeconds':EARLY_SECONDS,
        'battleLimitSeconds':BATTLE_SECONDS,
        'clock':{'framesPerTriggerTick':2, 'framesPerGameSecond':16,
                 'triggerTicksPerGameSecond':TICKS_PER_SECOND,
                 'prepTicks':PREP, 'earlyReadyTicks':EARLY, 'battleTicks':BATTLE,
                 'note':'All authored seconds and the visible timer use standard StarCraft game seconds; game speed changes wall-clock duration.'},
        'cards':{'encoding':'4*(rank-2)+suit', 'ranks':list(range(2,15)),
                 'suits':['Hearts','Diamonds','Clubs','Spades'],
                 'uniquePerRound':True, 'discardedCardsReturn':False,
                 'redrawCosts':[2,4], 'initialChips':12,
                 'normalIncome':'6 + category', 'foldIncome':3,
                 'timeoutReward':'One Marine if below 64 combat troops; otherwise 3 bonus chips.'},
        'categories':list(RANK_NAMES), 'armies':ARMIES,
        'suitBonus':{'minimum':3,'Hearts':'1 Medic if room','Diamonds':'2 chips, even when full','Clubs':'1 Firebat if room','Spades':'1 Goliath if room'},
        'fleet':{'bankAtCombatTroops':60,'hardCombatCap':64,'bankValue':'12 + 3 * category',
                 'persistence':True,'betweenWaveRefit':'Surviving allied combat units restore full HP, shields and energy after each cleared wave; dead units are not replaced and Hull is not restored.', 'newFleetRally':'One AttackMove from that seat spawn to Vault; existing troops elsewhere keep their orders.'},
        'plans':{'0':'SAFE: no cost',
                 '1':'RAISE: pay 4 on PLAY; strict majority of active seats adds 2 Ultras per seat and 25% HP; a clean wave pays 10 to bettors and 2 to all; minority bets refunded.',
                 '2':'REPAIR: pay 8 on PLAY to restore 3 Hull capped at 40; already full becomes SAFE with no charge.'},
        'phases':{'0':'betting','1':'battle','2':'settlement','3':'victory','4':'defeat'},
        'stages':{'0':'idle','1':'draw next card','2':'assemble 6 random bits','3':'reject or assign candidate','20':'clear evaluator','21':'count actual cards','22':'classify hand'},
        'playerCounters':{'usedCards':list(range(100,152)),'suits':list(range(176,180)),
                          'ranks':list(range(180,193)),'cards':list(range(200,205)),
                          'holds':list(range(205,210)),**P},
        'globalOwner':BANK,'globalCounters':G,
        'rules':list(RULE_NAMES),'bosses':BOSS_TYPES,
        'enemyBaseHP':'83 + 8*(wave-1) + floor((wave-1)^2/4)',
        'normalBouncersPerSeat':'0 before wave 4; 1 on waves 4-9; 2 on waves 10-24; RAISE adds 2 more.',
        'coopEnemyHPPercent':{'1':100,'2':100,'3':80,'4':65},
        'scalingOrder':'Per-unit base HP times type multiplier, then RAISE 125% if active, then active-seat percentage; floor each integer step. Uses the next wave census, never rescales live enemies midwave.',
        'eud':{'humanRoster':'0x57EEE8 + 36*seat lowbyte:2 human,10 left',
               'text':'0x640B60 owner-isolated 13 x 218 bytes; persistent rows 3/4/5, temporary hint 11; ring index 0',
               'weaponDamage':'0x656EB0 + 2*weapon', 'weaponCooldown':'0x656FB8 + weapon',
               'unitHP':'0x662350 + 4*unit', 'triggerClock':'0x6509A0 = 1'},
        'layoutModule':'scripts/orbit_layout118.py', 'runtimeManifest':'docs/DEAD_MANS_ORBIT_RUNTIME118.json',
        'outputDir':'dist', 'license':'CC0-1.0'
    }


def crypt_table():
    t=[0]*1280;seed=0x100001
    for i in range(256):
        for j in range(5):seed=(seed*125+3)%0x2aaaab;hi=(seed&0xffff)<<16;seed=(seed*125+3)%0x2aaaab;t[i+j*256]=hi|(seed&0xffff)
    return t
CRYPT=crypt_table()
def hash_name(name,kind):
    a,b=0x7fed7fed,0xeeeeeeee
    for c in name.upper().replace('/','\\').encode():a=(CRYPT[kind*256+c]^(a+b))&0xffffffff;b=(c+a+b+(b<<5)+3)&0xffffffff
    return a

def cipher(data,key):
    seed=0xeeeeeeee;out=bytearray()
    for word, in struct.iter_unpack('<I',data):
        seed=(seed+CRYPT[1024+(key&255)])&0xffffffff;out+=struct.pack('<I',word^((key+seed)&0xffffffff));key=(((~key<<21)+0x11111111)|(key>>11))&0xffffffff;seed=(word+seed+(seed<<5)+3)&0xffffffff
    return out

def mpq(chk):
    name='staredit\\scenario.chk';ht=bytearray(b'\xff'*128);struct.pack_into('<IIHHI',ht,(hash_name(name,0)%8)*16,hash_name(name,1),hash_name(name,2),0,0,0)
    parts=[]
    for i in range(0,len(chk),4096):
        raw=chk[i:i+4096];packed=b'\x02'+zlib.compress(raw,9);parts.append(packed if len(packed)<len(raw) else raw)
    offsets=[4*(len(parts)+1)]
    for part in parts:offsets.append(offsets[-1]+len(part))
    payload=struct.pack('<'+'I'*len(offsets),*offsets)+b''.join(parts);bt=struct.pack('<IIII',176,len(payload),len(chk),0x80000200)
    return struct.pack('<4sIIHHIIII',b'MPQ\x1a',32,176+len(payload),0,3,32,160,8,1)+cipher(ht,hash_name('(hash table)',3))+cipher(bt,hash_name('(block table)',3))+payload

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--output',type=Path,required=True);ap.add_argument('--manifest',type=Path);ap.add_argument('--chk',type=Path);ap.add_argument('--contract',type=Path);args=ap.parse_args()
    chk,meta=build_map();data=mpq(chk);args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_bytes(data)
    if args.chk:args.chk.parent.mkdir(parents=True,exist_ok=True);args.chk.write_bytes(chk)
    meta.update(mapSha256=hashlib.sha256(data).hexdigest(),mapBytes=len(data),chkBytes=len(chk))
    if args.manifest:args.manifest.parent.mkdir(parents=True,exist_ok=True);args.manifest.write_text(json.dumps(meta,indent=2)+'\n')
    if args.contract:args.contract.parent.mkdir(parents=True,exist_ok=True);args.contract.write_text(json.dumps(contract(meta),indent=2)+'\n')
    print(json.dumps({k:meta[k] for k in ('mapSha256','mapBytes','chkBytes','triggers','placedUnits')}))
if __name__=='__main__':main()
