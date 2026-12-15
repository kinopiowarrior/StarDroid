"""Keep the SC4J references intact. Require both streams from every file.

The old runner returns 1 when the simulator differs. Check each row strictly
and require exact measurements for the two independent PC investigations.
"""
from pathlib import Path
import sys,json,subprocess
here=Path(__file__).resolve().parent
validation=here.parents[1]/'validation'
read=lambda p: json.loads(p.read_bytes())
def validate(rows,refs):
    known=read(validation/'replay-differences251.json')
    assert set(known)=={'r11e440bc6','r7a46d8dfd'}
    assert len({r['id'] for r in rows})==len(refs)==422
    for actual,ref in zip(rows,refs,strict=True):
        assert all(actual[k]==ref[k] for k in ('id','sha','frames'))
        key=ref['id']
        if key in known:
            assert 'continued' not in ref
            assert ref['ref']==known[key]['simulator'] and ref['ref']!=actual['hashes']
            assert actual['hashes']==known[key]['observed'],key
        else:assert actual['hashes']==ref['ref'],key
        if 'continued'in ref:
            assert actual['resumed']==[ref['continued']['traces'][k][0] for k in ('main','detail')]
    return len(rows)-len(known)
if __name__=='__main__':
    assert __debug__
    out=Path(sys.argv[sys.argv.index('--out')+1])
    if any(out.glob('*.json')):raise ValueError('Choose a new output folder')
    process=subprocess.run([sys.executable,here.parent/'compare250/replays.py',*sys.argv[1:]],check=False)
    if process.returncode!=1:raise RuntimeError(('Unexpected simulator run status',process.returncode))
    refs=read(validation/'parity249.json')['replays']
    matched=validate([read(out/(r['id']+'.json'))for r in refs],refs)
    print(matched,'simulator matches. Two differences require the separate PC checks in events.py.')
