"""Choose a checkpoint per attack game plus later checkpoints on the old stall cases."""
from pathlib import Path
import json, os, sys
root = Path(__file__).resolve().parents[2]
cases, chosen = map(Path, sys.argv[1:])
chosen.mkdir(exist_ok=True)
affected = {m['code'] for m in json.loads((root/'validation/campaign253.json').read_bytes())['runs']['before']['missions'] if m['spansOver3000']}
for marker in cases.glob('*.events'):
    code, style, hard = map(int, marker.stem.split('-'))
    if style != 1 or hard:
        continue
    sources = [marker, marker.with_suffix('.summary')]
    late = marker.with_suffix('.5090.save.gz')
    if code in affected and late.exists():
        sources.append(late)
    for path in sources:
        dest = chosen/path.name
        if not dest.exists():
            dest.symlink_to(path.resolve())
assert len(list(chosen.glob('*.events'))) == 64
