#!/usr/bin/env python3
"""Review deterministic simulation operations and public native/serialization contracts."""
import argparse
from collections import Counter, defaultdict
from difflib import unified_diff
import re
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / 'tests/contracts198'
SIM = ('native-engine/bwgame.h','native-engine/actions.h','native-engine/eud*.h',
       'native-engine/iscript*.h','native-engine/ctf*.h','native-engine/web/campaign_ai.h',
       'native-engine/web/aiscript*.h','native/multiplayer.h','native/retail_lan*.h','native/replay_schedule*.h',
       'native/match_options*.h','native/hero_mode.h','native/save_state.h')
JAVA = 'app/src/main/java/org/openbw/androidtest'
# Keep line boundaries so the guard can point to the exact reviewed operation.
NONCODE = re.compile(r'''//[^\n]*|/\*.*?\*/|R"(?P<delim>[\w]{0,16})\(.*?\)(?P=delim)"|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*' ''',re.S|re.X)
def code(s, strings=False):
    def blank(m):
        v=m.group()
        if strings and not v.startswith(('/',)):return v
        return ''.join('\n' if c=='\n' else ' ' for c in v)
    return NONCODE.sub(blank,s)

def norm(s):
    return ' '.join(s.split())

def load_sim(root):
    files=sorted({p for pattern in SIM for p in root.glob(pattern)})
    if not (root/'native-engine/bwgame.h').exists():raise ValueError('Run scripts/prepare_native.py before the guard.')
    return {str(p.relative_to(root)):code(p.read_text()) for p in files}

CLOCK=r'\b(?:steady_clock|system_clock|high_resolution_clock|clock_gettime|gettimeofday|time|clock|timespec_get|SDL_GetTicks(?:64)?|GetTickCount(?:64)?|QueryPerformanceCounter)\s*(?:::|\()'
RANDOM=r'\b(?:rand|srand|rand_r|random|srandom|drand48|arc4random(?:_uniform)?|random_device|default_random_engine|mt19937(?:_64)?)\b'
FLOAT=r'\b(?:float|double|(?:sqrt|fmod|pow|sin|cos|atan2)f?)\b|(?<![\w.])(?:\d+\.\d*|\.\d+|\d+[eE][+-]?\d+)(?:[fFlL])?\b'
HASH_TYPE=r'\b(?:unordered_(?:multi)?(?:map|set)|a_unordered_map|hash_map|hash_set)\b'
def simulation(files):
    names=set()
    for src in files.values():
        for decl in re.finditer(HASH_TYPE+r'\s*<[^;{}]{1,400}>\s+([^;{}()]+);',src):
            for field in decl[1].split(','):
                m=re.match(r'\s*(\w+)',field)
                if m:names.add(m[1])
    # Propagate ordinary aliases to existing hash containers before checking loops.
    aliases=re.compile(r'\b(?:auto|const\s+auto)\s*[&*]*\s*(\w+)\s*=\s*([\w.>\-]+)\s*;')
    for _ in range(3):
        for src in files.values():
            for m in aliases.finditer(src):
                if re.split(r'\.|->',m[2])[-1] in names:names.add(m[1])
    field='(?:'+ '|'.join(re.escape(n) for n in sorted(names))+')' if names else r'(?!)'
    rules=[('clock',CLOCK),('random',RANDOM),('floating-point',FLOAT),('hash-container',HASH_TYPE),
        ('hash-traversal',r'\bfor\s*\([^;()]*:\s*(?:[\w.>\-]+\s*)?\b'+field+r'\b\s*\)|\b'+field+r'\s*\.\s*c?begin\s*\(')]
    rows=Counter()
    for path,src in files.items():
        for category,pat in rules:
            for m in re.finditer(pat,src):
                start=src.rfind('\n',0,m.start())+1;end=src.find('\n',m.end())
                line=norm(src[start:end if end>=0 else len(src)])
                rows[(path,category,line)]+=1
    return [f'{p}\t{kind}\t{n}\t{line}' for (p,kind,line),n in sorted(rows.items())]

def statements(src):
    return [norm(s) for s in re.split(r'(?<=[;{}])',src) if norm(s)]

def function_body(src, start):
    at=src.index(start)
    left=src.index('{',at)
    depth=1
    for end in range(left+1,len(src)):
        depth += (src[end]=='{') - (src[end]=='}')
        if not depth:return src[at:end+1]
    raise ValueError('Unclosed function '+start)

