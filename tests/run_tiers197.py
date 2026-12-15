#!/usr/bin/env python3
"""Run fast, installed-data, GPU and long-corpus checks and write their individual status."""
import argparse
import ctypes.util
import json
import os
import signal
from pathlib import Path
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
TIERS = ('fast', 'installed', 'gpu', 'long')
ARCHIVES = ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')


def missing_inputs(tier, args):
    if tier in ('installed', 'long'):
        if args.core is None:
            return 'Pass --core with the three Classic MPQ files.'
        missing = [name for name in ARCHIVES if not (args.core / name).is_file()]
        if missing:
            return 'Missing installed data: ' + ', '.join(missing)
    if tier == 'gpu':
        if not ctypes.util.find_library('EGL') or not ctypes.util.find_library('GL'):
            return 'The system EGL and OpenGL libraries are required.'
        include = args.gpu_headers or Path('/usr/include')
        if not all((include / name).is_file() for name in ('EGL/egl.h', 'GLES3/gl3.h', 'KHR/khrplatform.h')):
            return 'Pass --gpu-headers with EGL, GLES and KHR include directories.'
        if args.core:
            return missing_inputs('installed', args)
    return None


def commands(tier, args):
    destination = args.work / tier
    if tier == 'fast':
        return [('simulation-and-contracts', ['check_contracts198.py', '--self-test']),
                ('data-patch', ['test_bnupdate_delta119.py', '--report', destination / 'data-patch.json']),
                ('audio', ['run_audio197.py']), ('map-archives', ['run_archive_compat197.py'])]
    if tier == 'gpu':
        command = ['run_gpu_resources132.py', '--report', destination / 'resources.json']
        if args.gpu_headers:
            command.extend(['--include', args.gpu_headers])
        checks = [('gles-resources', command)]
        if args.core and not missing_inputs('installed', args):
            checks.append(('render-and-visibility', ['run_render197.py', '--core', args.core,
                '--include', args.gpu_headers or Path('/usr/include'), '--work', destination / 'render']))
        return checks
    replay = ['run_replays197.py', '--core', args.core, '--work', args.work / 'replay-work']
    if args.community:
        replay.extend(['--community', args.community])
    if args.previous_build197:
        replay.extend(['--previous-build197',args.previous_build197.resolve()])
    if args.previous_replay:
        replay.extend(['--previous-replay', args.previous_replay])
    if tier == 'installed':
        return [('saved-match-settings', ['run_saved_settings199.py']),
                ('replay-conformance', [*replay, '--suite', 'conformance']),
                ('installed-audio', ['run_audio197.py', '--data', args.core]),
                ('map-admission', ['run_archive_compat197.py', '--core', args.core]),
                ('map-data', ['run_map_data197.py', '--core', args.core]),
                ('movement-and-scripts', ['run_movement_scripts197.py', '--core', args.core,
                    '--output', destination / 'movement.json'])]
    return [('map-and-replay-corpus', [*replay, '--suite', 'corpus']),
            ('headless-benchmark', [*replay, '--suite', 'benchmark'])]


def run_tier(tier, args):
    directory = args.work / tier
    directory.mkdir(parents=True, exist_ok=True)
    checks = []
    for name, arguments in commands(tier, args):
        log_path = directory / (name + '.log')
        start = time.monotonic()
        with log_path.open('w') as log:
            try:
                # Each suite owns its assertions. The actual return code is authoritative.
                with subprocess.Popen([sys.executable, ROOT / 'tests' / arguments[0], *arguments[1:]],
                                      cwd=ROOT, stdout=log, stderr=subprocess.STDOUT,
                                      start_new_session=True) as process:
                    try:
                        code = process.wait(timeout=args.timeout)
                    except subprocess.TimeoutExpired:
                        # Stop child compilers and test binaries as well as the suite launcher.
                        try:
                            os.killpg(process.pid, signal.SIGKILL)
                        except ProcessLookupError:
                            pass
                        raise
                status = 'pass' if code == 0 else 'fail'
            except (OSError, subprocess.TimeoutExpired) as error:
                print(str(error), file=log)
                status, code = 'fail', None
        checks.append({'check': name, 'status': status, 'returnCode': code,
                       'seconds': round(time.monotonic() - start, 3), 'log': str(log_path.relative_to(args.work))})
    return {'tier': tier, 'status': 'pass' if all(c['status'] == 'pass' for c in checks) else 'fail',
            'checks': checks}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tiers', choices=[*TIERS, 'all'], nargs='+', default=['fast'])
    parser.add_argument('--work', type=Path, required=True, help='Directory for reports, build files and test logs')
    parser.add_argument('--core', type=Path, help='Installed Classic game data')
    parser.add_argument('--community', type=Path, help='Directory containing the optional pinned public replay corpus')
    parser.add_argument('--previous-build197', type=Path, help='An original 1.9.16 recording for migration checks')
    parser.add_argument('--previous-replay', type=Path, help='An original build 196 recording for migration checks')
    parser.add_argument('--gpu-headers', type=Path, help='Host EGL, GLES and KHR headers')
    parser.add_argument('--timeout', type=int, default=1800, help='Maximum seconds per individual check')
    args = parser.parse_args()
    if args.timeout < 1:
        parser.error('--timeout must be positive')
    args.work = args.work.resolve()
    args.core = args.core.resolve() if args.core else None
    args.gpu_headers = args.gpu_headers.resolve() if args.gpu_headers else None
    args.community = args.community.resolve() if args.community else None
    args.previous_replay = args.previous_replay.resolve() if args.previous_replay else None
    selected = set(TIERS if 'all' in args.tiers else args.tiers)
    args.work.mkdir(parents=True, exist_ok=True)
    results = []
    for tier in TIERS:
        if tier not in selected:
            row = {'tier': tier, 'status': 'not-run', 'reason': 'Not selected.'}
        else:
            missing = missing_inputs(tier, args)
            row = {'tier': tier, 'status': 'not-run', 'reason': missing} if missing else run_tier(tier, args)
        if tier == 'gpu' and 'checks' in row and not args.core:
            row['omitted'] = 'Game rendering and visibility checks require --core.'
        results.append(row)
        print(f"{tier}: {row['status']} {row.get('reason', '')}", flush=True)
        (args.work / 'tiers.json').write_text(json.dumps({'tiers': results}, indent=2) + '\n')
    summary = ['| Tier | Result | Detail |', '|---|---|---|']
    for row in results:
        detail = row.get('reason') or ', '.join(f"{c['check']} ({c['status']})" for c in row['checks'])
        if 'omitted' in row:
            detail += ' ' + row['omitted']
        summary.append(f"| {row['tier']} | {row['status']} | {detail} |")
    report = '\n'.join(summary) + '\n'
    (args.work / 'tiers.md').write_text(report)
    if os.environ.get('GITHUB_STEP_SUMMARY'):
        with open(os.environ['GITHUB_STEP_SUMMARY'], 'a') as step_summary:
            step_summary.write(report)
    if any(row['status'] == 'fail' for row in results):
        return 1
    return 2 if any(row['tier'] in selected and row['status'] == 'not-run' for row in results) else 0


if __name__ == '__main__':
    raise SystemExit(main())
