#!/usr/bin/env python3
"""Reproduce Original AI depletion against the delivered 1.8.17 source archive.

The three core MPQs remain caller-owned. Both builds use the same finite map,
stock scripts and test program. No historical patch or validation is modified.
"""
from pathlib import Path, PurePosixPath
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
import re
import shlex
import shutil
import stat
import subprocess
import tempfile
import time
import zipfile

ROOT = Path(__file__).resolve().parents[1]
FRAMES = 120000
MODES = ('natural', 'attrition')
SIMULATION_JOBS = 3
RECOVERY_FAILURE = 'FAIL Spent-town workers did not resume actual mining at completed expansions'
FIXTURE_SOURCES = ('tests/create_ai_depletion160.py', 'tests/create_ai_teams115.py',
                   'tests/create_ums_fixtures89.py', 'scripts/rebuild_mission_mpq.py')


def sha(path):
    digest = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(block)
    return digest.hexdigest()


def write_json(path, value):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + '.tmp')
    temporary.write_text(json.dumps(value, indent=2) + '\n')
    temporary.replace(path)


def assert_hashes(values, reason):
    for filename, expected in values.items():
        path = Path(filename)
        if not path.is_file() or sha(path) != expected:
            raise RuntimeError(reason + ': ' + filename)


def execute_logged(output, label, command, cwd=ROOT, timeout=1800):
    """Execute one isolated process; return its receipt even on timeout/launch failure."""
    log = Path(output) / (label + '.log')
    command = list(map(str, command))
    started = time.monotonic()
    code, execution_error = None, None
    with log.open('w') as stream:
        try:
            completed = subprocess.run(command, cwd=cwd, stdout=stream,
                                       stderr=subprocess.STDOUT, timeout=timeout)
            code = completed.returncode
        except (subprocess.TimeoutExpired, OSError) as error:
            execution_error = str(error)
            stream.write('\nRUNNER EXECUTION ERROR: ' + execution_error + '\n')
    text = log.read_text(errors='replace')
    step = dict(name=label, command=command, exitCode=code,
                seconds=round(time.monotonic()-started, 3), log=str(log), logSha256=sha(log))
    if execution_error is not None:
        step['executionError'] = execution_error
    print(label, code if execution_error is None else 'execution-error', flush=True)
    return code, text, step


def simulate_ordered(jobs, output, runtime):
    """Run at most three read-only simulations, retaining submission-order receipts.

    All futures are collected before assertions are evaluated. A failing child
    therefore cannot hide another running child's unique log or exit receipt.
    Compilation never enters this executor.
    """
    with ThreadPoolExecutor(max_workers=SIMULATION_JOBS) as pool:
        futures = [pool.submit(execute_logged, output, job['label'], job['command'], runtime)
                   for job in jobs]
        return [(job, *future.result()) for job, future in zip(jobs, futures)]


def compile_flags(tree, baseline=False):
    flags = ['-std=c++17', '-O1', '-g0', '-pthread', '-DOPENBW_ENABLE_UI',
             '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER']
    if baseline:
        flags.append('-DAI160_BASELINE')
    return flags + ['-I' + str(tree / 'native-engine' / item) for item in ('', 'ui', 'web')]


def verify_baseline_version(tree):
    gradle = tree / 'app/build.gradle'
    if not gradle.is_file():
        gradle = tree / 'app/build.gradle.kts'
    version = gradle.read_text()
    if not (re.search(r'versionCode\s*(?:=\s*)?159\b', version)
            and re.search(r'versionName\s*(?:=\s*)?[\'\"]1\.8\.17[\'\"]', version)):
        raise RuntimeError('Baseline source must identify delivered 1.8.17/build159')


