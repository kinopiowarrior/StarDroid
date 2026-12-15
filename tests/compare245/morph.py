"""PC 1.16.1 group morph. Feed two larva records from field.cpp on stdin."""
from duel import *

source = sys.stdin.read().splitlines()

def probe(supply, money, unit_type, rev):
    raw=[];layers=[]
    layer=[]
    for line in source:
        if line.startswith('+ '):layer.append(tuple(map(int,line.split()[1:])))
        if line.startswith('@ 0 '):
            initial,gs=seed(line)
            raw.append(initial);layers.append(layer)
            layer=[]
    restore(raw,*gs,50,layers,large=True)
    geo.install(uc,write,w)
    write(0x512678,0);write(0x51267c,0);write(0x512684,11);write(0x6509b0,11)
    write(0x582144,supply);write(0x582174,0);write(0x57f0f0,money);write(0x57f120,900)
    for i in range(228):byte(0x57f27c+i,1)
    byte(0x57eee8,2)
    for i in (1,2):
        u=unit(i)
        byte(u+77,77);byte(u+78,0)
        for j in range(5):w(u+0x98+2*j,228,2)
        write(0x6284e8+(i-1)*4,unit(3-i if rev else i))
    write(0x6284f0,0)
    write(0x74f000,35+unit_type*256)
    run(0x4c1990,0,(0x74f000,))
    def sample():
        return [read(0x57f0f0), read(0x582174), *[(r(u+100,2),r(u+77,1),r(u+0x98,2)) for u in [unit(1),unit(2)]]]
    before=sample()
    for tick in range(1,2):
        write(0x57f23c,tick)
        advance(0x4ed000)
        advance(0x48c3d0)
    # The other larva has no parent in this isolated scene. Its idle
    # behavior is outside the comparison. Check the egg and refund only.
    after=sample()
    count = min(2, money // 50) if supply else 0
    paid = min(count, supply // 2)
    accepted = [int(u[1] == 42 and u[2] == unit_type) for u in before[2:]]
    eggs = [int(u[0] == 36) for u in after[2:]]
    expected = [int(i < count) for i in range(2)]
    if rev:
        expected.reverse()
    assert before[:2] == [money - 50*count, 0] and accepted == expected
    assert after[:2] == [money - 50*paid, 2*paid]
    assert eggs == (expected if count <= 1 else [1, int(paid == 2)])
    return dict(freeSupply=supply//2, minerals=money, reversed=rev, queued=accepted,
                eggs=eggs, charged=money-before[0], refunded=after[0]-before[0])

results=[probe(cap*2, funds, 41, rev) for cap in range(3)
         for funds in (0, 50, 100, 200) for rev in (False, True)]
print(json.dumps(results, indent=2))
