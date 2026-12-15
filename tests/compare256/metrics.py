"""Recompute the release counters from the small, shareable result tables."""
import csv, gzip, json, sys
from pathlib import Path
from collections import Counter
suite = Path(__file__).resolve().parent
sys.path.insert(0,str(suite.parent/'compare255'))
from measure import table
from replay_checks import validate
from recordings import validate as captures
from positions import summary as trajectories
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
    for build in (255,256):
        actors=rows(path/f'openings{build}.csv')
        assert {r['code'] for r in actors}==codes
        openings[str(build)]=[sum(int(r['buried_'+str(f)]) for r in actors) for f in [0,23,72,185,375]]
    assert openings['255'][:4]==[37]*4 and openings['256'][:4]==[37]*4
    assert (path/'control256.csv').read_bytes()==(suite.parent/'compare254/control253.csv').read_bytes()
    pairs=json.loads((path/'paired.json').read_text())
    assert len(pairs)==9 and len({str(r['code']).rstrip('bc') for r in pairs})==7
    old=json.loads((suite.parent/'compare255/results/paired.json').read_text())
    side={str(r['code']):r for r in old}
    assert len(old)==len(pairs)
    for r in pairs:
        base=side[str(r['code'])]
        assert (base['init_seed'],base['setup_draws'],base['pc_end'])==(r['init_seed'],r['setup_draws'],r['pc_end'])
        assert r['unpaired_pc']==base['unpaired_pc']==0
    def totals(entries):
        return dict(frames=sum(r['pairs'] for r in entries),allFields=sum(r['all_fields_match'] for r in entries),
                    mismatch={k:sum(r[k][0] for r in entries) for k in ('unit_totals','composition','stocks','stage','random','timer','thread_head')})

    for folder,entries in [(suite.parent/'compare255/results',old),(path,pairs)]:
        for record in entries:
            name=str(record['code'])
            reference=table(suite.parent/'compare254/pc'/(name+'-pc.csv.gz'))
            port=table(folder/(name+'-stardroid.csv.gz'))
            assert set(reference)<=set(port)
            assert record['pairs']==len(reference)
            assert reference[0][2]==port[0][2]==record['seed']
            assert record['all_fields_match']==sum(reference[t]==port[t] for t in reference)
            fields={'unit_totals':range(3,43,5),'composition':range(4,43,5),
                'stocks':[*range(5,43,5),*range(6,43,5)],'stage':range(7,43,5),
                'random':[2],'timer':[1],'thread_head':[43,44,45]}
            for key,columns in fields.items():
                differences=[t for t in reference if any(reference[t][n]!=port[t][n]for n in columns)]
                assert record[key]==[len(differences),min(differences,default=None)],(name,key)
    prior=rows(path/'legacy.csv')
    assert len({r['code'] for r in prior})==64 and all(0<int(r['steps'])<=160 for r in prior)
    return dict(capturesBefore=captures(suite/'before'),capturesAfter=captures(path),previousSaves=len(prior),byMode=by_mode,before=totals(old),after=totals(pairs),extra=validate(path),
        trajectoriesBefore=trajectories(suite/'before'),trajectoriesAfter=trajectories(path),
        skirmishCheckpoints=len(rows(path/'control256.csv')),saveChecks=len(restores),saveFailures=failures,
        saveFrames=sum(int(r['length'])for r in restores),activeGatherSaves=sum(int(r['gathering'])>0 for r in restores),
        oldSaves=len({r['code']for r in older}),oldBlockedScripts=len(older),maximumMigrationSteps=max(int(r['steps'])for r in older),
        placedBurrowed=openings,pcTraces=len(pairs))
if __name__=='__main__':
    print(json.dumps(summarize(suite/'results'),indent=2))