def verify_reusable_baseline(output, receipt, source, archive_sha, fixture, compiler, previous_report):
    """Validate the immutable old compile, permitting only candidate-side changes.

    Older receipts predate a direct map hash. Their exact generator sources and
    map are instead checked against a preserved validation report that contains
    this same compile receipt. A failed candidate report is valid map provenance;
    no prior simulation result is reused or treated as passing.
    """
    tree = Path(receipt['sourceRoot']).resolve()
    if not tree.is_relative_to((output / 'baseline-tree').resolve()):
        raise RuntimeError('Reused baseline source root is outside its extracted baseline tree')
    if receipt.get('build') != 159 or receipt['baselineArchiveSha256'] != archive_sha:
        raise RuntimeError('Reused baseline build/archive identity changed')
    verify_baseline_version(tree)
    if receipt['compileFlags'] != compile_flags(tree, baseline=True) or receipt['compiler'] != compiler:
        raise RuntimeError('Reused baseline compiler identity or compile flags changed')
    executable = (output / 'ai160-baseline').resolve()
    if Path(receipt['executable']).resolve() != executable or sha(executable) != receipt['executableSha256']:
        raise RuntimeError('Reused baseline executable changed')
    units = [tree / 'tests/native_ai_depletion160.cpp', tree / 'native/generated/wasm_backend.cpp']
    if any(str(path.resolve()) not in receipt['dependenciesSha256'] for path in units):
        raise RuntimeError('Reused baseline receipt omits a required translation unit')
    expected_preprocessed = {str(output / ('baseline' + str(index) + '.ii')) for index in range(2)}
    if set(receipt['preprocessedSha256']) != expected_preprocessed:
        raise RuntimeError('Reused baseline preprocessed input set changed')
    assert_hashes(receipt['dependenciesSha256'], 'Reused baseline compiler dependency changed')
    assert_hashes(receipt['preprocessedSha256'], 'Reused baseline preprocessed input changed')
    harness = str((ROOT / 'tests/native_ai_depletion160.cpp').resolve())
    if receipt['sourceSha256'].get(harness) != source[harness] or sha(units[0]) != source[harness]:
        raise RuntimeError('Shared test harness changed; genuine baseline must be rebuilt')
    fixtures = {str((ROOT / name).resolve()): source[str((ROOT / name).resolve())] for name in FIXTURE_SOURCES}
    if any(receipt['sourceSha256'].get(path) != value for path, value in fixtures.items()):
        raise RuntimeError('Fixture generator sources changed; genuine baseline must be rebuilt')
    verification = dict(checks=['build159/source version', 'baseline archive SHA256',
                                'compiler version and exact compile flags', 'all baseline dependency SHA256s',
                                'both preprocessed input SHA256s', 'baseline executable path/SHA256',
                                'identical current and copied baseline test harness',
                                'unchanged fixture generator sources', 'regenerated fixture SHA256'],
                        reusedSimulationResults=False)
    fixture_sha = sha(fixture)
    if 'fixtureSha256' in receipt:
        if receipt['fixtureSha256'] != fixture_sha or receipt.get('fixtureSourcesSha256') != fixtures:
            raise RuntimeError('Generated fixture or fixture-source receipt changed; baseline must be rebuilt')
        verification['fixtureProof'] = 'direct compile receipt'
        return tree, verification, None
    if not previous_report:
        raise RuntimeError('Legacy baseline receipt needs its previous validation report to verify the fixture')
    prior = json.loads(previous_report)
    prior_baseline = prior.get('builds', {}).get('baseline', {})
    if any(prior_baseline.get(key) != value for key, value in receipt.items()):
        raise RuntimeError('Previous validation report does not contain the exact reused baseline receipt')
    if prior.get('inputSha256', {}).get(str(fixture)) != fixture_sha:
        raise RuntimeError('Legacy baseline generated fixture changed or lacks prior hash provenance')
    if any(prior.get('sourceSha256', {}).get(path) != value for path, value in fixtures.items()):
        raise RuntimeError('Legacy fixture report does not match the verified generator sources')
    proof_sha = hashlib.sha256(previous_report).hexdigest()
    proof = output / ('baseline-fixture-proof160-' + proof_sha[:16] + '.json')
    if proof.exists():
        if sha(proof) != proof_sha:
            raise RuntimeError('Existing legacy baseline fixture proof was altered')
    else:
        with proof.open('xb') as stream:
            stream.write(previous_report)
    verification.update(fixtureProof='preserved legacy validation report',
                        fixtureProofPath=str(proof), fixtureProofSha256=proof_sha)
    return tree, verification, proof


