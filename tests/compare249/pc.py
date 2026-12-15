"""Sustained PC comparisons. Only the opening unit records enter the PC state."""
import os,sys,hashlib,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"compare245"))
from duel import *
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"compare248"))
from geometry import Geometry
geometry=Geometry(uc,os.environ["SD_GEOMETRY"]) if os.getenv("SD_GEOMETRY") else None
if os.getenv("SD_EXTRA249"):
    # Build both 228-entry strength tables with the executable and the loaded DATs.
    advance(0x4313c0)
    assert read(0x6bb210) and read(0x6bb5a0)
    strength=bytes(uc.mem_read(0x6bb210,228*8))

def play(header,rows,before_first_frame=None,observer=None):
    n,kind,frames,*info=map(int,header.split()[1:])
    layers=[];raw=[]
    indices=[]
    for _ in range(2):
        key,*values=next(rows).split()
        if key!="X" or len(values)!=4*n:raise ValueError("Invalid spatial seed")
        indices.append(list(zip(map(int,values[::2]),map(int,values[1::2]))))
    key,*occupied=next(rows).split()
    if key!="T": raise ValueError("Invalid building mask")
    def record(row):
        layer=[]
        while row.startswith('+'):
            layer.append(tuple(map(int,row.split()[1:])))
            row=next(rows)
        initial,globals_=seed(row)
        return initial,layer,globals_
    turrets=[]
    for j in range(n):
        row=next(rows)
        if row.startswith("S"):
            model,secondary,_=record(next(rows))
            turrets.append((j+1,model,secondary))
            row=next(rows)
        initial,layer,global_state=record(row)
        layers.append(layer);raw.append(initial)
    restore(raw+[s for _,s,_ in turrets],*global_state,50,
            layers+[images for _,_,images in turrets],large=True)
    if os.getenv("SD_EXTRA249"):uc.mem_write(0x6bb210,strength)
    if kind in (57,58):
        byte(0x58d2b0+29,int(kind==58))
        if info[0]==38:
            assert all(bool(v[55]&0x10000000)==(kind==58) for v in raw)
    if turrets:
        # The turret is a separate unit but is updated via its parent, never
        # a second time in the visible list or as a second physical obstacle.
        write(unit(n)+4,0)
        write(0x628434,unit(n))
        for index,(parent,_,_) in enumerate(turrets,n+1):
            sub=unit(index);body=unit(parent)
            write(sub,0);write(sub+4,0)
            write(body+0x70,sub);write(sub+0x70,body)
            uc.mem_write(sub+0x13c,bytes([255])*16)
        load_index([box(v[25]&65535,v[10]&65535,v[10]>>16) for v in raw])
    geo.install(uc,write,w)
    if geometry:geometry.install(unit,n+len(turrets),read,write,r)
    mapping={v[1]:i for i,v in enumerate(raw,1)}
    for axis,base in enumerate((0x66ff78,0x6769b8)):
        sides=collections.Counter()
        for j,(pointer,value) in enumerate(indices[axis]):
            i=mapping[pointer];side=sides[i];sides[i]+=1
            assert side<2
            write(base+8*j,i);write(base+8*j+4,value)
            write(unit(i)+0x13c+axis*8+4*side,j)
    for tile in occupied:
        addr=0xc00000+int(tile)*4
        write(addr,read(addr)|0x8000000)
    for v in raw:
        off=48*(v[25]&65535)+4*(v[19]&255)
        for base in (0x582324,0x584de4):
            if base==0x582324 or v[55]&1:write(base+off,read(base+off)+1)
    # Both human sides have the same technology access in these fixtures.
    for k in range(44):
        byte((0x58ce24+24 if k<24 else 0x58f038+20)+k,1)
        byte((0x58cf44+24 if k<24 else 0x58f128+20)+k,1)
    # The initial native records contain viewer-neutral image modes. Normal
    # unit creation has already finished for permanently cloaked units. Give
    # the PC its own local-visibility pass on that initial state only. No
    # actor, image or mode is overridden while either simulation advances.
    if os.getenv("SD_LAYERS") and not os.getenv("SD_NEUTRAL_SEED"):
        viewer=read(0x57f0b0)
        if viewer!=1:raise ValueError(("Expected PC player 0",viewer))
        for idx in range(1,n+1):
            actor=unit(idx)
            if read(actor+0xdc)&0x100 and read(actor+0xe4)&viewer:
                run(0x497ed0,read(actor+12))
    links=bool(os.getenv("SD_LINKS249"))
    if links:
        raw.extend(model for _,model,_ in turrets)
        for actor in range(n+1,n+1+len(turrets)):
            mapping[raw[actor-1][1]]=actor
        n=len(raw)
    layers_test=os.getenv("SD_LAYERS")
    lfirst={};lcounts=collections.Counter()
    lh,rh=hashlib.sha256(),hashlib.sha256()
    layer_split=0;stale=0
    poses=os.getenv("SD_POSES")
    profile=os.getenv("SD_PROFILE","")
    if poses:
        samples={}
    extras=os.getenv("SD_EXTRA249")
    fields=[offsets(v[25]&65535) for v in raw]
    for v,spans in zip(raw,fields):
        spans.extend([(20,24),(92,96)])
        if links:spans.extend([(0,3),(4,8)])
        if extras:
            # Live detection mask, secondary-order position, terrain exclusion
            # box, miss counter and unit strength, plus both fade counters.
            spans.extend([(228,236),(264,272),(304,306),(312,316),(130,132)])
            if (v[25]&65535) in (7,41,64):spans.append((208,212))
        if profile in ("timing","hangar") and (v[25]&65535) in (72,83):
            spans.extend([(166,167),(226,227)])
        if poses:
            # Main image script, current animation, wait, image ID, base and
            # facing frames. Exclude renderer-owned redraw bits. Check target
            # tags, order codes and positions for both leading queue entries.
            spans.extend([(104,108),(110,114),(124,130),(116,124),(316,332)])
        if v[25]&65535 in (7,41,64):spans.append((200,204))
    hosttags={0:0,**mapping}
    pctags={0:0,**{unit(i):i for i in mapping.values()}}
    mismatch={};cnt=collections.Counter()
    native=hashlib.sha256();retail=hashlib.sha256()
    pos=[[v[25]&65535,v[19]&255,v[10]&65535,v[10]>>16] for v in raw]
    divergent=0
    sync=0
    track=os.getenv("SD_TRACK249")
    command_tick=int(os.getenv('SD_ORDER_TICK250','1')) if observer is not None else 1
    if before_first_frame is not None:before_first_frame()
    for tick in range(1,frames+1):
        if 50 <= kind <= 54:
            # Same recorded command times. PC receives the original actor
            # ordering by slot remapping, with no frame corrections.
            first=4 if kind==52 else 100
            if tick==first or (kind!=51 and tick==first+2) or (kind==54 and tick==first+5):
                for v in sorted(raw,key=lambda v:-v[1]):
                    run(0x4e97c0,unit(mapping[v[1]]),())
        if tick==command_tick and 1060<=kind<1070:
            size,a,b,sx,sy=info[:5]
            owner=int(kind%10<5)
            actors=[v for v in sorted(raw[:2*size],key=lambda v:-v[1])if v[19]&255==owner]
            assert len(actors)==size
            write(0x512678,owner);write(0x51267c,owner)
            for idx in range(12):write(0x6284e8+owner*48+idx*4,unit(mapping[actors[idx][1]]) if idx<size else 0)
            uc.mem_write(0x728000,struct.pack('<BHHHHBB',21,sx,sy,0,228,14,0))
            run(0x4c2320,0x728000)
        if tick==1 and 1040<=kind<=1045:
            size,a,b,sx,sy=info[:5]
            # The stationary actor was placed first, before the moving group.
            actors=sorted(raw[:size+1],key=lambda v:-v[1])[1:]
            assert all((v[25]&65535)==b and (v[19]&255)==0 for v in actors)
            write(0x512678,0);write(0x51267c,0)
            for idx in range(12):write(0x6284e8+idx*4,unit(mapping[actors[idx][1]]) if idx<size else 0)
            order=(6,14,152)[(kind-1040)//2]
            uc.mem_write(0x728000,struct.pack('<BHHHHBB',21,sx,sy,0,228,order,0))
            run(0x4c2320,0x728000)
        if tick==1 and 500<=kind<900:
            size,a,b,sx,sy,dx,dy,seed_value=info[:8]
            write(0x512678,0);write(0x51267c,0)
            # Attached actors are observed after the root actors. They cannot
            # be selected independently by the terrain command.
            for idx in range(12):write(0x6284e8+idx*4,unit(idx+1) if idx<size else 0)
            uc.mem_write(0x728000,struct.pack('<BHHHHBB',21,dx,dy,0,b,(kind-500)%200,int(kind>=700)))
            run(0x4c2320,0x728000)
        if 900<=kind<980:
            size,a,b,sx,sy,dx,dy,seed_value=info[:8]
            group,mode=(kind-900)//20,((kind-900)%20)//4
            order=(6,8,14,152)[(kind-900)%4]
            if tick==1:
                actors=[v for v in sorted(raw,key=lambda v:-v[1]) if v[25]&65535==a and v[19]&255==0]
                assert len(actors)==size
                write(0x512678,0);write(0x51267c,0)
                for idx in range(12):write(0x6284e8+idx*4,unit(mapping[actors[idx][1]]) if idx<size else 0)
            def send(which,x,y,shift):
                uc.mem_write(0x728000,struct.pack('<BHHHHBB',21,x,y,0,228,which,int(shift)))
                run(0x4c2320,0x728000)
            if tick==1 and group==0:send(6,dx,dy,False)
            if mode==0 and tick==13:send(order,sx-142,sy-54,False)
            if mode==1 and tick==18:send(order,sx-142,sy-54,True)
            if mode==2 and tick==36:
                send(order,sx+84,sy-140,False)
                send(6,dx,dy,True)
            if mode==3 and tick==8:
                for turns in range(10):send(order,sx+(turns%3-1)*94,sy-18*(turns+1),True)
            if mode==4 and tick in (9,11,13,15):send(order,dx,dy-8*tick,tick==15)
        write(0x57f23c,tick)
        try:
            advance(0x4ed000)
            advance(0x48c3d0)
            if observer is not None and hasattr(observer,'effects'):observer.effects(tick,rows)
            amount=info[2]
            if amount and (kind in (80,82,84) or (tick==1 and kind in (73,74,75,78))):
                attacker=next(unit(j) for j in range(1,n+1) if r(unit(j)+0x4c,1)==1 and r(unit(j)+100,2)==0)
                for j in range(1,n+1):
                    victim=unit(j)
                    if r(victim+76,1)!=0 or r(victim+100,2)!=info[1]:continue
                    if kind in (80,82,84) and (r(victim+77,2)!=0 or read(victim+8)==0):continue
                    rw(UC_X86_REG_ECX,victim)
                    run(0x4797b0,amount*256,(attacker,1,1))
        except Exception:
            print('PC stop',header.strip(),tick,hex(rr(UC_X86_REG_EIP)),list(trace),file=sys.stderr)
            raise
        pcgame=struct.pack('<III',read(0x51ca14),read(0x59cca4),read(0x6283e8))
        money=struct.pack('<II',read(0x57f0f0),read(0x57f120))
        pcdata=uc.mem_read(unit(1),336*n)
        different=False
        layer_different=False
        for j in range(n):
            line=next(rows) if observer is None else observer.read(rows,tick,j,pcdata[j*336:(j+1)*336])
            op,f,rng,c1,c2,buf,*pics=line.split()
            if op!='@' or int(f)!=tick:raise ValueError('Invalid incoming frame')
            hostgame=struct.pack('<III',int(rng),int(c1)&0xffffffff,int(c2)&0xffffffff)
            if not j:
                retail.update(pcgame);native.update(hostgame)
                if hostgame!=pcgame:sync+=1
            left=bytearray(struct.pack('<84I',*struct.unpack('>84I',bytes.fromhex(buf)))+hostgame)
            right=pcdata[j*336:(j+1)*336]+pcgame
            if track:
                if not j:
                    hp=[struct.unpack_from("<I",buf,8)[0] for buf in (left,right)]
                elif j==1:
                    pair=[]
                    for buf,life in zip((left,right),hp):
                        pair.append([*struct.unpack_from("<HH",buf,40),*struct.unpack_from("<HH",buf,16),
                            buf[77],life,struct.unpack_from("<I",buf,336)[0]])
                    with open(track,'a')as log:print(json.dumps(pair,separators=(',',':')),file=log)
            right[240:248]=money
            for off in ((20,92,200) if (raw[j][25]&65535) in (7,41,64) else (20,92)):
                for data,ids in ((left,hosttags),(right,pctags)):
                    ptr=struct.unpack_from("<I",data,off)[0]
                    struct.pack_into("<I",data,off,ids.get(ptr,0xffffffff))
            if profile=="timing" and (raw[j][25]&65535) in (72,83):
                # The physical start of the circular production queue is
                # arbitrary. Preserve all entries in their logical order.
                for data in (left,right):
                    idx=data[164]
                    assert idx<5
                    old=data[152:162]
                    data[152:162]=old[2*idx:]+old[:2*idx]
                    data[164]=0
            # A missing native sprite cannot suppress PC image and order
            # decoding. Keep old observers' historical format unchanged.
            if poses and any(right[12:16]) and (any(left[12:16]) or getattr(observer,'independent_poses',False)):
                sp=struct.unpack_from("<I",right,12)[0]
                if links:
                    # Compare sprite type, elevation and true draw position.
                    right[0:2]=uc.mem_read(sp+8,2)
                    right[2]=r(sp+13,1)
                    right[4:8]=uc.mem_read(sp+20,4)
                    left[4:8]=left[12:16]
                im=read(sp+24)
                right[104:116]=bytes(12)
                right[124:132]=bytes(8)
                if im:
                    imdata=uc.mem_read(im,32)
                    right[104:112]=imdata[16:24]
                    right[112:114]=imdata[8:10]
                    right[124:128]=imdata[24:28]
                    right[128:130]=imdata[10:12][::-1]
                    if extras and right[129] in (2,4,5,7,12):
                        right[130:132]=uc.mem_read(im+48,2)
                if extras:
                    if left[129] not in (2,4,5,7,12):left[130:132]=bytes(2)
                    if (raw[j][25]&65535) in (7,41,64):
                        for data,ids in ((left,hosttags),(right,pctags)):
                            ptr=struct.unpack_from("<I",data,208)[0]
                            struct.pack_into("<I",data,208,ids.get(ptr,0xffffffff))
                q=struct.unpack_from("<I",right,116)[0]
                right[116:124]=bytes(8)
                right[316:332]=bytes(16)
                for offset,targetoff in [(116,324),(316,328)]:
                    if not q:break
                    qq=uc.mem_read(q,20)
                    struct.pack_into("<I",right,offset,qq[8]+1)
                    right[offset+4:offset+8]=qq[12:16]
                    right[targetoff:targetoff+4]=qq[16:20]
                    q=struct.unpack_from("<I",qq,4)[0]
                for off in (324,328):
                    for data,ids in ((left,hosttags),(right,pctags)):
                        ptr=struct.unpack_from("<I",data,off)[0]
                        struct.pack_into("<I",data,off,ids.get(ptr,0xffffffff))
            if layers_test:
                parts=[tuple(map(int,pix.split(','))) for pix in pics]
                sprites=[]
                sp=struct.unpack_from('<I',right,12)[0]
                if sp:
                    main=read(sp+24)
                    im=read(sp+28)
                    seen=set()
                    while im:
                        if im in seen or len(seen)>128: raise ValueError('Broken image chain')
                        seen.add(im)
                        buf=uc.mem_read(im,32)
                        word=lambda at:struct.unpack_from('<H',buf,at)[0]
                        sprites.append((word(8),word(12)&66,buf[10],buf[11],buf[14],buf[15],buf[22],buf[23],word(24),word(26),int(im==main)))
                        im=struct.unpack_from('<I',buf,4)[0]
                    if main and main not in seen:stale+=1
                fields_l=('image','flags','modifier','facing','x','y','animation','wait','base','frame')
                for h,collection in ((lh,parts),(rh,sprites)):
                    h.update(struct.pack('<I',len(collection)))
                    for im in collection:h.update(struct.pack('<10H',*im[:10]))
                changed=set()
                if len(parts)!=len(sprites):changed.add('count')
                if [x[0] for x in parts]!=[x[0] for x in sprites]:changed.add('images')
                else:
                    for x1,x2 in zip(parts,sprites):
                        for col,key in enumerate(fields_l):
                            if x1[col]!=x2[col]:changed.add(key)
                for key in sorted(changed):
                    lfirst.setdefault(key,[tick,j,parts,sprites])
                    lcounts[key]+=1
                if observer is not None:observer.images(tick,j,parts,sprites,left,right)
                if changed:layer_different=True
            x=projected(left,fields[j]);y=projected(right,fields[j])
            native.update(x);retail.update(y)
            if x==y and (j or hostgame==pcgame):continue
            different=True
            if bool(x[0])!=bool(y[0]):
                mismatch.setdefault('present',[tick,j,int(x[0]),int(y[0])]);cnt['present']+=1
            if x[0] and y[0]:
                spans=fields[j]
            else:spans=[]
            for lo,hi in spans+([(336,348)] if not j else []):
                if left[lo:hi]==right[lo:hi]:continue
                for b in range(lo,hi):
                    if left[b]!=right[b]:
                        name=hex(b)
                        if poses and name not in samples:
                            g,h=(104,132) if b<132 else (316,332)
                            samples[name]=[tick,j,left[g:h].hex(),right[g:h].hex()]
                        mismatch.setdefault(name,[tick,j,left[b],right[b]])
                        cnt[name]+=1
        if layer_different:layer_split+=1
        if different:divergent+=1
    print(json.dumps(dict(**({"audit":observer.result()} if observer is not None else {}),linked=links,extended=bool(extras),case=header.strip()[2:],frames=frames,start=pos,different=divergent,sync=sync,
        native=native.hexdigest(),pc=retail.hexdigest(),first=mismatch,counts=cnt,details=samples if poses else {},
        layers=dict(native=lh.hexdigest(),pc=rh.hexdigest(),different=layer_split,first=lfirst,counts=lcounts,detached=stale) if layers_test else {}),separators=(',',':')),flush=True)
if __name__=='__main__':
    for line in sys.stdin:
        if line.startswith('! '):play(line,sys.stdin)
