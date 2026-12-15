#!/usr/bin/env python3
"""Run synthetic CHK loader regressions using caller-owned original MPQs."""
from pathlib import Path
import argparse
import datetime
import hashlib
import json
import os
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--data', type=Path, required=True)
parser.add_argument('--map', type=Path, default=root / 'app/src/main/assets/native/weave.scx')
parser.add_argument('--engine-dir', type=Path, default=root / 'native-engine')
parser.add_argument('--skip-build', action='store_true')
args = parser.parse_args()
stage = args.engine_dir.resolve()
map_path = args.map.resolve()
data_path = args.data.resolve()
out = root / 'build-native/host'
out.mkdir(parents=True, exist_ok=True)


def digest(path):
    result = hashlib.sha256()
    with path.open('rb') as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b''):
            result.update(chunk)
    return result.hexdigest()


def label(path):
    return os.path.relpath(path, root)


def hashes():
    # bwgame.h is a header-only implementation; include its neighboring headers,
    # not just the patched header, in the before/after source identity.
    inputs = [root / 'tests/native_ums_loader91.cpp',
              root / 'tests/native_ums_mapdata89.cpp', Path(__file__).resolve(),
              root / 'patches/native-ums-loader91.patch', *sorted(stage.glob('*.h'))]
    return {label(path): digest(path) for path in inputs}


archive_names = ('StarDat.mpq', 'BrooDat.mpq', 'Patch_rt.mpq')
files = {p.name.casefold(): p.resolve() for p in data_path.iterdir() if p.is_file()}
missing = [name for name in archive_names if name.casefold() not in files]
if missing:
    parser.error('Missing caller-owned archives: ' + ', '.join(missing))
archives = {name: files[name.casefold()] for name in archive_names}
before = hashes()
archive_hashes = {name: digest(path) for name, path in archives.items()}
map_hash = digest(map_path)
commands = []
binaries = {}
for test in ('loader91', 'mapdata89'):
    binary = out / ('native-ums-' + test)
    binaries[test] = binary
    command = [os.environ.get('CXX', 'g++'), '-std=c++17', '-O1', '-pthread',
               '-I' + str(stage), str(root / ('tests/native_ums_' + test + '.cpp')),
               '-o', str(binary)]
    commands.append(command)
    if not args.skip_build:
        subprocess.run(command, check=True, cwd=root)

results = {}
# The engine's portable data reader requests fixed-case archive names. Alias
# them in a disposable directory instead of changing caller files on Linux.
with tempfile.TemporaryDirectory(prefix='ums-loader91-data-', dir=out) as temp:
    for name, source in archives.items():
        target = Path(temp) / name
        try:
            target.symlink_to(source)
        except OSError:
            shutil.copy2(source, target)
    for test, binary in binaries.items():
        run = subprocess.run([str(binary), temp, str(map_path)], cwd=root,
                             capture_output=True, text=True, timeout=180)
        print(run.stdout + run.stderr, end='', flush=True)
        results[test] = {'exitCode': run.returncode, 'stdout': run.stdout,
                         'stderr': run.stderr, 'binarySha256': digest(binary)}

after = hashes()
unchanged = before == after
inputs_unchanged = (archive_hashes == {name: digest(path) for name, path in archives.items()}
                    and map_hash == digest(map_path))
passed = unchanged and inputs_unchanged and all(r['exitCode'] == 0 for r in results.values())
report = {
    'createdUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
    'passed': passed, 'sourceUnchangedDuringRun': unchanged,
    'callerInputsUnchangedDuringRun': inputs_unchanged,
    'scope': ('Real native CHK loading with synthetic UNIT/PTEx records and caller-owned core MPQs. '
              'Covers percent boundaries, all six addon types, Nydus reciprocal links and initial '
              'cloak/burrow technology restrictions. No original-engine differential, campaign '
              'mission playthrough, save continuation or Android device validation.'),
    'buildSkipped': args.skip_build, 'buildCommands': commands,
    'sourcesBefore': before, 'sourcesAfter': after,
    'baseMap': {'path': label(map_path), 'sha256': map_hash},
    'callerArchiveSha256': archive_hashes,
    'loader91': results['loader91'],
    'priorMapdataAudit': {
        'note': ('The unchanged native_ums_mapdata89 suite independently exercises its 41 prior '
                 'table/string/section/availability/force/trigger-registration/hangar/resource/'
                 'malformed-map checks against the same candidate engine. It is a regression '
                 'audit, not a run of the old engine or evidence for campaign/device compatibility.'),
        **results['mapdata89'],
    },
}
validation = root / 'validation/ums-loader91.json'
validation.parent.mkdir(parents=True, exist_ok=True)
validation.write_text(json.dumps(report, indent=2) + '\n')
if not passed:
    raise SystemExit(1)