def contracts(root):
    result=[]
    for path in sorted((root/JAVA).glob('*.java')):
        src=code(path.read_text())
        for m in re.finditer(r'\bnative\s+([\w.$\[\]]+)\s+(\w+)\s*\(([^()]*)\)',src):
            params=[norm(re.sub(r'\s+\w+$','',s.strip())) for s in m[3].split(',') if s.strip()]
            result.append(f'JNI JAVA {path.stem}.{m[2]}({", ".join(params)}) -> {m[1]}')
    for path in sorted((root/'native').rglob('*')):
        if path.suffix not in ('.h','.cpp','.c'):continue
        src=code(path.read_text())
        for m in re.finditer(r'\b(\w+)\s+JNICALL\s+(Java_\w+)\s*\(([^()]*)\)',src):
            params=[norm(re.sub(r'(?<=[*\s])\w+$','',s.strip())) for s in m[3].split(',') if s.strip()]
            result.append(f'JNI NATIVE {m[2]}({", ".join(params)}) -> {m[1]}')
    for cls in ['RoomProtocol','NearbyProtocol']:
        src=code((root/JAVA/(cls+'.java')).read_text(),True)
        for m in re.finditer(r'static\s+final\s+(?:int|byte|long)\s+([^;]+);',src):
            result.append(f'WIRE {cls} '+norm(m[1]))
        for ix,line in enumerate(s for s in statements(src) if re.search(r'\b(?:get|put|read|write)(?:Byte|Short|Int|Long|UTF|Boolean|Fully)?\s*\(',s)):
            result.append(f'WIRE {cls} fields {ix:03} {line}')
    for path,start,label in [('native/runtime.cpp','static void command(int op','ANDROID COMMAND'),
                             ('native/multiplayer.h','static void net_validate(','TURN COMMAND'),
                             ('native/replay.h','static void walk_validated_actions197(','REPLAY COMMAND')]:
        body=function_body(code((root/path).read_text()),start)
        for ix,line in enumerate(statements(body)):
            result.append(f'{label} {ix:03} {line}')
    # Retain field order, types, version guards, counts and branching structure.
    # Persisted pointer conversions and legacy migrations are also part of the contract.
    src=code((root/'native/save_state.h').read_text())
    for ix,s in enumerate(statements(src)):
        result.append(f'SAVE {ix:04} {s}')
    src=code((root/'native/replay.h').read_text())
    for line in src.splitlines():
        if re.search(r'\bENGINE\s*=|engine==ENGINE|\b(?:MAGIC|VERSION)\s*=',line):
            result.append('REPLAY '+norm(line))
    return sorted(result)

def selftest():
    src='''std::unordered_map<int,int> counts;
    auto &alias = counts;
    auto t=std::chrono::steady_clock::now();
    auto v=std::random_device{}();
    for (auto &p : alias) process(p);
    double x = 0.25;
    // time() and srand();
    auto label="rand()";
    '''
    found=simulation({'native-engine/bwgame.h':code(src)})
    for k in ('clock','random','hash-container','hash-traversal','floating-point'):
        assert any('\t'+k+'\t' in s for s in found),k
    assert not any('label' in s for s in found)
    assert not any('renderer' in p for p in load_sim(ROOT))
    assert not simulation({'native-engine/actions.h':code('int ticks=st.current_frame; int roll=lcg_rand();')})
    original=contracts(ROOT)
    import tempfile
    from shutil import copytree
    with tempfile.TemporaryDirectory() as d:
        tmp=Path(d)
        for directory in (JAVA,'native'):
            copytree(ROOT/directory,tmp/directory)
        def mutate(file,old,new,kind):
            p=tmp/file;before=p.read_text();assert old in before
            p.write_text(before.replace(old,new,1));after=contracts(tmp);p.write_text(before)
            assert set(after)!=set(original) and any(line.startswith(kind) for line in set(after)^set(original)),file
        mutate(JAVA+'/NativeBridge.java','open(int slot','open(long slot','JNI JAVA')
        mutate('native/runtime.cpp','NativeBridge_open(JNIEnv* e,jclass,jint i','NativeBridge_open(JNIEnv* e,jclass,jlong i','JNI NATIVE')
        mutate('native/save_state.h','fields(magic,version,signature,isCampaign)','fields(magic,signature,version,isCampaign)','SAVE')
        mutate(JAVA+'/RoomProtocol.java','MAX=16384','MAX=8192','WIRE')
        mutate('native/multiplayer.h','case 203:expected=12','case 203:expected=11','TURN COMMAND')
    print('PASS mutation controls for clocks, randomness, floating point, hash traversal, JNI, save and wire changes.')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--update-reviewed-baselines',action='store_true')
    parser.add_argument('--self-test',action='store_true')
    args=parser.parse_args()
    if args.self_test:selftest()
    failed=False
    sim=load_sim(ROOT)
    for name,entries in [('simulation',simulation(sim)),('interfaces',contracts(ROOT))]:
        path=BASE/(name+'.txt');actual='\n'.join(entries)+'\n'
        if args.update_reviewed_baselines:
            BASE.mkdir(exist_ok=True);path.write_text(actual)
        elif not path.exists() or path.read_text()!=actual:
            expected=path.read_text().splitlines() if path.exists() else []
            print('\n'.join(unified_diff(expected,entries,fromfile=str(path),tofile='working source',lineterm=''))[:14000],file=sys.stderr)
            failed=True
        print(name,len(entries),'entries;',len(sim),'simulation files in scope')
    return int(failed)
if __name__=='__main__':raise SystemExit(main())
