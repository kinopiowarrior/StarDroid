"""Fighter production through empty queues and damage on the expiry boundary."""
from pathlib import Path
import random,json,sys
rng=random.Random(1161251)
cases=[]
def add(suite,kind,frames,n,a,b,sx=944,sy=944,dx=1084,dy=944):
    case=(2,kind,frames,n,a,b,sx,sy,dx,dy,rng.randrange(1,1<<29),rng.randint(1,10))
    cases.append(dict(suite=suite,case=' '.join(map(str,case))))
for a in (72,83):
    for n in range(1,6):
        for side in (0,1):
            for k in (90,91):
                add('production',k,((n+1)*(285 if a==72 else 135)) if k==91 else 270,n,a,side)
for a in (0,1,2,3,5,7,8,9,11,12,30,32,34,37,38,39,40,41,42,43,44,45,46,47,50,58,60,61,62,63,64,65,66,67,68,69,71,72,83,84,103,106,108,109,111,112,124,125,131,144,154,156,162):
    for hp,amount in ((13,1),(20,19),(9,9),(5,11)):
        add('expiry',78,127,hp,a,amount)
# Direct post-expiry hits on these actors address a sprite that has
# already been released. Retain them separately as native guard tests.
def gone(q):
    return q['suite']=='expiry' and int(q['case'].split()[4]) in (40,45,62)
for name,keep in [('add',False),('removed',True)]:
    selected=[q for q in cases if gone(q)==keep]
    (Path(sys.argv[1])/(name+'.json')).write_text(json.dumps(dict(cases=selected),separators=(',',':'))+'\n')

# Rebuild the case lists in their original order from the immutable
# archived inputs. No expected state is injected after tick zero.
import gzip
folder=Path(sys.argv[1])
document=json.loads(gzip.decompress((Path(__file__).resolve().parents[2]/'validation/observations250.json.gz').read_bytes()))
def save(name,rows):
    (folder/(name+'.json')).write_text(json.dumps(dict(cases=rows),separators=(',',':'))+'\n')
def inputs(items):
    return [{k:r[k] for k in ('suite','case','extended','linked')} for r in items]
base=inputs([x for name,block in document['blocks'].items() if name!='terrain' for x in block])
save('base',base)
save('lanes',inputs(document['blocks']['terrain']))
save('edge',inputs(document['stress']))
training=[]
buildings=[(106,[7]),(111,[0,1,32,34]),(113,[2,3,5]),(114,[8,9,11,12,58]),
           (154,[64]),(160,[65,66,67,61]),(155,[69,83,84]),(167,[60,70,71,72])]
for parent,units in buildings:
    for unit in units:
        for size in (1,2,5):
            ticks=min(3000,960*size)
            training.append(dict(suite='train',case=f'1 1150 {ticks} {size} {parent} {unit} 944 944 1112 924 {34011435+len(training)} 2'))
save('train',training)

# Ordinary orders, with no direct damage injection. Use the same opponents
# at multiple offsets around the flight and removal boundaries.
air=[8,9,11,12,42,43,44,45,47,58,60,62,69,70,71,72,84]
ground=[0,1,2,3,5,7,32,34,37,38,39,40,41,46,50,64,65,66,67,68,83,103]
lifetime=[]
clock=random.Random(11612517)
for target in ground+air:
    for attacker in ([3,43,66] if target in air else [2,30,66]):
        for ticks in [1,4,8,12,16,24,32,48]:
            sx,sy=clock.choice([(1008,1712),(520,940),(1256,1696)])
            kind=1100 if target==40 else 1101
            x=sx+clock.choice([86,106,136,168])
            y=sy+clock.choice([-24,0,16])
            raw=(2,kind,128,ticks,target,attacker,sx,sy,x,y,clock.randrange(1,1<<29),clock.randrange(1,11))
            lifetime.append(dict(suite='lifetime',case=' '.join(map(str,raw))))
save('lifetime',lifetime)
# Check the whole Valkyrie set against the original allocation limits,
# including low-pressure controls where the smaller fixture should agree.
save('capacity',[r for r in base if '58' in r['case'].split()[4:6]])
# Unit targets and matched point targets. Test one and two simultaneous
# casters, three movement directions and four ranges.
web=[]
for target in [7,37,38,39]:
    for count in [1,2]:
        for distance in [96,152,207,260]:
            for direction in range(3):
                number=425342+len(web)
                for style in [0,3]:
                    values=(1+count,1160+direction+style,160,count,60,target,944,944,944+distance,944,number,3)
                    web.append(dict(suite='webTarget'if style==0 else 'webPoint',case=' '.join(map(str,values))))
# Vary when the target expires during casting. Both engines receive
# the timer as initial data. The impact coordinates are never injected.
for delay in range(6,12):
    for target in [7,37,38,39]:
        for count in [1,2]:
            for direction in range(3):
                number=655102+len(web)
                for style in [0,3]:
                    job=1170+10*(delay-6)+direction+style
                    values=(1+count,job,64,count,60,target,965,504,1117,504,number,3)
                    web.append(dict(suite='expireTarget'if style==0 else 'expirePoint',case=' '.join(map(str,values))))
