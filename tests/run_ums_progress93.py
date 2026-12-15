#!/usr/bin/env python3
"""Drive ordinary commands in unchanged UMS maps and verify save/replay state.

Original maps/game MPQs stay in the caller's input locations. Progress is bounded;
natural outcomes are reported separately from winning playthroughs.
"""
from pathlib import Path
import argparse
import datetime
import hashlib
import json
import os
import subprocess
import signal

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--data', type=Path, required=True)
parser.add_argument('--lurker', type=Path, required=True)
parser.add_argument('--maze', type=Path, required=True)
parser.add_argument('--engine-dir', type=Path, default=ROOT / 'native-engine')
parser.add_argument('--native-dir', type=Path, default=ROOT / 'native')
parser.add_argument('--skip-build', action='store_true')
parser.add_argument('--output', type=Path, default=ROOT / 'build-native/progress93')
parser.add_argument('--report', type=Path, default=ROOT / 'validation/ums-progress93.json')
args = parser.parse_args()
engine, native = args.engine_dir.resolve(), args.native_dir.resolve()
output = args.output.resolve()
output.mkdir(parents=True, exist_ok=True)
binary = output / 'test-progress93'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


sources = [ROOT / 'tests/native_ums_progress93.cpp', Path(__file__),
           *native.glob('*.h'), native / 'runtime.cpp',
           native / 'generated/wasm_main.cpp', native / 'generated/wasm_backend.cpp',
           *engine.glob('*.h'), engine / 'web/campaign.h',
           engine / 'web/sandbox.h', engine / 'web/campaign_ai.h', engine / 'ui/ui.h']


def source_hashes():
    return {os.path.relpath(path, ROOT): sha(path) for path in sorted(sources)}


maps = [('eclectic', ROOT / 'app/src/main/assets/ums/EclecticDefense_v1.scx', 30000),
        ('lurker', args.lurker.resolve(), 30000),
        ('maze', args.maze.resolve(), 24000)]
before = source_hashes()
input_hashes = {str(path): sha(path) for _, path, _ in maps}
for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq'):
    path = args.data.resolve() / name
    input_hashes[str(path)] = sha(path)
commands = []


def build(command):
    commands.append(list(map(str, command)))
    subprocess.run(commands[-1], cwd=ROOT, check=True, timeout=300)


if not args.skip_build:
    build(['gcc', '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c',
           '-o', output / 'smacker.o'])
    build(['g++', '-std=c++17', '-O1', '-g1', '-rdynamic', '-pthread',
           '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
           '-DSTARDROID_PROGRESS_RUNTIME="' + str(native / 'runtime.cpp') + '"',
           *['-I' + str(engine / suffix) for suffix in ('.', 'ui', 'web')],
           ROOT / 'tests/native_ums_progress93.cpp',
           native / 'generated/wasm_backend.cpp', output / 'smacker.o', '-o', binary])
binary.chmod(binary.stat().st_mode | 0o111)
results = []
for mode, path, frames in maps:
    command = [str(binary), str(args.data.resolve()), str(path), mode, str(frames), 'verify']
    log_path = output / (mode + '.log')
    with log_path.open('w') as log_file:
        process = subprocess.Popen(command, cwd=ROOT, text=True, stdout=log_file,
                                   stderr=subprocess.STDOUT, start_new_session=True)
        try:
            code = process.wait(timeout=900)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            process.wait()
            log_file.write('\nTIMEOUT after900 seconds\n')
            code = 124
        except BaseException:
            if process.poll() is None:
                os.killpg(process.pid, signal.SIGKILL)
            process.wait()
            raise
    text = log_path.read_text()
    summary = next((json.loads(line[7:]) for line in text.splitlines()
                    if line.startswith('RESULT ')), None)
    results.append({'mode': mode, 'map': path.name, 'mapSha256': sha(path),
                    'exitCode': code, 'summary': summary,
                    'log': os.path.relpath(output / (mode + '.log'), ROOT),
                    'progressMessages': [line for line in text.splitlines()
                                         if line.startswith(('NOTICE ', 'END ', 'FAIL ', 'STALL '))]})
    print(json.dumps(results[-1]), flush=True)

unchanged_sources = before == source_hashes()
unchanged_inputs = all(sha(Path(path)) == value for path, value in input_hashes.items())
report = {'createdUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
          'passed': unchanged_sources and unchanged_inputs and all(row['exitCode'] == 0 for row in results),
          'sourcesUnchangedDuringRun': unchanged_sources,
          'callerInputsUnchangedDuringRun': unchanged_inputs,
          'sourceSha256': before, 'inputSha256': input_hashes,
          'binarySha256': sha(binary), 'buildCommands': commands, 'results': results,
          'limits': ['Original map bytes and authored triggers are unchanged.',
                     'Host simulation with ordinary commands; no physical Android input/device test.',
                     'Natural defeat is not a completed winning playthrough.',
                     'Actual-map save/replay checks are single-player; multiplayer determinism has separate controlled fixtures.',
                     'Three selected maps are deeper progression samples, not a claim of complete UMS compatibility.']}
args.report.parent.mkdir(parents=True, exist_ok=True)
args.report.write_text(json.dumps(report, indent=2) + '\n')
raise SystemExit(0 if report['passed'] else 1)
