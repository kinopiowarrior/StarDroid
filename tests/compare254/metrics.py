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
    assert len(codes)==64 and len(runs)==544
    assert len({(r['code'],r['mode'],r['profile']) for r in runs}) == len(runs)
    assert sum(int(r['routes']) for r in runs) == len(decisions)
    assert sum(int(r['checks']) for r in waits)==sum(int(r['attempts']) for r in runs)
    assert len({(r['case'],r['index']) for r in decisions})==len(decisions)
    by_mode = {}
    for mode,flag in [('Normal','0'), ('Hard','1')]:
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
    assert len(restores)>=266
    for style in ['0','1']:
        for level in ['0','1']:
            assert {t['code'] for t in restores if t['style']==style and t['hard']==level}==codes
    failures = sum(t['bytes_equal']!='1' or t['first_game_diff']!='-1' or t['first_ai_diff']!='-1' or not 0<int(t['length'])<=720 for t in restores)
    older = rows(path/'migration.csv')
    assert len(older)==19 and len({r['code'] for r in older})==16 and all(0<int(r['steps'])<=150 for r in older)
    openings={}
    for build in (253,254):
        actors=rows(path/f'openings{build}.csv')
        assert {r['code'] for r in actors}==codes
        openings[str(build)]=[sum(int(r['buried_'+str(f)]) for r in actors) for f in [0,23,72,185,375]]
    assert openings['254'][:4]==[37]*4 and openings['253'][:2]==[37,0]
    assert (path/'control254.csv').read_bytes()==(suite/'control253.csv').read_bytes()
    pairs=json.loads((path/'paired.json').read_text())
    assert len(pairs)==9 and len({str(r['code']).rstrip('bc') for r in pairs})==7
    return dict(version='1.9.73',build=254, batches=by_mode, routeEntries=len({r['case'].split('-')[0] for r in decisions}),
        skirmishCheckpoints=len(rows(path/'control254.csv')),saveChecks=len(restores),saveFailures=failures,
        saveFrames=sum(int(r['length']) for r in restores),activeGatherSaves=sum(int(r['gathering'])>0 for r in restores),
        oldSaves=len({r['code']for r in older}),oldBlockedScripts=len(older),maximumMigrationSteps=max(int(r['steps'])for r in older),
        placedBurrowed=openings,pcTraces=len(pairs),pairedFrames=sum(r['pairs']for r in pairs),
        mismatchedFramesByField={k:sum(r[k][0]for r in pairs)for k in ('unit_totals','composition','stocks','stage','random','timer','thread_head')})
if __name__=='__main__':
    print(json.dumps(summarize(suite/'results'),indent=2))
