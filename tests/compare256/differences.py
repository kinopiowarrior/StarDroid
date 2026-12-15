"""List first observed differences from the PC recordings. Read-only, no game data needed."""
from pathlib import Path
import csv
import gzip
import json
import sys

from recordings import table
from positions import load as positions

suite = Path(__file__).resolve().parent


def first_pair(reference, candidate):
    """Compare only pairs present on the PC side. Every such frame must exist on both sides."""
    pc, sd = table(reference), table(candidate)
    with gzip.open(reference, 'rt') as f:
        columns = next(csv.reader(f))
    for frame in sorted(pc):
        a, b = pc[frame], sd[frame]
        if len(columns) != len(a) or len(a) != len(b):
            raise ValueError(f'Field count mismatch in {reference.name} at {frame}')
        if a != b:
            return frame, [(columns[i], x, y) for i, (x, y) in enumerate(zip(a, b)) if x != y]
    return None, []


def first_unit(reference, candidate):
    pc, sd = positions(reference), positions(candidate)
    if len(pc) != len(sd):
        raise ValueError('Position row count changed')
    for a, b in sorted(zip(pc, sd), key=lambda rows: rows[0][1:3]):
        if a[:5] != b[:5]:
            raise ValueError('Position rows are no longer paired by frame and identity')
        if a != b:
            owner, kind = a[3:5]
            unit = f'p{owner}.unit{a[2]}.type{kind}.'
            return a[1], [(unit + k, x, y) for k, x, y in zip(('x', 'y', 'order'), a[5:], b[5:]) if x != y]
    return None, []


def samples(output):
    for record in json.loads((output / 'paired.json').read_text()):
        code = str(record['code'])
        yield 'main', code, first_pair(suite.parent/'compare254'/'pc'/(code+'-pc.csv.gz'),
                                      output/(code+'-stardroid.csv.gz'))
    for f in sorted((suite/'pc').glob('capture-*.csv.gz')):
        code = f.name.split('-')[1].split('.')[0]
        yield 'additional', code, first_pair(f, output / f.name)
    for code in ('trump', 'strike'):
        name = code + '.csv.gz'
        yield 'units', code, first_unit(suite/'pc'/name, output/name)


def main():
    writer = csv.writer(sys.stdout, lineterminator='\n')
    writer.writerow(('sample','code','first_frame','field','pc','stardroid'))
    for kind, code, (frame, differences) in samples(suite/'results'):
        if frame is None:
            writer.writerow((kind, code, '', 'all sampled rows match', '', ''))
        for field, pc, sd in differences:
            writer.writerow((kind, code, frame, field, pc, sd))


if __name__ == '__main__':
    main()