save('web',web)
area=[]
for spell,(name,caster) in enumerate([('plague',46),('swarm',46),('stasis',71),('maelstrom',63)]):
    for target in [0,7,37,39]:
        for delay in [1,4,5,6,7,8,9,10,11,12]:
            for direction in range(3):
                seed=3503154+len(area)
                for style in [0,3]:
                    code=1300+10*spell+direction+style
                    vals=(7,code,72,delay,caster,target,1040,1540,1240,1540,seed,3)
                    area.append(dict(suite=name+('Target'if style==0 else 'Point'),case=' '.join(map(str,vals))))
save('area',area)

# Extend the paired spell coverage to energy, shields, damage over time
# and slowing effects. Use the same moving subjects for both order types.
cross=[]
for spell,(name,caster) in enumerate([('emp',9),('storm',67),('ensnare',45)],4):
    for target in (7,37,65,66,67,71):
        for delay in (1,4,6,7,8,9,10,11,12,15,19,23):
            for direction in range(3):
                seed=7354012+len(cross)
                for style in (0,3):
                    code=1300+10*spell+direction+style
                    vals=(7,code,136,delay,caster,target,1040,1540,1240,1540,seed,3)
                    cross.append(dict(suite=name+('Target' if style==0 else 'Point'),case=' '.join(map(str,vals))))
save('cross',cross)
rallies=[]
for q in training:
    words=q['case'].split()
    words[1]='1151'
    rallies.append(dict(suite='rally',case=' '.join(words)))
save('rallies',rallies)

# Later attacks and repeat orders allow two consecutive projectile
# and path reuses in a single encounter. The two sides have no AI.
probes=[]
dr=random.Random(116125111)
def trial(name,count,mode,ticks,n,a,b):
    sx,sy=dr.choice([(520,940),(1008,1712),(1256,1696),(930,930)])
    dx=sx+dr.choice([122,164,203,251,292,338])
    dy=sy+dr.choice([-53,-12,25,48])
    probes.append(dict(suite=name,case=' '.join(map(str,(count,mode,ticks,n,a,b,sx,sy,dx,dy,dr.randint(1,2**29),dr.randint(1,10))))))
for a,b in [(43,66),(43,3),(43,58),(43,62),(43,8),(43,47),(58,42),(62,70),(60,44),
            (70,58),(12,44),(12,43),(8,8),(47,12),(47,62),(62,9),(44,30),(11,70)]:
    for n in (1,3,5):
        for mode in (20,21,22,23):
            trial('airwave',2*n,mode,304,n,a,b)
for a,b in [(37,0),(37,65),(38,66),(39,3),(37,2),(5,2),(65,32),(0,32),(30,65),(30,39),
            (61,103),(103,30),(83,2),(50,7),(7,41),(64,41),(68,39),(40,32)]:
    for n in (1,3,5):
        for mode in (20,21,22,23):
            trial('clashes',2*n,mode,304,n,a,b)
for a in (7,41,64):
    for mode in range(10,15):
        for n in (1,3,5,8):
            trial('hauling',n+(3 if mode==14 else 2),mode,688,n,a,0)
for a in (0,2,7,32,34,37,38,39,41,61,64,65,66,68,83):
    for b in (11,69):
        for n in (1,4):
            for mode in (32,33):
                trial('pickup',n+1,mode,342,n,a,b)
save('repeat',probes)
boarding=[]
for index,(name,caster) in enumerate([('loadWeb',60),('loadPlague',46),('loadEnsnare',45),('loadPursuit',66)]):
    for transport in range(4):
        for passenger in (0,7,37,38,65,66):
            for gap in (1,3,6,9,12,16,24,32):
                vals=(3,1400+10*index+transport,128,gap,caster,passenger,1008,1712,1152,1712,724560+len(boarding),3)
                boarding.append(dict(suite=name,case=' '.join(map(str,vals))))
save('boarding',boarding)

# Approach from the opposite side with a fast ground unit or a flyer.
# Pair casts on units with casts on points. Keep the same random seed.
cases=[]
for spell,caster in enumerate((46,46,71,63,9,67,45)):
    for target in (2,8,43,70):
        for delay in (1,10):
            for direction in range(3):
                seed=991941+len(cases)
                for style in (0,3):
                    code=1300+10*spell+direction+style
                    case=f'7 {code} 112 {delay} {caster} {target} 1500 1540 1240 1540 {seed} 3'
                    cases.append(dict(suite='fastTarget' if not style else 'fastPoint',case=case))
save('fast',cases)
cases=[]
for parent,unit in [(106,7),(111,0),(113,2),(114,8),(154,64),(160,65),(155,69),(167,60)]:
    for size in (3,4):
        for mode in (1150,1151):
            case=f'1 {mode} 2800 {size} {parent} {unit} 944 944 770 988 {4543678+len(cases)} 3'
            cases.append(dict(suite='midQueue',case=case))
save('mid',cases)
