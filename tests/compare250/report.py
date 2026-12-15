"""Build an offline frame viewer from the release evidence."""
from collect import *

def build(folder,target):
    doc=json.loads(gzip.decompress((folder/'observations250.json.gz').read_bytes()))
    checks=load(folder/'checks250.json')
    peer=load(validation/'parity249.json')
    def tab(r,block):
        a=r['audit']
        k=r['case'].split()[1]
        if state(r):
            flag=({'78':'Damage after removal','91':'Queue slots'}.get(k,'State difference') if block=='stress' else 'State difference')
        elif a['pathCounts']:flag='Region' if set(a['pathCounts'])=={'regions'} else 'Other path'
        elif r['different']or a['role']:flag='Primary image'
        else:flag='Match'
        first=min([i[0] for i in r['first'].values()]+[i[0] for i in a['pathFirst'].values()]+
                  [i[0] for i in r['layers']['first'].values()]or[0])
        return [r['suite'].replace('_',' '),r['case'],r['frames'],flag,first,block]
    matrix=[tab(q,part)for part,rows in doc['blocks'].items()for q in rows]
    extra=[tab(q,'stress')for q in doc['stress']]
    replay=[[r['map'],r['id'],r['frames'],'Partial' if 'continued'in r else 'Complete',
        r['total']-r['frames'],r['file']]for r in peer['replays']]
    replay.sort(key=lambda row:row[1]!='r3f5d3ad4a')
    death={3:'Scourge',41:'Mutalisk',45:'Overlord'}
    reuse=[[death[e['live'][1]],key,e['actor']+1,('Large' if e['live'][0]==58 else 'Small'),e['tick'],'recycled']
           for key,events in doc['reused'].items() for e in events]
    info={'reuse':reuse,'totals':checks['field'],'main':matrix,'edge':extra,'replay':replay,'tracks':doc['tracks']['tracks'],
          'apk':load(validation/'android-default250.json')['apkSha256'],'exe':doc['exe'],'rev':peer['revision']}
    template=Path(__file__).with_name('viewer.html').read_text()
    target.write_text(template.replace('/*RECORDS*/',json.dumps(info,separators=(',',':')).replace('<','\\u003c')))
if __name__=='__main__':build(Path(sys.argv[1]),Path(sys.argv[2]))
