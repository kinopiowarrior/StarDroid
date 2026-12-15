"""Revisit historic cases where the additional PC effect pass changed
the projected primary image record, keeping both original and repeat data."""
from collect import *
def prepare(folder):
    prior=load(validation/'observations250.json.gz')
    archive={q['case']:q for block in [*prior['blocks'].values(),prior['stress']]for q in block}
    now={k:r for name in ('base','edge','lanes','capacity')for k,r in read(folder/name).items()}
    assert now.keys()==archive.keys()
    changed=[{k:r[k] for k in ('suite','case','linked','extended')}for k,r in archive.items()if now[k]['pc']!=r['pc']]
    assert len(changed)==356 and not set(x['case']for x in changed).intersection(read(folder/'lanes'))
    for q in changed:q['suite']='revisit'
    for full in (False,True):
        batch=[q for q in changed if ('58'in q['case'].split()[4:6])==full]
        key='classic'if full else 'regular'
        (folder/(key+'.json')).write_text(json.dumps(dict(cases=batch))+'\n')
        print(key,len(batch))
if __name__=='__main__':prepare(Path(sys.argv[1]))
