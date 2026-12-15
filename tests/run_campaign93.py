#!/usr/bin/env python3
"""Build and audit final native campaign93 against five caller-owned archives.

--data must contain STARDAT.MPQ, BROODAT.MPQ, patch_rt.mpq, StarCraft.mpq,
and BroodWar.mpq. Uses the current prepared native-engine and native runtime.
It does not prepare/modify production sources or execute earlier-build runners.
"""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
ARCHIVES = ('STARDAT.MPQ', 'BROODAT.MPQ', 'patch_rt.mpq', 'StarCraft.mpq', 'BroodWar.mpq')
BURROW_TYPES = {37, 38, 41, 46, 50, 52, 53, 54, 103}


def sha256(path):
    result = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            result.update(block)
    return result.hexdigest()


def snapshot(files):
    return {os.path.relpath(path, ROOT): sha256(path) for path in sorted(set(files))}


def source_files(engine):
    files = [Path(__file__).resolve(), ROOT / 'tests/native_campaign93.cpp',
             ROOT / 'scripts/prepare_native.py']
    for directory in (ROOT / 'native', engine, ROOT / 'vendor/libsmacker'):
        files.extend(path for path in directory.rglob('*')
                     if path.is_file() and path.suffix in {'.h', '.hpp', '.c', '.cc', '.cpp', '.inc'})
    files.extend(sorted((ROOT / 'patches').glob('*.patch')))
    return files


def archive_hashes(data):
    return {name: {'path': str(data / name), 'sha256': sha256(data / name)} for name in ARCHIVES}


def compiler_info(command):
    found = shutil.which(command)
    if found is None:
        raise RuntimeError('Compiler not found: ' + command)
    resolved = Path(found).resolve()
    result = subprocess.run([command, '--version'], text=True, capture_output=True, check=True)
    return {'command': command, 'path': str(resolved), 'sha256': sha256(resolved),
            'version': result.stdout.splitlines()[0]}


