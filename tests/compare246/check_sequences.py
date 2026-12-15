"""Validate every row and bind results to the requested real-PC test matrix."""
from pathlib import Path
import hashlib,json,sys
here=Path(__file__).resolve().parent
def examine(folder,tsv):
    indexed={}
    for f in sorted(folder.glob('*.jsonl')):
        game,group=f.stem.split('-',1)
        for row in map(json.loads,f.open()):
            key=(game,group,row['case'].split(' ',1)[1])
            if key in indexed:raise ValueError(f'Duplicate test {key}')
            if row['different'] or row['sync'] or row['native']!=row['pc']:raise ValueError(f'Unresolved {key}')
            if 'before' not in row:raise ValueError('Expected a comparison against the prior build')
            indexed[key]=dict(game=game,group=group,**row)
    requested=[tuple(line.split('\t')) for line in tsv.read_text().splitlines()]
    assert len(indexed)==len(requested) and set(indexed)==set(requested)
    return [indexed[k] for k in requested]
old=examine(Path(sys.argv[1]),here.parent/'compare245/series.tsv')
new=examine(Path(sys.argv[2]),here/'commands.tsv')
items=old+new
summary=dict(version="1.9.65",build=246,previous="1.9.64",
    exe_sha256="ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46",
    prior_suite=len(old),added=len(new),frames=sum(x['frames'] for x in items),
    old_divergent_ticks=sum(x['before']['different'] for x in items),
    old_divergent_cases=sum(bool(x['before']['different']) for x in items),
    different=sum(x['different'] for x in items))
print(summary)
Path(sys.argv[3]).write_text(json.dumps(dict(**summary,cases=items),indent=2)+'\n')
