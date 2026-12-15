"""Recompute the release counters from the small, shareable result tables."""
import csv, gzip, json
from pathlib import Path
from collections import Counter
suite = Path(__file__).resolve().parent
def rows(p):
    source = gzip.open(p,'rt') if p.suffix=='.gz' else p.open()
    with source as f:
        return list(csv.DictReader(f))
def summarize(path):
    runs = rows(path/'runs.csv')
    waves = rows(path/'phases.csv.gz')
    waits = rows(path/'waits.csv.gz')
    decisions = rows(path/'routes.csv.gz')
    codes = {r['code'] for r in runs}
    assert len(codes)==64 and len(runs)==272
    assert len({(r['code'],r['mode'],r['profile']) for r in runs}) == len(runs)
    assert sum(int(r['routes']) for r in runs) == len(decisions)
    assert sum(int(r['checks']) for r in waits)==sum(int(r['attempts']) for r in runs)
    assert len({(r['case'],r['index']) for r in decisions})==len(decisions)
    by_mode = {}
    for mode,flag in [('Normal','0')]:
        cases = [r for r in runs if r['mode']==mode]
        assert Counter(r['profile'] for r in cases)==dict(Idle=64,Attack=64,Defend=64,Raid=64,**{'Survival stress':16})
        routes = [r for r in decisions if r['case'].split('-')[2]==flag]
        mismatches = sum(any(r['native_'+key]!=r['pc_'+key] for key in ('stage','goal','rng')) for r in routes)
        omega = [r for r in waves if r['case']=='510-4-'+flag and r['phase']=='2' and int(r['members'])>0]
        assert {r['owner'] for r in omega}=={'0','1','6'}
        def total(k):
            return sum(int(r[k]) for r in cases)
        assert total('routes')==len(routes)
        by_mode[mode]=dict(entries=len({r['code'] for r in cases}), runs=len(cases), frames=total('frames'),
             routes=len(routes), selectorDifferences=mismatches, over3000=total('over3000'),
             maximumRetrySpan=max(int(r['max_wait']) for r in cases), nonemptyDepartures=total('nonempty_departures'),
             omegaStressWaves=dict(sorted(Counter(r['owner'] for r in omega).items())))
    restores = rows(path/'continuations.csv')
    assert len({tuple(t[k] for k in ('code','style','hard','checkpoint')) for t in restores})==len(restores)
    assert {r['code'] for r in restores} == codes
    assert len(restores)>=133
    for style in ['0','1']:
        for level in ['0']:
            assert {t['code'] for t in restores if t['style']==style and t['hard']==level}==codes
    failures = sum(t['bytes_equal']!='1' or t['first_game_diff']!='-1' or t['first_ai_diff']!='-1' or not 0<int(t['length'])<=720 for t in restores)
    older = rows(path/'migration.csv')
    assert len(older)==19 and len({r['code'] for r in older})==16 and all(0<int(r['steps'])<=150 for r in older)
    openings={}
    for build in (254,255):
        actors=rows(path/f'openings{build}.csv')
        assert {r['code'] for r in actors}==codes
        openings[str(build)]=[sum(int(r['buried_'+str(f)]) for r in actors) for f in [0,23,72,185,375]]
    assert openings['254'][:4]==[37]*4 and openings['255'][:4]==[37]*4
    assert (path/'control255.csv').read_bytes()==(suite.parent/'compare254/control253.csv').read_bytes()
    pairs=json.loads((path/'paired.json').read_text())
    assert len(pairs)==9 and len({str(r['code']).rstrip('bc') for r in pairs})==7
    old=json.loads((path/'initial254.json').read_text())
    side={str(r['code']):r for r in old}
    assert len(old)==len(pairs)
    for r in pairs:
        base=side[str(r['code'])]
        assert (base['init_seed'],base['setup_draws'],base['pc_end'])==(r['init_seed'],r['setup_draws'],r['pc_end'])
        assert r['unpaired_pc']==base['unpaired_pc']==0
    def totals(entries):
        return dict(frames=sum(r['pairs'] for r in entries),allFields=sum(r['all_fields_match'] for r in entries),
                    mismatch={k:sum(r[k][0] for r in entries) for k in ('unit_totals','composition','stocks','stage','random','timer','thread_head')})
    def economy(index):
        entries=rows(path/f'workers{index}.csv')
        players={(r['code'],r['owner']) for r in entries if int(r['workers'])}
        working={(r['code'],r['owner'])for r in entries if int(r['harvesting'])}
        income=rows(path/f'eye{index}.csv.gz')
        assert len(income)==5001 and all(int(r['frame'])==i for i,r in enumerate(income))
        minerals=[int(r['minerals']) for r in income]
        return players, dict(owners=len(players), active=len(working), workerSamples=sum(int(r['workers'])for r in entries),
            miningSamples=sum(int(r['harvesting'])for r in entries), idleSamples=sum(int(r['idle'])for r in entries),
            eyeMineralIncreases=sum(minerals[i]-minerals[i-1]==8 for i in range(6,len(minerals))))
    oldOwners,oldEconomy=economy(254)
    newOwners,newEconomy=economy(255)
    assert oldOwners==newOwners
    assert newEconomy['active']==newEconomy['owners'] and newEconomy['eyeMineralIncreases']>0
    from measure import table
    from collections import defaultdict
    # PC and both native versions must be compared on identical frames.
    for r in pairs:
        name=str(r['code'])
        pc=table(suite.parent/'compare254/pc'/(name+'-pc.csv.gz'))
        before=table(path/(name+'-before.csv.gz'))
        local=table(path/(name+'-stardroid.csv.gz'))
        for build,summary in ((local,r),(before,side[name])):
            assert set(pc).issubset(build)
            assert all(len(x)==46 for x in build.values())
            assert summary['pairs']==len(pc)
            assert sum(pc[t]==build[t]for t in pc)==summary['all_fields_match']
            fields=dict(unit_totals=range(3,43,5),composition=range(4,43,5),
                        stocks=tuple(range(5,43,5))+tuple(range(6,43,5)),stage=range(7,43,5),
                        random=[2],timer=[1],thread_head=[43,44,45])
            for key,cols in fields.items():
                bad=[t for t in pc if any(pc[t][col]!=build[t][col]for col in cols)]
                assert [len(bad),min(bad,default=None)]==summary[key]
    omega=table(suite.parent/'compare254/pc/510-pc.csv.gz')
    native=table(path/'510-stardroid.csv.gz')
    def debits(traces):
        return [(t,traces[t-1][10]-traces[t][10]) for t in sorted(omega)
                if 2<t<=101 and t-1 in omega and traces[t-1][10]-traces[t][10] in (15,25)]
    costs=debits(omega)
    assert costs==debits(native) and len(costs)==15
    from statistics import median
    grid=rows(path/'first-strike-seeds.csv')
    assert len(grid)==48
    medians={}
    for build in ('254','255'):
        games=[r for r in grid if r['build']==build]
        assert [int(r['seed'])for r in games]==[1797266301+65537*n for n in range(24)]
        assert all(int(r['start'])==1883 and 1883<int(r['clear'])<=4000 for r in games)
        medians[build]=median(int(r['clear']) for r in games)
    recruitment={}
    for seed in ('1797266301','1797271372'):
        sample=rows(path/f'pending-{seed}.csv')
        assert [(int(r['training']),int(r['assigned']),int(r['ready'])) for r in sample]==[(i,4-i,int(i==0)) for i in range(4,-1,-1)]
        assembly=rows(path/f'assembly-{seed}.csv')
        assert assembly[0]['frame']=='1883' and assembly[0]['phase']=='1' and assembly[0]['assigned']=='0'
        assert assembly[-1]['phase']=='0' and assembly[-2]['phase']=='2' and int(assembly[-2]['assigned'])==4
        previous=0
        for row in assembly:
            n=int(row['assigned'])
            if n>previous:
                assert row['player_visit']=='1' and n+int(row['training_before'])<=int(row['requested'])
            previous=n
        recruitment[seed]=dict(start=int(assembly[0]['frame']),departure=int(assembly[-2]['frame']),
                               clear=int(assembly[-1]['frame']),projectedCounts=len(sample))
    other=rows(suite/'pc/first-strike-staging.csv')
    samples={int(r['frame']):r for r in other}
    assert samples[1920]['marines_training']=='3' and samples[1920]['marines_moving']=='1'
    assert samples[2240]['marines_training']=='0' and samples[2240]['marines_moving']=='4'
    assert samples[3375]['stage_plus_one']=='127' and samples[3376]['stage_plus_one']=='0'
    from replay_checks import validate
    detail=validate(path)
    return dict(firstStrikeMedians=medians,firstStrikeAssembly=recruitment,omegaOpeningDebits=[list(item) for item in costs],economy=dict(before=oldEconomy,after=newEconomy),extraRecordings=detail,independent=dict(before=totals(old),after=totals(pairs)),version='1.9.74',build=255, batches=by_mode, routeEntries=len({r['case'].split('-')[0] for r in decisions}),
        skirmishCheckpoints=len(rows(path/'control255.csv')),saveChecks=len(restores),saveFailures=failures,
        saveFrames=sum(int(r['length']) for r in restores),activeGatherSaves=sum(int(r['gathering'])>0 for r in restores),
        oldSaves=len({r['code']for r in older}),oldBlockedScripts=len(older),maximumMigrationSteps=max(int(r['steps'])for r in older),
        placedBurrowed=openings,pcTraces=len(pairs),pairedFrames=sum(r['pairs']for r in pairs),
        mismatchedFramesByField={k:sum(r[k][0]for r in pairs)for k in ('unit_totals','composition','stocks','stage','random','timer','thread_head')})
if __name__=='__main__':
    print(json.dumps(summarize(suite/'results'),indent=2))
