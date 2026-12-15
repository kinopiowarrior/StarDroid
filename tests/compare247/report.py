"""Render an offline replay browser from the validation reports."""
import argparse,collections,json,re
from pathlib import Path
here=Path(__file__).resolve().parent
root=here.parents[1]/'validation'
p=argparse.ArgumentParser()
p.add_argument('output',type=Path)
p.add_argument('--input',type=Path,default=root/'parity247.json')
a=p.parse_args()
doc=json.loads(a.input.read_bytes())
seq=json.loads((root/'sequences247.json').read_bytes())
routes=json.loads((root/'regions247.json').read_bytes())
stats=collections.defaultdict(lambda:[0,0,0])
for entry in seq['cases']:
    s=stats[re.sub('[0-9]+$','',entry['group'])]
    s[0]+=1
    s[1]+=entry['frames']
    s[2]+=entry.get('beforeRecall',{}).get('different',0)
doc['tests']=stats
doc['regions']=[dict(map=q['map'],links=q['links']['testCount'],before=q['links']['priorDifferences'],tiles=q['cells']) for q in routes['layouts']]
assert doc['totals']['full']==118 and doc['totals']['allMatched']==117 and doc['totals']['frames']==3703604 and doc['totals']['splits']==1
assert seq['sequences']==491 and seq['frames']==141574 and seq['split']==seq['sync']==0
assert routes['before']==7482 and routes['queries']==60653 and routes['after']==0
template=(here/'audit.html').read_text()
payload=json.dumps(doc,separators=(',',':'),ensure_ascii=True).replace('<',r'\u003c')
a.output.write_text(template.replace('/*RECORDS*/null',payload))
