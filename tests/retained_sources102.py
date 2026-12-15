"""Record complete current native inputs while retaining historical harnesses."""
from pathlib import Path
import hashlib,re,sys

def augment_sources102(root, original, caller):
    root=Path(root).resolve();result=dict(original);paths={Path(caller).resolve(),Path(__file__).resolve()}
    for folder in ('native','native-engine','vendor'):
        paths.update(p.resolve() for p in (root/folder).rglob('*') if p.is_file() and p.suffix in ('.h','.hpp','.cpp','.c','.inc'))
    for module in tuple(sys.modules.values()):
        filename=getattr(module,'__file__',None)
        if filename:
            p=Path(filename).resolve()
            if p.is_relative_to(root/'tests') and p.is_file() and p.suffix=='.py':paths.add(p)
    paths.update((root/name).resolve() for name in original if (root/name).is_file())
    pending=list(paths);done=set()
    while pending:
        p=pending.pop()
        if p in done:continue
        done.add(p)
        if p.suffix not in ('.h','.hpp','.cpp','.c','.inc'):continue
        for name in re.findall(r'^\s*#\s*include\s*"([^\"]+)"',p.read_text(errors='replace'),re.M):
            for folder in (p.parent,root/'native-engine',root/'native-engine/ui',root/'native-engine/web'):
                q=(folder/name).resolve()
                if q.is_file() and q.is_relative_to(root):pending.append(q);break
    for p in sorted(done):
        if p.is_relative_to(root):result[p.relative_to(root).as_posix()]=hashlib.sha256(p.read_bytes()).hexdigest()
    return result