def extract_baseline(archive, destination):
    """Reject traversal, links, duplicate names and special entries before writes."""
    destination = Path(destination)
    with tempfile.TemporaryDirectory(prefix='ai160-baseline-', dir=destination.parent) as temporary:
        staging = Path(temporary)
        with zipfile.ZipFile(archive) as source:
            entries = []
            seen = set()
            for info in source.infolist():
                name = info.filename
                path = PurePosixPath(name)
                parts = name.rstrip('/').split('/')
                mode = info.external_attr >> 16
                kind = stat.S_IFMT(mode)
                if (not name or path.is_absolute() or '\\' in name or '\0' in name
                        or any(part in ('', '.', '..') or ':' in part for part in parts)
                        or kind not in (0, stat.S_IFREG, stat.S_IFDIR)
                        or (kind == stat.S_IFDIR and not info.is_dir())):
                    raise ValueError('Unsafe baseline ZIP entry: ' + repr(name))
                canonical = '/'.join(path.parts)
                if canonical in seen:
                    raise ValueError('Duplicate baseline ZIP entry: ' + repr(name))
                seen.add(canonical)
                entries.append((info, path, mode))
            for info, path, mode in entries:
                target = staging.joinpath(*path.parts)
                if info.is_dir():
                    target.mkdir(parents=True, exist_ok=True)
                    continue
                target.parent.mkdir(parents=True, exist_ok=True)
                with source.open(info) as incoming, target.open('xb') as outgoing:
                    shutil.copyfileobj(incoming, outgoing)
                target.chmod((mode & 0o755) | 0o600)
        roots = [p.parent.parent for p in staging.rglob('prepare_native.py')
                 if p.parent.name == 'scripts']
        if len(roots) != 1:
            raise ValueError('Baseline ZIP must contain one source root with scripts/prepare_native.py')
        relative_root = roots[0].relative_to(staging)
        if destination.is_symlink():
            destination.unlink()
        elif destination.exists():
            shutil.rmtree(destination)
        staging.rename(destination)
    return destination / relative_root


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--baseline-zip', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/ai160/verified')
    build_mode = parser.add_mutually_exclusive_group()
    build_mode.add_argument('--skip-build', action='store_true')
    build_mode.add_argument('--reuse-baseline', action='store_true',
                            help='Rebuild candidate, but reuse an unchanged verified build159 compile; rerun all simulations')
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    data, archive = args.data.resolve(), args.baseline_zip.resolve()
    steps, builds, results, opening = [], {}, {}, []
    report_path = ROOT / 'validation/ai-depletion160.json'
    previous_report = report_path.read_bytes() if args.reuse_baseline and report_path.is_file() else None
    tracked = [
        Path(__file__), ROOT / 'tests/native_ai_depletion160.cpp',
        ROOT / 'tests/create_ai_depletion160.py', ROOT / 'tests/create_ai_teams115.py',
        ROOT / 'tests/create_ums_fixtures89.py', ROOT / 'scripts/rebuild_mission_mpq.py',
        ROOT / 'scripts/prepare_native.py', ROOT / 'patches/native-ai160.patch',
    ]
    source = {str(p.resolve()): sha(p) for p in tracked}
    inputs = {str(data / name): sha(data / name)
              for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')}
    inputs[str(archive)] = sha(archive)
    report = dict(build=160, passed=False, status='running', sourceSha256=source,
                  inputSha256=inputs, builds=builds, results=results, steps=steps,
                  healthyOpeningComparisons=opening, simulationConcurrency=SIMULATION_JOBS)
    write_json(report_path, report)

    def check_exit(code, text, step, allow_failure=False):
        if 'executionError' in step:
            raise RuntimeError(step['name'] + ' failed to execute: ' + step['executionError'])
        if code and not allow_failure:
            raise RuntimeError(step['name'] + ' failed:\n' + text[-8000:])

    def run(label, command, cwd=ROOT, allow_failure=False, timeout=1800):
        code, text, step = execute_logged(output, label, command, cwd, timeout)
        steps.append(step)
        check_exit(code, text, step, allow_failure)
        return code, text

    try:
        fixture = output / 'maps/finite-depletion160.scx'
        run('generate-map', ['python3', ROOT / 'tests/create_ai_depletion160.py', '--output', fixture])
        inputs[str(fixture)] = sha(fixture)
        runtime = output / 'runtime'
        alias = runtime / 'app/src/main/assets/native/weave.scx'
        alias.parent.mkdir(parents=True, exist_ok=True)
        if alias.exists() or alias.is_symlink():
            alias.unlink()
        alias.symlink_to(fixture)
        bins = {name: output / ('ai160-' + name) for name in ('candidate', 'baseline')}

        if args.skip_build:
            for name in bins:
                receipt = json.loads((output / (name + '-compiled160.json')).read_text())
                if receipt['sourceSha256'] != source or receipt['baselineArchiveSha256'] != inputs[str(archive)]:
                    raise RuntimeError('Changed test/source/archive inputs; rebuild without --skip-build')
                assert_hashes(receipt['dependenciesSha256'], 'Changed compiler dependency')
                assert_hashes(receipt['preprocessedSha256'], 'Changed preprocessed input')
                if sha(bins[name]) != receipt['executableSha256']:
                    raise RuntimeError('Changed ' + name + ' executable')
                builds[name] = receipt
        else:
            cxx = os.environ.get('CXX', 'g++')
            compiler = subprocess.check_output([cxx, '--version'], text=True).splitlines()[0]
            if args.reuse_baseline:
                receipt_path = output / 'baseline-compiled160.json'
                receipt = json.loads(receipt_path.read_text())
                inputs[str(receipt_path)] = sha(receipt_path)
                old, verification, proof = verify_reusable_baseline(output, receipt, source,
                    inputs[str(archive)], fixture, compiler, previous_report)
                verification.update(originalReceiptPath=str(receipt_path), originalReceiptSha256=inputs[str(receipt_path)])
                if proof is not None:
                    inputs[str(proof)] = sha(proof)
                # Preserve the original on-disk receipt verbatim. Only this
                # run's report annotates its explicitly verified reuse.
                builds['baseline'] = dict(receipt, reused=True, reuseVerification=verification)
                compile_plan = [('candidate', ROOT)]
                print('baseline compile reused after full verification; all simulations will rerun', flush=True)
            else:
                old = extract_baseline(archive, output / 'baseline-tree')
                verify_baseline_version(old)
                run('baseline-prepare', ['python3', old / 'scripts/prepare_native.py'], cwd=old)
                # Only the identical test translation unit is injected. Baseline
                # headers, runtime, patches and native_ums_integration89 stay old.
                shutil.copy2(ROOT / 'tests/native_ai_depletion160.cpp', old / 'tests/native_ai_depletion160.cpp')
                compile_plan = [('candidate', ROOT), ('baseline', old)]
            for name, tree in compile_plan:
                flags = compile_flags(tree, baseline=name == 'baseline')
                units = [tree / 'tests/native_ai_depletion160.cpp', tree / 'native/generated/wasm_backend.cpp']
                _, dependencies = run(name + '-dependencies', [cxx, *flags, '-MM', *units])
                bound = {}
                for line in dependencies.replace('\\\n', ' ').splitlines():
                    for item in shlex.split(line.partition(':')[2]):
                        path = Path(item)
                        if not path.is_absolute():
                            path = ROOT / path
                        if not path.is_file():
                            raise RuntimeError('Missing compiler dependency: ' + str(path))
                        bound[str(path.resolve())] = sha(path)
                for path in (tree / 'vendor/libsmacker').glob('*'):
                    if path.is_file() and path.suffix in ('.c', '.h'):
                        bound[str(path.resolve())] = sha(path)
                translated = []
                for index, unit in enumerate(units):
                    target = output / (name + str(index) + '.ii')
                    run(name + '-preprocess' + str(index), [cxx, *flags, '-E', unit, '-o', target])
                    translated.append(target)
                obj = output / (name + '-smacker.o')
                run(name + '-smacker', ['gcc', '-O2', '-c', tree / 'vendor/libsmacker/smacker.c', '-o', obj])
                run(name + '-compile', ['flock', '/tmp/stardroid-compile160.lock', cxx,
                                       '-std=c++17', '-O1', '-g0', '-pthread', *translated, obj, '-o', bins[name]])
                assert_hashes(bound, 'Source changed during compilation')
                assert_hashes(source, 'Runner or fixture source changed during compilation')
                receipt = dict(build=160 if name == 'candidate' else 159,
                               sourceSha256=source, dependenciesSha256=bound,
                               preprocessedSha256={str(path): sha(path) for path in translated},
                               executable=str(bins[name]), executableSha256=sha(bins[name]),
                               baselineArchiveSha256=inputs[str(archive)], compiler=compiler,
                               compileFlags=flags, sourceRoot=str(tree), fixtureSha256=inputs[str(fixture)],
                               fixtureSourcesSha256={str((ROOT / name).resolve()): source[str((ROOT / name).resolve())]
                                                     for name in FIXTURE_SOURCES})
                builds[name] = receipt
                # Retained validation can reuse this exact candidate binary
                # while the independent old control is still compiling.
                write_json(output / (name + '-compiled160.json'), receipt)

        jobs = []
        for name in ('baseline', 'candidate'):
            results[name] = []
            for mode in MODES:
                for race in range(3):
                    for expansion in range(2):
                        label = f'{name}-{mode}-{race}-{expansion}'
                        jobs.append(dict(name=name, mode=mode, race=race, expansion=expansion, label=label,
                                         command=[bins[name], data, race, expansion, FRAMES, mode]))
        outcomes = simulate_ordered(jobs, output, runtime)
        steps.extend(step for _, _, _, step in outcomes)
        recovery_failures = 0
        for job, code, text, step in outcomes:
            name, mode, race, expansion, label = (job[key] for key in ('name', 'mode', 'race', 'expansion', 'label'))
            check_exit(code, text, step, allow_failure=name == 'baseline')
            summaries = [json.loads(line[7:]) for line in text.splitlines() if line.startswith('RESULT ')]
            if len(summaries) != 1:
                raise RuntimeError(label + ' did not emit exactly one completed result')
            result = summaries[0]
            if (result['race'] != race or bool(result['expansion']) != bool(expansion)
                    or result['frames'] != FRAMES or bool(result['attrition']) != (mode == 'attrition')
                    or result.get('raids', 0) or result['depleted'] <= 8000
                    or result.get('openingHash', '0') == '0'):
                raise RuntimeError(label + ' used an invalid scenario or unhealthy opening comparison')
            expected_failure = code == 1 and RECOVERY_FAILURE in text
            if name == 'baseline' and code and not expected_failure:
                raise RuntimeError(label + ' failed for an unexpected reason:\n' + text[-4000:])
            recovery_failures += int(name == 'baseline' and expected_failure)
            results[name].append(dict(mode=mode, race=race, expansion=expansion, exitCode=code,
                                      expectedRecoveryFailure=expected_failure, result=result, output=text))
        if not recovery_failures:
            raise RuntimeError('No worker-recovery defect reproduced in the genuine delivered baseline')
        for before, after in zip(results['baseline'], results['candidate']):
            if (before['mode'], before['race'], before['expansion']) != (after['mode'], after['race'], after['expansion']):
                raise RuntimeError('Mismatched healthy opening profiles')
            same = before['result']['openingHash'] == after['result']['openingHash']
            opening.append(dict(mode=after['mode'], race=after['race'], expansion=after['expansion'],
                                frame=8000, baseline=before['result']['openingHash'],
                                candidate=after['result']['openingHash'], matched=same))
            if not same:
                raise RuntimeError('Healthy opening changed before depletion: ' + str(opening[-1]))
        _, boundary_output = run('candidate-cases', [bins['candidate'], data, 'cases'], cwd=runtime)
        for build in builds.values():
            assert_hashes(build['dependenciesSha256'], 'Compiled source changed during validation')
            assert_hashes(build['preprocessedSha256'], 'Preprocessed input changed during validation')
            if sha(build['executable']) != build['executableSha256']:
                raise RuntimeError('Executable changed during validation')
        assert_hashes(source, 'Runner/fixture sources changed during validation')
        assert_hashes(inputs, 'External input or generated fixture changed during validation')
        report.update(passed=True, status='complete', baselineRecoveryFailures=recovery_failures,
                      boundaryOutput=boundary_output, physicalAndroidTested=False,
                      scope='Original stock scripts for three races in SC/BW, 120000 frames per profile in both natural and controlled-outbound-loss modes; finite 1500-mineral fields/5000-gas geysers; actual worker reuse, mineral delivery, paid replacement production and saved continuation. Healthy frame8000 synchronization hashes are compared with the genuine delivered build159 source.',
                      limits=['Generated connected map; the human target is invulnerable to keep observations running.',
                              'Natural mode removes no armies. Attrition mode kills only combat units after they leave the home area; it does not raid the home base or grant resources.',
                              'Targeted eligibility cases use controlled unit/order states and a synthetic path-group disconnection.',
                              'No physical Android performance test or original closed-source executable/replay parity claim.'])
        write_json(report_path, report)
    except Exception as error:
        report.update(passed=False, status='failed', error=str(error))
        write_json(report_path, report)
        raise


if __name__ == '__main__':
    main()