def write_report_preserving_previous(path, report):
    path.parent.mkdir(parents=True, exist_ok=True)
    previous = path.read_bytes() if path.exists() else None
    if previous is not None:
        digest = hashlib.sha256(previous).hexdigest()
        history = path.parent / 'history' / (path.stem + '-' + digest + '.json')
        history.parent.mkdir(parents=True, exist_ok=True)
        if history.exists():
            if history.read_bytes() != previous:
                raise RuntimeError('Existing report-history bytes do not match their digest')
        else:
            history.write_bytes(previous)
        report['previousReport'] = {'sha256': digest, 'preservedAt': os.path.relpath(history, ROOT)}
    temporary = path.with_name(path.name + '.tmp')
    temporary.write_text(json.dumps(report, indent=2) + '\n')
    temporary.replace(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--engine-dir', type=Path, default=ROOT / 'native-engine')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/campaign93.json')
    args = parser.parse_args()
    data, engine, report_path = args.data.resolve(), args.engine_dir.resolve(), args.report.resolve()
    out = ROOT / 'build-native/campaign93-final'
    out.mkdir(parents=True, exist_ok=True)
    binary, smacker = out / 'native-campaign93', out / 'smacker.o'
    baseline_path = ROOT / 'validation/campaign93-baseline.json'
    started = datetime.datetime.now(datetime.timezone.utc).isoformat()
    before_sources = snapshot(source_files(engine))
    before_inputs = archive_hashes(data)
    baseline_bytes = baseline_path.read_bytes()
    baseline = json.loads(baseline_bytes)
    compilers = {'c': compiler_info(os.environ.get('CC', 'gcc')),
                 'cpp': compiler_info(os.environ.get('CXX', 'g++'))}
    records, errors = [], []
    binary_before = None
    completed = False

    def run(name, command, timeout):
        command = [str(value) for value in command]
        begin = time.monotonic()
        result = subprocess.run(command, cwd=ROOT, text=True, capture_output=True, timeout=timeout)
        combined = result.stdout + result.stderr
        (out / (name + '.log')).write_text(combined)
        lines = [line for line in combined.splitlines() if line.startswith(('PASS ', 'FAIL '))]
        records.append({'name': name, 'command': command, 'exitCode': result.returncode,
                        'durationSeconds': round(time.monotonic() - begin, 3), 'results': lines,
                        'outputSha256': hashlib.sha256(combined.encode()).hexdigest()})
        print(('PASS ' if result.returncode == 0 else 'FAIL ') + name, flush=True)
        if name == 'native-all':
            print('\n'.join(lines), flush=True)
        if result.returncode:
            raise RuntimeError(name + ':\n' + combined[-12000:])
        return lines

    try:
        run('smacker-build', [compilers['c']['command'], '-O2', '-c',
                             ROOT / 'vendor/libsmacker/smacker.c', '-o', smacker], 180)
        run('native-build', [compilers['cpp']['command'], '-std=c++17', '-O0', '-g1', '-pthread',
                            '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                            *['-I' + str(engine / suffix) for suffix in ('', 'ui', 'web')],
                            ROOT / 'tests/native_campaign93.cpp', ROOT / 'native/generated/wasm_backend.cpp',
                            smacker, '-o', binary], 900)
        binary.chmod(binary.stat().st_mode | 0o111)
        binary_before = sha256(binary)
        lines = run('native-all', [binary, data, 'all'], 600)
        observed_types = {int(match.group(1)) for line in lines
                          if (match := re.match(r'PASS burrow type (\d+):', line))}
        required_results = (
            'PASS original preplaced buried pose remains stable and survives exact save continuation',
            'PASS Into the Darkness original Hydralisk trigger:',
            'PASS Into the Darkness original Zergling trigger:',
            'PASS Escape from Aiur original timed tunnel ambush:',
            'PASS Dunes of Shakuras original base trigger, proximity wake-up, ZCreated switch and repeated SuiR:',
        )
        if observed_types != BURROW_TYPES:
            raise RuntimeError('Nine-type matrix result set is incomplete: ' + repr(sorted(observed_types)))
        for expected in required_results:
            if not any(line.startswith(expected) for line in lines):
                raise RuntimeError('Required result missing: ' + expected)
        completed = True
    except Exception as error:
        errors.append(str(error))
        print(str(error), file=sys.stderr, flush=True)
    finally:
        after_sources = snapshot(source_files(engine))
        after_inputs = archive_hashes(data)
        binary_after = sha256(binary) if binary.is_file() else None
        stable_sources = before_sources == after_sources
        stable_inputs = before_inputs == after_inputs
        stable_binary = binary_before is not None and binary_before == binary_after
        stable_baseline = baseline_bytes == baseline_path.read_bytes()
        report = {
            'build': 93, 'nativeBuildTested': 93, 'suite': 'campaign93',
            'startedUtc': started,
            'completedUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
            'passed': completed and stable_sources and stable_inputs and stable_binary and stable_baseline,
            'physicalAndroidTested': False, 'fullCampaignPlaythroughTested': False,
            'scope': 'All nine burrowable types: initial/delayed silence, no transition dust, final pose '
                     'matching real Burrow, ordinary Burrow/Unburrow audio including Lurker iscript audio, '
                     'human control. Original unmodified campaign trigger/AI sequences in missions206/301/302 '
                     'with controlled encounter entry; exact buried save continuation.',
            'engineDirectory': os.path.relpath(engine, ROOT),
            'sourcesBefore': before_sources, 'sourcesAfter': after_sources,
            'sourceUnchangedDuringRun': stable_sources,
            'callerInputsBefore': before_inputs, 'callerInputsAfter': after_inputs,
            'callerInputsUnchangedDuringRun': stable_inputs,
            'binarySha256BeforeRun': binary_before, 'binarySha256AfterRun': binary_after,
            'binaryUnchangedDuringRun': stable_binary,
            'smackerObjectSha256': sha256(smacker) if smacker.is_file() else None,
            'compilerFingerprints': compilers,
            'baselineEvidence': baseline,
            'baselineEvidenceSha256': hashlib.sha256(baseline_bytes).hexdigest(),
            'baselineEvidenceUnchangedDuringRun': stable_baseline,
            'runs': records, 'errors': errors,
        }
        write_report_preserving_previous(report_path, report)
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
